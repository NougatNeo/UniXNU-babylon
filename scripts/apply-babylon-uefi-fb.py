#!/usr/bin/env python3
"""Set the UEFI frame buffer geometry to this board's inner panel.

Upstream uefi-sheng's shengPkg/sheng.dsc hardcodes the sheng panel's
3048x2032 mode.  Babylon's inner panel is 2160x1916 with an 0x21c0 byte
stride; publishing the wrong GOP width makes UEFI, DarwinBoot and the XNU
panic screen draw with a 12192-byte row pitch while the display controller
scans 8640-byte rows, shearing every line on screen.

The board already carries SHENG_FB_WIDTH/SHENG_FB_HEIGHT in [firmware.defines];
rewrite the PCD defaults from them before EDK II builds the platform so the
shared uefi-sheng checkout does not need a babylon-only package.
"""
from pathlib import Path
import os
import re
import sys
import tomllib


def main():
    device = Path(os.environ.get("UNIXNU_DEVICE") or Path(__file__).resolve().parents[1])
    uefi_arg = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("UNIXNU_UEFI")
    if not uefi_arg:
        raise SystemExit(f"usage: {sys.argv[0]} <uefi-sheng> (or set UNIXNU_UEFI)")
    uefi = Path(uefi_arg)
    board = tomllib.loads((device / "board.toml").read_text())
    firmware = board["firmware"]
    defines = firmware.get("defines", {})
    width = defines.get("SHENG_FB_WIDTH")
    height = defines.get("SHENG_FB_HEIGHT")
    if not width or not height:
        raise SystemExit("board.toml [firmware.defines] needs SHENG_FB_WIDTH and SHENG_FB_HEIGHT")
    for label, value in (("SHENG_FB_WIDTH", width), ("SHENG_FB_HEIGHT", height)):
        if not str(value).isdigit() or not 0 < int(value) <= 0xFFFF:
            raise SystemExit(f"{label} must be a positive integer: {value!r}")
    dsc = uefi / firmware.get("dsc", "Platforms/Xiaomi/shengPkg/sheng.dsc")
    if not dsc.is_file():
        raise SystemExit(f"{dsc}: platform DSC not found")
    text = dsc.read_text()
    for pcd, value in (("PcdFrameBufferWidth", width), ("PcdFrameBufferHeight", height)):
        anchor = f"gSiliciumPkgTokenSpaceGuid.{pcd}|"
        pattern = re.compile(re.escape(anchor) + r"([0-9]+)")
        match = pattern.search(text)
        if not match:
            raise SystemExit(f"{dsc}: missing {anchor}<value>")
        if match.group(1) != str(value):
            text = pattern.sub(f"{anchor}{value}", text, count=1)
    dsc.write_text(text)
    print(f"UEFI frame buffer geometry: {width}x{height} ({dsc})")


if __name__ == "__main__":
    main()
