#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Build a new dual-boot image from the last good one, replacing only the macOS payload files.

`unixnu payload` writes a FAT image with the stock menu: it has no HyperOS or Fastboot entry, no icons and none of the extra boot
arguments (-noprogress, babylon-camera, babylon-truetone). Those exist only in the unixnu.toml of the released dual-boot images. This
script keeps that menu, the stock HyperOS kernel, the selector and the UEFI volume of --base byte for byte, and takes the kernel, ADT,
trust cache, GPU addon, vroot, HMAC record and Data seed from --payload.

The kernel also gets the two-instruction edit every release since RC5 carries: the early stage bars are not drawn.
"""
from __future__ import annotations

import argparse
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(Path(__file__).resolve().parent), str(ROOT / "UniXNU/scripts")]
import pack_dualboot_babylon as dual  # noqa: E402
from unixnu import ramdisk  # noqa: E402

PAYLOADS = "::/EFI/UniXNU/Payloads/"
CONFIG = "::/EFI/UniXNU/unixnu.toml"
MAX_ARGS_BYTES = 1023  # BOOT_LINE_LENGTH of XNU for arm64, less its NUL
RAMDISK_SIZE_FIELD = 8 + struct.calcsize("<IIQQQ")  # BSL1 header: the ramdisk size follows the ramdisk offset
MOV_X1_XZR = bytes.fromhex("e1031faa")
# ldr x1, [x0/x20, #0x20], followed by the code that draws the bar when x1 is not zero.
STAGE_BARS = (("011440f9", "a10200b4021c40f9032040f9"), ("811640f9", "a10200b4821e40f9832240f9"))


def run(*command: object) -> bytes:
    return subprocess.run([str(c) for c in command], check=True, capture_output=True).stdout


def hide_stage_bars(kernel: bytes) -> bytes:
    out = bytearray(kernel)
    for load, context in STAGE_BARS:
        if out.count(MOV_X1_XZR + bytes.fromhex(context)) == 1:
            continue
        pattern = bytes.fromhex(load + context)
        if out.count(pattern) != 1:
            raise SystemExit(f"stage bar code found {out.count(pattern)} times, expected 1: the entry probe has changed")
        at = out.index(pattern)
        out[at : at + 4] = MOV_X1_XZR
    return bytes(out)


def add_kernel_args(config: str, extra: list[str]) -> str:
    def edit(match: re.Match[str]) -> str:
        args = match[1].split()
        for arg in extra:
            name = arg.split("=", 1)[0]
            args = [a for a in args if a.split("=", 1)[0] != name] + [arg]
        line = " ".join(args)
        if len(line) > MAX_ARGS_BYTES:
            raise SystemExit(f"boot arguments are {len(line)} bytes, the limit is {MAX_ARGS_BYTES}")
        return f'args = "{line}"'

    return re.sub(r'^args = "(.*)"$', edit, config, flags=re.M)


def replace(fat: Path, name: str, data: bytes, scratch: Path) -> None:
    """Replace a file. The old content is overwritten first, so that it does not stay in free clusters and grow the image."""
    old = run("mtype", "-i", fat, name)
    if old == data:
        return
    image = bytearray(fat.read_bytes())
    if image.count(old) != 1:
        raise SystemExit(f"{name}: not one contiguous copy in the base image")
    at = image.index(old)
    if len(old) == len(data):
        image[at : at + len(old)] = data
        fat.write_bytes(image)
    else:
        image[at : at + len(old)] = bytes(len(old))
        fat.write_bytes(image)
        source = scratch / "file"
        source.write_bytes(data)
        run("mdel", "-i", fat, name)
        run("mcopy", "-i", fat, source, name)
    print(f"  replaced {name.rsplit('/', 1)[1]} ({len(old)} -> {len(data)} B)")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--base", type=Path, required=True, help="the last good dual-boot image")
    ap.add_argument("--payload", type=Path, required=True, help="payload.img of `unixnu payload`")
    ap.add_argument("--kernel-arg", action="append", default=[], metavar="NAME[=VALUE]", help="set a boot argument in every macOS entry")
    ap.add_argument("--uefi", type=Path, default=ROOT / "uefi-sheng", help="checkout that has TianoCompress")
    ap.add_argument("-o", "--output", type=Path, required=True)
    args = ap.parse_args()
    if args.output.exists():
        raise SystemExit(f"{args.output} exists")

    base = dual.parse_boot_v4(args.base.read_bytes())
    _, meta = dual.unpack_kernel(args.base)
    kernel, start, size = base["kernel"], meta["ramdisk_off"], meta["ramdisk_size"]
    with tempfile.TemporaryDirectory(prefix="update-dualboot-") as tmp:
        scratch = Path(tmp)
        (scratch / "packed").write_bytes(kernel[start : start + size])
        fat = scratch / "fat"
        ramdisk.decode(scratch / "packed", fat, args.uefi)
        names = [n.rsplit("/", 1)[1] for n in run("mdir", "-b", "-i", args.payload, PAYLOADS).decode().split() if not n.endswith("/")]
        if "kernel.macho" not in names:
            raise SystemExit("kernel.macho is missing in the payload")
        for name in names:
            data = run("mtype", "-i", args.payload, PAYLOADS + name)
            replace(fat, PAYLOADS + name, hide_stage_bars(data) if name == "kernel.macho" else data, scratch)
        if args.kernel_arg:
            config = add_kernel_args(run("mtype", "-i", fat, CONFIG).decode(), args.kernel_arg)
            replace(fat, CONFIG, config.encode(), scratch)
        ramdisk.encode(fat, scratch / "new", args.uefi)
        ramdisk.decode(scratch / "new", scratch / "check", args.uefi)
        if (scratch / "check").read_bytes() != fat.read_bytes():
            raise SystemExit("the encoded ramdisk does not decode to its input")
        packed = (scratch / "new").read_bytes()

    total = dual.align_up(start + len(packed), dual.PAGE_SIZE)
    combined = bytearray(kernel[:start]) + packed + bytes(total - start - len(packed))
    field = meta["selector_off"] + RAMDISK_SIZE_FIELD
    if struct.unpack_from("<Q", combined, field)[0] != size:
        raise SystemExit("the selector header does not hold the ramdisk size where expected")
    struct.pack_into("<Q", combined, field, len(packed))
    struct.pack_into("<Q", combined, 16, dual.align_up(total, 0x10000))
    args.output.write_bytes(dual.build_boot_v4(bytes(combined), os_version=base["os_version"], cmdline=base["cmdline"]))

    _, after = dual.unpack_kernel(args.output)
    if after["restored_kernel_sha256"] != meta["restored_kernel_sha256"]:
        args.output.unlink()
        raise SystemExit("the stock HyperOS kernel changed")
    print(f"OK: {args.output} ({args.output.stat().st_size} B, sha256={dual.sha256_file(args.output)})")
    print(f"  stock HyperOS kernel unchanged ({after['restored_kernel_sha256']})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
