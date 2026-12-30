# UniXNU MixFold3（babylon）

**English** | [简体中文](README.zh-CN.md)

Part of [UniXNU](https://github.com/UniXNU/UniXNU). Xiaomi MIX Fold 3 (`babylon`, Qualcomm SM8550, 16 GB LPDDR5X, 512 GB UFS 4.0), built on [UniXNU-sm8550-common](https://github.com/UniXNU/UniXNU-sm8550-common), the [UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng) baseline, the community [UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon) base, and the [UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi) cellular stack.

Target: **iPadOS 27.0.1 (`24A446`, iPad17,3 / J820AP, XNU 12377.121.6)** by default (16 KiB CPU / 4 KiB GPU hybrid, `NativeMetal`, DPU 9.0 dual-OLED scanout, pure-kernel UFS/audio/display/USB/Wi-Fi/Bluetooth/camera, and the newly merged SDX70/Mav25 cellular stack), plus the **macOS 27.3 (`26C5035r`)** override. Android HyperOS dual-boot is preserved on the shared 512 GB `userdata`.

The structured hardware record is [porting.toml](porting.toml); each area carries its own completion level and evidence. Detailed bring-up notes are in [PORTING_NOTES.md](PORTING_NOTES.md).

> **Verification levels:** The base tablet features were verified on hardware by the upstream babylon port and are recorded in [porting.toml](porting.toml). The SDX70/Mav25 cellular stack added in this repository is **merged from UniXNU-fuxi and not yet built or booted on babylon**; treat it as experimental until its record moves past `planned`.

## Development milestones

Babylon development started in [NougatNeo/UniXNU-sheng](https://github.com/NougatNeo/UniXNU-sheng) (formerly `niuzicheng666-source/UniXNU-sheng`). Its GitHub Actions history from 2026-11-07 to 2026-12-14 recorded 296 workflow runs: 161 `package` builds (42 succeeded, 102 failed, 17 cancelled) and 135 documentation checks. On 2026-12-30 its `main`, `boot-progress-alloc-guard` and `touch-fts-clean` branches were merged into this repository's history, while the working tree follows the newer J3n5en base plus the UniXNU-fuxi cellular stack. Dates below are UTC+8 and come from those build logs, commits and bring-up notes.

| Date | Milestone |
| --- | --- |
| 2026-11-07 16:49 | First babylon board configuration (`6675ba1`) and first GitHub Actions run (17:26) in the `UniXNU-sheng` fork. |
| 2026-11-09 17:34 | First green `package` build (`f90bd20`): babylon FDT compiled into the boot image. |
| 2026-11-10 23:01 | Stock ABL device-tree preflight (`c5c2231`) replaces the locally built DTB in the image. |
| 2026-11-11 20:56 | Root layout moved to `root_lba=92224000` after F2FS is shrunk to 340 GiB; package #50 (`b87a4cb`, run `43024978579`) ships `images-27` and `installation-seed-27`. |
| 2026-11-20 18:15 | After board recovery, XNU platform-error output adds ESR/FAR/PC/LR (`58daf93`), making boot panics diagnosable. |
| 2026-11-23 03:09 | Build `f8f4367` reaches deep XNU boot; its panic is decoded to a GENI I2C `+0x68` external abort, and `48af3af` (12:22) isolates the backlight engines for one boot. |
| 2026-11-25/26 | Two 68–69 minute XNU runs reach APFS three-volume mount; build `e715b41` (run `45707836210`) exercises the BootProgress page and marks. |
| 2026-11-27 01:22 | ST FTS2 read-only touch probe path for babylon (`bd08d09`, `5eda682`); touch bring-up starts. |
| 2026-12-02 00:41 | FTS rail votes in millivolts and TCS handshake diagnostics (`c278d86`); the 4 MHz FTS2 path with fixed status read follows on 2026-12-03 (`49e28e1`). |
| 2026-12-09 01:06 | FTS2 touch events reported through the existing HID source (`2403537`) and scaled to device-tree maxima (`48b212e`, 17:27); green build `81670b9` (run `48290559493`, 19:21). |
| 2026-12-10 12:40 | GPU ZAP loading, module summaries and Wi-Fi userspace build (`09995e5`); kernel command line kept under the 1000-byte payload limit (`eb1b9cc` green 19:19); diagnostic ZAP/WaitFence row `1ede6ec` follows on 2026-12-11 (06:30 green). |
| 2026-12-13 20:57 | Sheng ZAP embedded, display arguments restored and Wi-Fi built on iPadOS 27 (`f30df7e`); green build `675610c` (run `49120330678`, 22:16). |
| 2026-12-14 12:59 | Ath12kWifi sync (`61c3fac`, `1846d2d`), babylon device files paired, weak AWDL power hook and cached-scan fix (`f47c04d`); final green build run `49216203888` at 13:00. |
| 2026-12-30 | The `UniXNU-sheng` history and branches merge with the `J3n5en/UniXNU-babylon` base plus the `UniXNU-fuxi` SDX70/Mav25 cellular stack; the README, credits and repository notes are rewritten and a new CI package build is triggered. |

## Status

| Feature | Status | Details |
| --- | --- | --- |
| CPU & memory | ✅ Working | SM8550 8-core (1×X3 + 4×A715/A710 + 3×A510), SMP, DVFS, TSENS thermal, 16K CPU / 4K GPU hybrid pages, 16 GB LPDDR5X; about 15.1 GiB usable to macOS, configurable compression limit |
| GPU | ✅ Working | Adreno 740 (`NativeMetal`), DCVS, LLCC, hardware GPU power/IFPC control |
| Internal display | ✅ Working | Dual OLED: inner 2160×1916 (DSI0) + outer 1080×2520 (DSI1), DPU 9.0 zero-copy scanout, native 60/120 Hz switching, clamshell fold switching, DSI 5-lane ULPS, backlight and panel power sequencing |
| External display | ✅ Working | USB-C DP Alt-Mode through the SM8550 DPU 9.0 / QMP v6 combo PHY path (`dp=3` on the macOS override) |
| Color & ambient light | ✅ Working | DPU 9.0 DSPP PCC Color Processing with 65-point Gamma-2.2 OLED compensation; on-ADSP ALS feeding `CoreBrightness` for True Tone / Night Shift |
| Video | ✅ Working | `QcomIris` hardware decode (H.264 / HEVC / VP9 / AV1) and encode (AVC / HEVC) through VideoToolbox |
| Storage | ✅ Working | 512 GB UFS 4.0 (`ShengUfs`, Gear 5 2-lane, HS-G4/G3 fail-safe), read-only EFS via RMTFS, APFS Data and HyperOS dual partition |
| Touch & input | ✅ Working | ST FingerTip FST2 inner panel (`0x3652`) + FTS5 outer panel (`0x3640`), four-finger touchpad toggle, lid/rotation via ADSP, `NativeHidInput` HID reports |
| Keyboard & cover | ✅ Working | Trackpad, backlight, Hall lid, keyboard cover MiAuth (`keyboard=1` on 24A446) |
| USB-C & OTG | ✅ Working | DWC3 device + xHCI host/OTG (`usb=1`), PM8550B eUSB2 repeater, `ArmDTPlatform` power tree, OTG sysctl/control-center switch |
| Wi-Fi & network | ✅ Working | WCN7850 Wi-Fi 7 (2.4/5 GHz), `awdl0` AirDrop / Handoff, USB Ethernet |
| AirDrop | ✅ Working | Native AWDL (`awdl0`), control-center toggle |
| Bluetooth | ✅ Working | WCN7850 HCI, BlueTool + native daemon, audio and HID; `bluetooth=1` |
| Audio & microphone | ✅ Working | Dual `CS35L41` speakers + `WCD938x` SoundWire, bottom microphone with 48 kHz Xiph RNNoise on CoreAudio (`ShengAudio.driver`) |
| Battery & charging | ✅ Working | Dual-cell gauge (4700 mAh design), Mi-PPS 67 W authentication, 80 % bypass and thermal protection, diagnostics via `kern.unixnu_charger_diag` |
| Sleep & wake | ✅ Working | Display standby, fold-closed battery deep sleep and power-button wake on the outer display, PSCI idle |
| Ambient light & sensors | ✅ Working | ADSP SSC sensors, hinge angle, hall, auto-rotation, ALS color temperature and True Tone |
| Touch ID / unlock | ✅ Working | Side `fpc1020` + QSEE TA path, `BabylonTouchControl` / `BabylonUnlock` lock-screen integration |
| Buttons & LED | ✅ Working | Power/volume keys, status LED |
| Camera | ✅ Working | Quad-camera bring-up, 4-slice parallel ISP, pure-kernel Virtual UVC 1.1 (`stage=11`) exposing rear main `IMX800`, rear ultrawide `OV13B10` and fold-following front `OV20B` to Apple `UVCAssistant` |
| Cellular (SDX70 / Mav25) | 🧪 Merged, untested | Ported from UniXNU-fuxi: `drivers/QcomSdx70Baseband`, `package/ModemProbe.cpp`, `babylon-cellular` runtime daemon, Mav25 bbfw staging, `/baseband` ADT, `modem=1`, vmm-hide patch. Not yet built or booted on babylon; see [Cellular stack](#cellular-stack) |
| Apple services | ✅ Working | Apple ID / iCloud, Mac App Store, AirPlay, Apple Music (optional native FairPlay extraction), AppleAuthStore compatibility |
| Dual boot | ✅ Working | Stock HyperOS preserved in `userdata`; `fastboot boot` pure-RAM testing; Apple Startup Manager and HyperOS selector; stock `boot_a` backup restores everything |

## What this repository adds

This repository is the community babylon base from [J3n5en/UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon) with the SDX70/Mav25 cellular stack from [UniXNU/UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi) merged on top.

- **Base (J3n5en/UniXNU-babylon):** iPadOS 27.0.1 (24A446) profile and macOS 27.3 (26C5035r) override, all babylon hardware bring-up, ABI fixtures, site apps, drivers and the original babylon documentation.
- **Cellular (UniXNU/UniXNU-fuxi):** `QcomSdx70Baseband` submodule, `package/ModemProbe.cpp` board adapter, `scripts/build-babylon-runtime.py` `QcomCellularAgent` build and launchd integration, ADT baseband properties, and `patches/xnu-12377/babylon-vmm-present-proc-filter.patch`.
- **Submodule fixes:** `drivers/ShengUfs` is moved from the unreachable `0f59d3b8` pin to fuxi's `d9cdb02c`, which exports the `native_ufs_part_find/read` hooks used by ModemProbe and still applies `scripts/apply-shengufs-root-base.py`.
- **Launch policy:** `package/BootWatchdogPolicy.c` keeps `com.apple.CommCenter`, `com.apple.locationd` and `com.apple.identityservicesd` active under `lite=1`.
- **History merge:** the 2026-11-07 to 2026-12-14 babylon development branches from `NougatNeo/UniXNU-sheng` (`main`, `boot-progress-alloc-guard`, `touch-fts-clean`) are merged into this repository's history; the tree stays on the newer J3n5en base plus fuxi cellular stack so old sheng files never overwrite newer babylon work.

### Cellular stack

The cellular path is entirely read-only with respect to the device's modem partitions during bring-up:

- `package/ModemProbe.cpp` runs from `native_legacy_display_late_probe()` after `sheng_audio_probe()` when boot argument `modem=1` is present (iPadOS only; macOS builds omit the baseband objects).
- UFS GPT partitions `modemst1`, `modemst2`, `fsc` and `fsg` are preloaded read-only into the RMTFS window at `0x9c900000` (2.5 MiB); `modem_a`/`modem_b` FAT volumes are served from a bounded RAM TFTP overlay. No write is issued to flash.
- ADT nodes: `/chosen/coachz-baseband=1`, `/chosen/xigua-uim-reprovision=1`, `/product/baseband-chipset=mav25`, and `/baseband` (`compatible=baseband,n41`, `model=mav25`, `chip-id=0x001F30E1`, `num-sim-slots=2`, `transport=pcie`).
- `scripts/build-babylon-runtime.py` compiles `drivers/QcomSdx70Baseband/userspace/QcomCellularAgent.mm` into the addon (`bin/babylon-cellular` → `/usr/libexec/babylon-cellular`, label `org.unixnu.babylon.cellular`), merges its LaunchDaemon into the launchd cache, and stages `bbfw/apticket.der` from the unsigned IM4M fallback. At boot, `babylon-cellular` extracts `/usr/standalone/update/Mav25.Release.bbfw` from the mounted OS image into `/private/var/ngpu/preboot`, restarts `CommCenter` / `abm-helper` when needed, and publishes `pdp_ip0` SCDynamicStore session keys.
- `patches/xnu-12377/babylon-vmm-present-proc-filter.patch` makes `CommCenter`, `abm-helper`, `cellularcertd`, `WirelessRadioManagerd` and related daemons read `kern.hv_vmm_present` as 0 while AMFI still sees `/defaults/vmm-present`.

**Current limits:** the cellular stack has not been built or booted on babylon yet; whether the iPadOS 27.0.1 (iPad17,3) OS image contains `/usr/standalone/update/Mav25.Release.bbfw` is unverified; voice calls have no audio routing yet because `fuxi_audio_voice_callbacks` currently resolves to a weak default returning `nullptr` (the `QcomCs35l41Audio` VCPM voice callbacks remain to be adapted). EFS writes remain in memory until reboot.

## Hardware and prerequisites

| Item | Requirement | Notes |
| --- | --- | --- |
| Device | Xiaomi MIX Fold 3 (`babylon`) | Do not flash images built for other devices; RAM SKU 16 GB, storage 512 GB |
| Bootloader | Unlocked | Fastboot access required; keep a backup of the stock `boot_a` |
| Host (local build) | Apple Silicon or Intel Mac with Xcode 26.x, Homebrew LLVM/lld, `dtc`, `mtools`, `ipsw`, `zstd`, Python 3 | CI uses `macos-26`; packaging calls `scripts/package.sh` |
| Stock firmware | HyperOS `OS3.0.304.0.WMVCNXM` (Android 16) archive | URL, SHA-256 and MD5 are pinned in [board.toml](board.toml); `scripts/extract-files.py` extracts proprietary inputs listed in `proprietary-files.txt` |
| Apple OS input | iPadOS 27.0.1 `24A446` restore (iPad17,3) for the default profile; macOS 27.3 `26C5035r` restore for the macOS override | URLs are pinned in the matching `UniXNU` OS profile; IPSW files are never committed |

### Partition planning (512 GB `userdata`)

`userdata` spans 4 KiB LBAs `3094592..124322810` (462.45 GiB). Two layouts are configured in [board.toml](board.toml):

- **iPadOS 27 default profile:** `native-ufs-root-base=92224000` with a 96 GiB Data seed (`payload.runtime.data_gib=96`), keeping a larger stock HyperOS allocation.
- **macOS 27.3 override:** `native-ufs-root-base=36665600` with a 315 GiB Data seed, shrinking HyperOS to 128 GiB and using the 334.39 GiB tail (16.4 GiB macOS root + 315 GiB Data + 1 GiB log).

Choose one layout, back up all personal data and the stock `boot_a` first, and never `fastboot flash userdata` on a dual-boot device. Root images are written at the configured `root_lba` byte offset; see [PORTING_NOTES.md](PORTING_NOTES.md) and the [dual-system guide](https://unixnu.com/porting/dual-system-partition).

## Setup, CI Build, and Flashing

### 1. Fork and select the workflow

Fork this repository and run CI from `main` (or a release tag you create). Companion revisions are pinned in [configs/companion-pins.toml](configs/companion-pins.toml) (`UniXNU`, `NativeMetal`, `uefi-sheng`), so leave `unixnu_ref` and `nativemetal_ref` empty unless intentionally testing another revision.

### 2. Account, seed, and Data size

- **Username / password:** the default admin is `unixnu` (auto-login, setup skipped). Set the GitHub secret `UNIXNU_LAB_PASSWORD` (falls back to `password`); change it after first login. Local seeds accept `--user NAME:PASSWORD` in `make-macos-data-seed.py`.
- **Platform seed (optional):** workflow input `unique_chip_id` or secret `UNIXNU_UNIQUE_CHIP_ID` (8 hexadecimal digits, default `00000001`). First-time Data initialization (`aks-data-identity=2`) creates a per-device AKS identity; normal boots use `aks-data-identity=1` so existing keychains and Apple ID logins survive upgrades. A custom seed also derives unique Wi-Fi/Bluetooth MAC addresses.
- **Data size:** board defaults are 96 GiB for iPadOS 27 and 315 GiB for the macOS override. Override with input `data_size_gib` when repartitioning (used only when `init_data=true`). The CI caches and uploads the generated `runtime/data.dbr` as the `installation-seed-*` artifact; keep a copy if you want to preserve the same installation across rebuilds.

### 3. Optional proprietary files

- **Vendor firmware:** `scripts/package.sh` extracts the files listed in [proprietary-files.txt](proprietary-files.txt) from the pinned HyperOS archive in [board.toml](board.toml) (or `--vendor-source PATH`). Set `--skip-extract` / `UNIXNU_ALLOW_MISSING_FIRMWARE=1` only for a clean OSS build without firmware.
- **Apple Music FairPlay (optional):** playback works through `MusicBridge` out of the box. For native FairPlay, extract `libCoreFP.so`, `libFPDIFor3P.so`, `libCoreADI.so`, `libCoreLSKD.so` and `libstoreapi.so` from an `arm64-v8a` Apple Music APK into `/private/var/db/unixnu-corefp/lib/` on the tablet and reload `org.unixnu.corefp-helper`.

### 4. Apple IPSW and root image (first install only)

1. Download Apple's iPadOS 27.0.1 `24A446` restore for `iPad17,3` (URL in the `ipados-27.0.1-24A446` profile of `UniXNU`), or the macOS 27.3 `26C5035r` restore for the macOS override.
2. Prepare the partition layout described above, preserving the HyperOS region for dual boot.
3. Build the root disk image with `UniXNU` checked out at the revision pinned in `configs/companion-pins.toml`:

```sh
# Default iPadOS 27.0.1 (24A446) profile
./unixnu build userdata -D ../UniXNU-babylon --os 27 \
  --ipsw /path/to/iPad17,1,iPad17,2,iPad17,3,iPad17,4_27.0.1_24A446_Restore.ipsw --dry-run
./unixnu build userdata -D ../UniXNU-babylon --os 27 \
  --ipsw /path/to/iPad17,1,iPad17,2,iPad17,3,iPad17,4_27.0.1_24A446_Restore.ipsw

# macOS 27.3 override (only when using the macOS layout)
./unixnu build userdata -D ../UniXNU-babylon --os macos-27 \
  --ipsw /path/to/UniversalMac_27.3_26C5035r_Restore.ipsw --dry-run
./unixnu build userdata -D ../UniXNU-babylon --os macos-27 \
  --ipsw /path/to/UniversalMac_27.3_26C5035r_Restore.ipsw
```

Write the resulting root image to the configured `root_lba` of `userdata` using the procedure in [PORTING_NOTES.md](PORTING_NOTES.md) / the UniXNU dual-system guide. Skip this step on upgrades to keep existing APFS Data and HyperOS intact.

### 5. Run CI

In your fork: **Actions → `package` → Run workflow**:

| Input | Value |
| --- | --- |
| `os` | `27` for iPadOS 27.0.1 (`24A446`) default; `macos` for macOS 27.3 (`26C5035r`); `26` / `17` for the legacy iPadOS profiles |
| `page_size` | `16k` (16 KiB CPU + 4 KiB GPU hybrid; the only supported option for 27/macOS) |
| `ram` | `16gb` for babylon's 16 GB SKU, or `all` to build `boot-8gb.img`, `boot-12gb.img` and `boot-16gb.img` |
| `init_data` | `true` for a first installation seed; `false` to reuse a cached/uploaded `data.dbr` |
| `data_size_gib` | Empty to use the board default; otherwise the Data volume size in GiB |
| `unixnu_ref`, `nativemetal_ref` | Leave empty (pinned by `configs/companion-pins.toml`) |

Equivalent CLI dispatch:

```sh
gh workflow run package.yml -f os=27 -f page_size=16k -f ram=16gb -f init_data=true
```

Download the `images-<os>-16k-*` artifact (`boot-16gb.img`, `payload.img`, `kernel.macho`, `package.manifest.json`) and optionally keep `installation-seed-*`.

### 6. Boot and flash

```sh
# Pure-RAM test first: nothing is written to the device
fastboot boot boot-16gb.img

# Only after the RAM boot passes: install permanently on the active slot
fastboot flash boot_a boot-16gb.img
fastboot reboot
```

- The default workflow `os` value is `macos`; explicitly choose `os=27` to build the iPadOS 27.0.1 default profile and cellular stack.
- Keep a stock `boot_a` backup: `fastboot flash boot_a stock-boot_a-hyperos.img` restores the factory HyperOS boot path at any time.
- Do not `fastboot flash userdata` on a dual-boot device; only the Data seed (`data.dbr`) is distributed by CI, not a full root image.
- For local builds, `scripts/package.sh --os 27 --page-size 16k --ram 16gb --gpu-backend native --unixnu ../UniXNU --uefi ../uefi-sheng` wraps the same flow; `scripts/preflight_audit.py --no-cache` runs Gate A/C/D checks on a completed build tree.
- Host-only checks in `scripts/check-*-host.py` require macOS with Xcode/Homebrew LLVM; they are not a substitute for on-device verification.

## Repository layout

| Path | Contents |
| --- | --- |
| [board.toml](board.toml) | Board configuration: SM8550 SoC, iPadOS 27.0.1 default profile, macOS 27.3 override, ADT, boot arguments, partition geometry, runtime tools |
| [porting.toml](porting.toml) | Structured porting record; every subsystem has inputs, findings, completion criteria, limits and evidence |
| [PORTING_NOTES.md](PORTING_NOTES.md) | Chinese bring-up log, hardware register contracts and field troubleshooting notes |
| [configs/](configs/) | Kernel defconfigs (`sheng_ipados27_defconfig`, `sheng_macos_defconfig`, 4K variants) and `companion-pins.toml` |
| [dts/babylon.dts](dts/babylon.dts) | Board DTS: memory layout, reservation approach, touch/display/power nodes |
| [patches/](patches/) | XNU patch series for `xnu-12377` (`patches/xnu-12377/series`) including the babylon vmm-hide patch |
| [package/](package/) | Board kernel code: probes, DPU 9.0 backend, camera/ISP, Virtual UVC, sensors, `ModemProbe.cpp`, watchdog policy |
| [drivers/](drivers/) | Submodules: `ShengUfs`, `ShengHidInput`, `NativeTouchID`, `QcomSdx70Baseband`, `QcomDwc3`, `QcomIris`, `QcomCamera`, `QcaBluetooth`, `Ath12kWifi`, `ShengNovatekTouch`, `ShengPreflight` |
| [hal/](hal/) | CoreAudio `ShengAudio.driver` plugin and bundled Xiph RNNoise data |
| [tools/](tools/) | `BabylonTouchControl`, `BabylonUnlock`, camera and dual-boot utilities |
| [tests/](tests/) | Host ASan+UBSan regression tests (Gate C) |
| [scripts/](scripts/) | Packaging (`package.sh`), runtime (`build-babylon-runtime.py`), kernel archive (`build-gop-legacy-display-27.py`), flash/dual-boot helpers and host checks |
| [firmware/](firmware/) | Firmware metadata/inputs referenced by `proprietary-files.txt`; vendor binaries are ignored or extracted locally |

## Acknowledgements and credits

This port exists because many people and projects shared their work in the open. Thank you to everyone below; if anything is missing or misattributed, please open an issue and it will be corrected.

### Upstream UniXNU and original author

- **[UniXNU/UniXNU](https://github.com/UniXNU/UniXNU)** — the UniXNU framework, component catalog, OS profiles, XNU prelink tooling, build system and common scripts. The README structure of this repository follows the upstream UniXNU device-repository style authored in UniXNU.
- **[UniXNU/UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng)** — the original UniXNU-sheng device repository and its author's board baseline, README conventions, boot/watchdog policy, power handling and SM8550 bring-up patterns. This project would not exist without it.
- **[UniXNU/UniXNU-sm8550-common](https://github.com/UniXNU/UniXNU-sm8550-common)** — shared SM8550 platform support: `Sm8550Platform` kits, DPU 9.0, I2C/SPMI/GENI, SMMU, QRTR, TFTP, monaco/memory primitives and patches.
- **[UniXNU/uefi-sheng](https://github.com/UniXNU/uefi-sheng)** (and its Mu-Silicium / Project SILICIUM lineage) — SM8550 UEFI firmware and dynamic memory-map support used to boot the payload.
- **[UniXNU/NativeMetal](https://github.com/UniXNU/NativeMetal)** — native Adreno 740 Metal backend used for GPU acceleration.

### Base repository and babylon bring-up

- **[J3n5en/UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon)** — the complete community babylon base on which this repository is built. Its history is preserved here; it provides the iPadOS 27.0.1 and macOS 27.3 profiles, display/touch/GPU/audio/camera/power drivers, ABI fixtures, tools, tests, and documentation. All non-cellular work in this repository originates there.
- **[NougatNeo/UniXNU-sheng](https://github.com/NougatNeo/UniXNU-sheng)** (formerly `niuzicheng666-source/UniXNU-sheng`, our earlier babylon fork) — initial babylon bring-up and Wi-Fi scan fixes (`touch-fts-clean` branch), including files that J3n5en's base also retained: `dts/babylon.dts`, `scripts/fetch-babylon-abldtb.py`, and `scripts/apply-shengufs-root-base.py`. Its babylon branches and 296-run Actions history are preserved in this repository's merged history.
- **[UniXNU/UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi)** — the Xiaomi 13 (`fuxi`) port by the UniXNU community, source of the entire SDX70/Mav25 cellular stack ported here: `QcomSdx70Baseband` integration, `package/ModemProbe.cpp`, the `QcomCellularAgent` userspace daemon and launchd integration, Mav25 bbfw preboot staging, `/baseband` ADT identity, `modem=1`, the vmm-hide process filter patch, and the reachable `ShengUfs` pin `d9cdb02c`.
- **[UniXNU/QcomSdx70Baseband](https://github.com/UniXNU/QcomSdx70Baseband)** — self-contained SDX70 MPSS / IPA v5.5 / IMS / CommCenter bridge and `QcomCellularAgent`; it in turn credits `ljhhkx529/QcomBaseband` for earlier QRTR/GLINK work.

### Touch and folding-device references

- **[qiumochen/UniXNU-zizhan](https://github.com/qiumochen/UniXNU-zizhan)** — the Xiaomi MIX Fold 2 (`zizhan`, SM8475) UniXNU port, our reference for foldable ST FingerTip touch handling, reserved-memory/DTS generation approach and `pong_fts` input-stack behavior; its README/third-party-notice conventions also informed this documentation.
- **[Chengdong-Yu/UniXNU-pong](https://github.com/Chengdong-Yu/UniXNU-pong)** — the upstream foldable baseline from which zizhan derives; reference for the Pong input/FTS stack lineage.

### Other projects and references

- **[GuangYiDing/OPPO-Pad-Mini-macOS-Release](https://github.com/GuangYiDing/OPPO-Pad-Mini-macOS-Release)** — system engineering and interaction references: touch control center / Liquid Glass virtual keyboard / custom lock screen, native multi-rate `TimingElements`, 4-slice parallel ISP, OLED DSI ULPS, USB-C OTG safety policy, `DarwinBoot` per-device identity, PMIC SDAM boot guard, dual-boot layout and documentation structure.
- **[lenzhang/UniXNU-xiaomipad8pro](https://github.com/lenzhang/UniXNU-xiaomipad8pro)** and **[mccding/Snapdragon8Elite-Hackintosh](https://github.com/mccding/Snapdragon8Elite-Hackintosh)** — Snapdragon macOS porting, sandbox compatibility and peripheral debugging references.
- **[ianchb/xiaomi-mipps-auth](https://github.com/ianchb/xiaomi-mipps-auth)** — Xiaomi Mi-PPS 67 W charging authentication protocol reference.
- **[ianchb/sm8550-mainline](https://github.com/ianchb/sm8550-mainline)** — SM8550 mainline DTS facts used by the SoC kit and board DTS.
- **Qualcomm / Linux kernel / Mesa Turnip / Apple open-source releases** — baseband, IPA, WCN7850, Adreno and XNU/IOKit reference headers and drivers; `IOHIDFamily`, `IOStorageFamily`, `AvailabilityVersions`, `libplatform`, `libdispatch` and `libpthread` sources pinned in [unixnu.lock](unixnu.lock).
- **Xiph.Org RNNoise** and **Mbed TLS** — voice/microphone noise suppression data in `hal/rnnoise` and the AppleAuthStore/Anisette compatibility build inputs.
- **[UniXNU/Ath12kWifi](https://github.com/UniXNU/Ath12kWifi)**, **[UniXNU/QcaBluetooth](https://github.com/UniXNU/QcaBluetooth)**, **[UniXNU/QcomDwc3](https://github.com/UniXNU/QcomDwc3)**, **[UniXNU/QcomIris](https://github.com/UniXNU/QcomIris)**, **[UniXNU/QcomCamera](https://github.com/UniXNU/QcomCamera)**, **[UniXNU/ShengUfs](https://github.com/UniXNU/ShengUfs)**, **[UniXNU/ShengHidInput](https://github.com/UniXNU/ShengHidInput)**, **[UniXNU/NativeTouchID](https://github.com/UniXNU/NativeTouchID)**, **[UniXNU/ShengNovatekTouch](https://github.com/UniXNU/ShengNovatekTouch)** and **[UniXNU/ShengPreflight](https://github.com/UniXNU/ShengPreflight)** — the driver and preflight submodules pinned in this repository.

## Record and license

- Porting record: [porting.toml](porting.toml) (subsystem status, limits, evidence and next actions; rendered by the UniXNU documentation site).
- License: [BSD-2-Clause-Patent](LICENSE) for this device repository; imported components and submodules retain their own file-level SPDX identifiers and licenses. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

This project is not affiliated with Apple, Qualcomm or Xiaomi. Use at your own risk; keep backups and prefer pure-RAM `fastboot boot` testing.
