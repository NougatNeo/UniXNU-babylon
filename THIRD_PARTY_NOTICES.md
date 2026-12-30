# Third-party source notices

This device repository contains or builds against separately licensed projects. Device-level
code is under [BSD-2-Clause-Patent](LICENSE); imported files, submodules and generated inputs
retain their own SPDX identifiers and upstream licenses.

## UniXNU projects

- [UniXNU/UniXNU](https://github.com/UniXNU/UniXNU): core framework, scripts, profiles and
  components used by the assembled build tree.
- [UniXNU/UniXNU-sm8550-common](https://github.com/UniXNU/UniXNU-sm8550-common): shared SM8550
  platform kits and patches pinned in `feeds.toml` and `unixnu.lock`.
- [UniXNU/UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng): baseline board repository,
  README conventions, boot/watchdog policy patterns and SM8550 bring-up reference.
- [UniXNU/uefi-sheng](https://github.com/UniXNU/uefi-sheng): UEFI firmware with the
  Mu-Silicium / Project SILICIUM lineage; its own license and submodule licenses apply.
- [UniXNU/NativeMetal](https://github.com/UniXNU/NativeMetal): native Adreno Metal backend.
- Submodules pinned in `.gitmodules`: `UniXNU/ShengUfs`, `UniXNU/ShengHidInput`,
  `UniXNU/NativeTouchID`, `UniXNU/ShengNovatekTouch`, `UniXNU/ShengPreflight`,
  `UniXNU/QcomSdx70Baseband`, `UniXNU/QcomDwc3`, `UniXNU/QcomIris`, `UniXNU/QcomCamera`,
  `UniXNU/QcaBluetooth`, `UniXNU/Ath12kWifi`. Each submodule keeps its own history, license and
  per-file SPDX headers.
- [UniXNU/UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi): cellular integration and
  reference for the ported `ModemProbe.cpp`, runtime agent staging and vmm-hide patch.
  `UniXNU/QcomSdx70Baseband` in turn credits `ljhhkx529/QcomBaseband` for earlier QRTR/GLINK work.

## Base repository and touch reference

- [J3n5en/UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon): this repository is derived
  from it and keeps its full commit history; files from it retain their authors and licenses.
- [NougatNeo/UniXNU-sheng](https://github.com/NougatNeo/UniXNU-sheng) (formerly
  `niuzicheng666-source/UniXNU-sheng`): earlier babylon bring-up fork; `dts/babylon.dts`,
  `scripts/fetch-babylon-abldtb.py` and `scripts/apply-shengufs-root-base.py` originate there.
  Its babylon branches and build history are preserved in this repository's merged history.
- [qiumochen/UniXNU-zizhan](https://github.com/qiumochen/UniXNU-zizhan) and
  [Chengdong-Yu/UniXNU-pong](https://github.com/Chengdong-Yu/UniXNU-pong): foldable ST FingerTip
  touch handling, reserved-memory/DTS approach and Pong input-stack reference; see
  `dts/babylon.dts` for the specific references.

## Other references

- [GuangYiDing/OPPO-Pad-Mini-macOS-Release](https://github.com/GuangYiDing/OPPO-Pad-Mini-macOS-Release),
  [lenzhang/UniXNU-xiaomipad8pro](https://github.com/lenzhang/UniXNU-xiaomipad8pro),
  [mccding/Snapdragon8Elite-Hackintosh](https://github.com/mccding/Snapdragon8Elite-Hackintosh),
  [ianchb/xiaomi-mipps-auth](https://github.com/ianchb/xiaomi-mipps-auth) and
  [ianchb/sm8550-mainline](https://github.com/ianchb/sm8550-mainline): system engineering,
  device-tree and charging-protocol references credited in the READMEs.
- XNU patches under `patches/` modify Apple's XNU (Apple Public Source License 2.0); the patch
  files are distributed under the same license as the XNU files they change.
- iPadOS and macOS components are obtained from Apple's restore service by the build scripts;
  no Apple restore binaries are stored in this repository. The HyperOS firmware archive listed
  in `board.toml` is downloaded and extracted locally by `scripts/extract-files.py`; vendor
  binaries listed in `proprietary-files.txt` are not committed.
- `hal/rnnoise` contains Xiph.Org RNNoise-derived data and code; Mbed TLS is used by the
  AppleAuthStore compatibility build. Both retain their upstream licenses.
- Source pins for `IOHIDFamily`, `IOStorageFamily`, `AvailabilityVersions`, `libplatform`,
  `libdispatch`, `libpthread` and `corecrypto` are recorded in `unixnu.lock`.

The device-level license does not replace any component's file-level license.
