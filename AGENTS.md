# Agent instructions

This repository is the UniXNU device repository for Xiaomi MIX Fold 3 (`babylon`, SM8550).
It owns babylon board configuration, peripherals, firmware selection, partition layout,
power policy and packaging. Shared SM8550 resources and operations belong to
`UniXNU-sm8550-common`. The documentation site, component catalog and common build tools
belong to `UniXNU`.

Read the following before editing:

| Task | Required reading |
| --- | --- |
| Every port | [README.md](README.md), [porting.toml](porting.toml), [Porting](https://unixnu.com/porting/), [repository format](https://unixnu.com/porting/device-repository), [component catalog](https://unixnu.com/reference/components) |
| Hardware | [Device trees](https://unixnu.com/porting/device-tree), [matching](https://unixnu.com/drivers/device-tree-matching), selected SoC README and DTSI |
| Components | Selected component README, catalog metadata, build interface, relevant source |
| Kernel | Selected OS profile, XNU source, [patch reference](https://unixnu.com/xnu/source-and-patches), ordered patch series |
| Images | [Prelink](https://unixnu.com/concepts/prelink), [payload](https://unixnu.com/concepts/payload), [UEFI firmware](https://unixnu.com/porting/uefi-firmware) |
| Verification | [Building](https://unixnu.com/building), [bring-up](https://unixnu.com/porting/bring-up) |
| Migration | [Migration guide](https://unixnu.com/porting/migration) |

Search UniXNU's `components.toml` and read existing implementations before
adding a capability. Select components by interface, hardware scope, OS
ABI, and board dependencies. Use canonical component names in sources,
paths, build commands, and dependencies. Preserve source filenames,
runtime classes, bundle IDs, plugin filenames, symbols, and protocol IDs.

Use `dts/babylon.dts` for board hardware and include the selected SoC DTSI.
Keep GPU votes and signed ZAP firmware inputs with the board. Inspect
`local.toml` and CLI overrides before changing source pins.

babylon's default profile is `ipados-27.0.1-24A446` (iPad17,3; 16 KiB CPU /
4 KiB GPU hybrid). The `os_overrides."macos-27.3-26C5035r"` profile is the
macOS override. The cellular stack is ported from `UniXNU/UniXNU-fuxi`
(`package/ModemProbe.cpp`, `drivers/QcomSdx70Baseband`, `babylon-cellular`
runtime, `patches/xnu-12377/babylon-vmm-present-proc-filter.patch`).

## Attribution

Keep upstream credits intact. When porting or borrowing code, update the
file header and the Acknowledgements section in both `README.md` and
`README.zh-CN.md`, and describe the source in the commit message. Never
remove another contributor's name or repository reference. Third-party
licenses and submodule notices are summarized in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Build commands

Run from the UniXNU core checkout:

```sh
./unixnu defconfig sheng_ipados27_defconfig --device ../UniXNU-babylon
./unixnu status --device ../UniXNU-babylon --json
./unixnu tree --device ../UniXNU-babylon
./unixnu build kernel --device ../UniXNU-babylon --os 27
```

For the macOS override use `sheng_macos_defconfig` and `--os macos-27`.
CI runs `.github/workflows/package.yml` (`os=27`, `page_size=16k`,
`ram=16gb` for the 16 GB SKU). Local packaging goes through
`scripts/package.sh --os 27 --page-size 16k --ram 16gb --gpu-backend native`.
Before flashing or booting a device, follow the README's backup and
pure-RAM `fastboot boot` guidance; never flash firmware or `userdata` on a
device without explicit confirmation and a verified stock `boot_a` backup.

Use the README for firmware and payload inputs. Run existing checks
relevant to the change. Report commands, outputs, missing inputs, and
hardware observations separately. Record device boot, storage, display,
input, and GPU checkpoints.

Update relevant English and Chinese site pages in UniXNU. Write concise
English for this repository. Describe current behavior with direct
statements and ordinary punctuation. Keep `README.md` and `README.zh-CN.md`
in sync.

## Porting record

Read `porting.toml` and the
[record guide](https://unixnu.com/porting/records) before implementation.
For storage, also read the [UFS guide](https://unixnu.com/porting/ufs).
Update each affected area's findings or evidence with its code change:
every area whose `paths` match a changed file must record the change, or
the `Device documentation` workflow rejects the commit. The documentation
site renders this same record. Follow its schema and completion levels for
both maintainer and agent work.
