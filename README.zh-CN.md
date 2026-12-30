# UniXNU babylon

[English](README.md) | **简体中文**

属于 [UniXNU](https://github.com/UniXNU/UniXNU)。小米 MIX Fold 3（`babylon`，高通 SM8550，16 GB LPDDR5X，512 GB UFS 4.0），基于 [UniXNU-sm8550-common](https://github.com/UniXNU/UniXNU-sm8550-common)、[UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng) 基线、社区 [UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon) 底座以及 [UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi) 蜂窝栈。

目标：默认 **iPadOS 27.0.1（`24A446`，iPad17,3 / J820AP，XNU 12377.121.6）**（16 KiB CPU / 4 KiB GPU 混合页、`NativeMetal`、DPU 9.0 双 OLED 直接扫描、纯内核 UFS/音频/显示/USB/Wi-Fi/蓝牙/相机，以及本次合并的 SDX70/Mav25 蜂窝栈），另带 **macOS 27.3（`26C5035r`）** 覆盖配置。512 GB `userdata` 上保留原厂 Android HyperOS 双系统。

结构化硬件记录见 [porting.toml](porting.toml)，每个分区带有各自的完成级别与证据；详细调试与移植日志见 [PORTING_NOTES.md](PORTING_NOTES.md)。

> **验证级别说明：** 平板基础功能由上游 babylon 移植在真机验证，记录在 [porting.toml](porting.toml) 中。本仓库新增的 SDX70/Mav25 蜂窝栈 **合并自 UniXNU-fuxi，尚未在 babylon 上构建或开机验证**；在记录状态离开 `planned` 之前请视为实验性功能。

## 开发历程

babylon 的早期开发在 [NougatNeo/UniXNU-sheng](https://github.com/NougatNeo/UniXNU-sheng)（原 `niuzicheng666-source/UniXNU-sheng`）进行。其 GitHub Actions 历史从 2026-11-07 到 2026-12-14 共记录 296 次工作流运行：161 次 `package` 构建（42 次成功、102 次失败、17 次取消）和 135 次文档检查。2026-12-30 将其 `main`、`boot-progress-alloc-guard` 与 `touch-fts-clean` 分支合并进本仓库历史，工作树沿用较新的 J3n5en 底座加 UniXNU-fuxi 蜂窝栈。以下时间为 UTC+8，取自这些构建日志、提交记录与移植笔记。

| 时间 | 节点 |
| --- | --- |
| 2026-11-07 16:49 | `UniXNU-sheng` fork 完成首笔 babylon 板级配置（`6675ba1`），17:26 触发首次 GitHub Actions 运行。 |
| 2026-11-09 17:34 | 首次绿色 `package` 构建（`f90bd20`）：将 babylon FDT 编译进 boot image。 |
| 2026-11-10 23:01 | 预检改为提取原厂 ABL 设备树（`c5c2231`），替换镜像中的本地 DTB 构建。 |
| 2026-11-11 20:56 | F2FS 收缩到 340 GiB 后根布局迁到 `root_lba=92224000`；package #50（`b87a4cb`，run `43024978579`）产出 `images-27` 与 `installation-seed-27`。 |
| 2026-11-20 18:15 | 换板恢复后，XNU 平台错误输出补充 ESR/FAR/PC/LR（`58daf93`），启动 panic 可诊断。 |
| 2026-11-23 03:09 | 构建 `f8f4367` 进入深层 XNU 启动；panic 解码为 GENI I2C `+0x68` 外部中止，`48af3af`（12:22）隔离背光引擎做单变量启动验证。 |
| 2026-11-25/26 | 两轮 68–69 分钟的 XNU 运行到达 APFS 三卷挂载；构建 `e715b41`（run `45707836210`）验证 BootProgress 启动页与标记。 |
| 2026-11-27 01:22 | babylon 的 ST FTS2 只读触控探测路径（`bd08d09`、`5eda682`）；触控 bring-up 开始。 |
| 2026-12-02 00:41 | FTS 电源轨毫伏投票与 TCS 握手诊断（`c278d86`）；2026-12-03 修正状态读取并走 4 MHz FTS2 路径（`49e28e1`）。 |
| 2026-12-09 01:06 | FTS2 触控事件通过现有 HID 源上报（`2403537`）并按设备树上限缩放坐标（`48b212e`，17:27）；绿色构建 `81670b9`（run `48290559493`，19:21）。 |
| 2026-12-10 12:40 | GPU ZAP 加载、模块摘要与 Wi-Fi 用户态构建（`09995e5`）；内核命令行控制在 payload 1000 字节限制内（`eb1b9cc`，19:19 绿色）；诊断 ZAP/WaitFence 行 `1ede6ec` 于 2026-12-11（06:30 绿色）。 |
| 2026-12-13 20:57 | 内嵌 sheng ZAP、恢复显示参数并在 iPadOS 27 上构建 Wi-Fi（`f30df7e`）；绿色构建 `675610c`（run `49120330678`，22:16）。 |
| 2026-12-14 12:59 | 同步 Ath12kWifi（`61c3fac`、`1846d2d`）、配对 babylon 设备文件、AWDL 电源钩子改为弱默认并修复缓存扫描（`f47c04d`）；最后一次绿色构建 run `49216203888`（13:00）。 |
| 2026-12-30 | 将 `UniXNU-sheng` 的历史与分支同 `J3n5en/UniXNU-babylon` 底座及 `UniXNU-fuxi` 的 SDX70/Mav25 蜂窝栈合并；重写 README、致谢与仓库说明，并触发新的 CI package 构建。 |

## 状态

| 功能 | 状态 | 说明 |
| --- | --- | --- |
| CPU 与内存 | ✅ 可用 | SM8550 八核（1×X3 + 4×A715/A710 + 3×A510），SMP、DVFS、TSENS 温控，16K CPU / 4K GPU 混合页，16 GB LPDDR5X；macOS 可用约 15.1 GiB，可配置压缩内存上限 |
| GPU | ✅ 可用 | Adreno 740（`NativeMetal`），DCVS、LLCC、GPU 供电与 IFPC 控制 |
| 内屏显示 | ✅ 可用 | 双 OLED：内屏 2160×1916（DSI0）+ 外屏 1080×2520（DSI1），DPU 9.0 零拷贝直扫，原生 60/120 Hz 切换，合盖切屏，DSI 5-lane ULPS，背光与面板上下电时序 |
| 外接显示 | ✅ 可用 | USB-C DP Alt-Mode，走 SM8550 DPU 9.0 / QMP v6 组合 PHY 路径（macOS 覆盖配置中 `dp=3`） |
| 色彩与环境光 | ✅ 可用 | DPU 9.0 DSPP PCC 色彩处理 + 65 点 Gamma-2.2 OLED 补偿；ADSP 光谱传感器喂给 `CoreBrightness`，支持原彩显示 / 夜览 |
| 视频 | ✅ 可用 | `QcomIris` 硬件解码（H.264 / HEVC / VP9 / AV1）与编码（AVC / HEVC），接入 VideoToolbox |
| 存储 | ✅ 可用 | 512 GB UFS 4.0（`ShengUfs`，Gear 5 2-lane，HS-G4/G3 fail-safe），RMTFS 只读 EFS，APFS Data 与 HyperOS 双分区 |
| 触控与输入 | ✅ 可用 | 内屏 ST FingerTip FST2（`0x3652`）+ 外屏 FTS5（`0x3640`），四指触控/触控板切换，ADSP 霍尔/旋转，`NativeHidInput` HID 上报 |
| 键盘与保护套 | ✅ 可用 | 触控板、背光、霍尔盖、键盘套 MiAuth（24A446 上 `keyboard=1`） |
| USB-C 与 OTG | ✅ 可用 | DWC3 Device + xHCI Host/OTG（`usb=1`），PM8550B eUSB2 Repeater，`ArmDTPlatform` 电源树，OTG sysctl / 控制中心开关 |
| Wi-Fi 与网络 | ✅ 可用 | WCN7850 Wi-Fi 7（2.4/5 GHz），`awdl0` AirDrop / Handoff，USB 有线网卡 |
| AirDrop | ✅ 可用 | 原生 AWDL（`awdl0`），控制中心开关 |
| 蓝牙 | ✅ 可用 | WCN7850 HCI，BlueTool + 原生守护进程，支持音频与 HID；`bluetooth=1` |
| 音频与麦克风 | ✅ 可用 | 双 `CS35L41` 外放 + `WCD938x` SoundWire，底部主麦配合 CoreAudio（`ShengAudio.driver`）48 kHz Xiph RNNoise 实时降噪 |
| 电池与充电 | ✅ 可用 | 双电芯电量计（设计 4700 mAh），小米 67 W Mi-PPS 认证，80 % 旁路与高温保护，`kern.unixnu_charger_diag` 诊断 |
| 休眠与唤醒 | ✅ 可用 | 息屏待机、合盖电池深睡与电源键唤醒外屏、PSCI idle |
| 环境光与传感器 | ✅ 可用 | ADSP SSC 传感器、铰链角度、霍尔、自动旋转、ALS 色温与原彩显示 |
| 触控 ID / 解锁 | ✅ 可用 | 侧边 `fpc1020` + QSEE TA 路径，`BabylonTouchControl` / `BabylonUnlock` 锁屏集成 |
| 按键与指示灯 | ✅ 可用 | 电源/音量键，状态 LED |
| 相机 | ✅ 可用 | 四摄探测、4-Slice 并行 ISP、纯内核 Virtual UVC 1.1（`stage=11`），在 Apple `UVCAssistant` 中暴露后置主摄 `IMX800`、后置超广角 `OV13B10` 与随折叠切换的前置 `OV20B` |
| 蜂窝（SDX70 / Mav25） | 🧪 已合并，未验证 | 移植自 UniXNU-fuxi：`drivers/QcomSdx70Baseband`、`package/ModemProbe.cpp`、`babylon-cellular` 运行时守护进程、Mav25 bbfw 预启动暂存、`/baseband` ADT、`modem=1`、vmm-hide 补丁。尚未在 babylon 上构建或开机；见[蜂窝栈](#蜂窝栈) |
| Apple 服务 | ✅ 可用 | Apple ID / iCloud、Mac App Store、AirPlay、Apple Music（可选提取原生 FairPlay），AppleAuthStore 兼容层 |
| 双系统 | ✅ 可用 | `userdata` 中保留原厂 HyperOS；`fastboot boot` 纯内存测试；Apple Startup Manager 与 HyperOS 启动项切换；备份原厂 `boot_a` 可完整回退 |

## 本仓库新增内容

本仓库以社区版 [J3n5en/UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon) 为底座，在其上合并了来自 [UniXNU/UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi) 的 SDX70/Mav25 蜂窝栈。

- **底座（J3n5en/UniXNU-babylon）：** iPadOS 27.0.1（24A446）配置与 macOS 27.3（26C5035r）覆盖配置、全部 babylon 硬件移植、ABI 夹具、用户态套件、驱动与原始 babylon 文档。
- **蜂窝（UniXNU/UniXNU-fuxi）：** `QcomSdx70Baseband` 子模块、`package/ModemProbe.cpp` 板级适配、`scripts/build-babylon-runtime.py` 中 `QcomCellularAgent` 构建与 launchd 集成、ADT 基带属性，以及 `patches/xnu-12377/babylon-vmm-present-proc-filter.patch`。
- **子模块修复：** `drivers/ShengUfs` 从已不可达的 `0f59d3b8` 改到 fuxi 的 `d9cdb02c`，该版本导出 ModemProbe 使用的 `native_ufs_part_find/read`，并仍可干净应用 `scripts/apply-shengufs-root-base.py`。
- **启动策略：** `package/BootWatchdogPolicy.c` 在 `lite=1` 下保留 `com.apple.CommCenter`、`com.apple.locationd` 和 `com.apple.identityservicesd`。
- **历史合并：** 将 `NougatNeo/UniXNU-sheng` 在 2026-11-07 至 2026-12-14 的 babylon 开发分支（`main`、`boot-progress-alloc-guard`、`touch-fts-clean`）合并进本仓库历史；工作树仍保持较新的 J3n5en 底座加 fuxi 蜂窝栈，避免旧 sheng 文件覆盖新的 babylon 工作。

### 蜂窝栈

蜂窝调试路径对设备基带分区完全只读：

- 当启动参数包含 `modem=1` 时，`package/ModemProbe.cpp` 在 `native_legacy_display_late_probe()` 中紧跟 `sheng_audio_probe()` 运行（仅 iPadOS；macOS 构建不编译基带对象）。
- UFS GPT 中的 `modemst1`、`modemst2`、`fsc`、`fsg` 只读预加载到 `0x9c900000` 处的 RMTFS 窗口（2.5 MiB）；`modem_a`/`modem_b` FAT 卷由有界 RAM TFTP 覆盖层提供，整个过程不向闪存写入任何数据。
- ADT 节点：`/chosen/coachz-baseband=1`、`/chosen/xigua-uim-reprovision=1`、`/product/baseband-chipset=mav25`，以及 `/baseband`（`compatible=baseband,n41`、`model=mav25`、`chip-id=0x001F30E1`、`num-sim-slots=2`、`transport=pcie`）。
- `scripts/build-babylon-runtime.py` 将 `drivers/QcomSdx70Baseband/userspace/QcomCellularAgent.mm` 编译进 addon（`bin/babylon-cellular` → `/usr/libexec/babylon-cellular`，标签 `org.unixnu.babylon.cellular`），把其 LaunchDaemon 合并进 launchd 缓存，并用未签名 IM4M 兜底暂存 `bbfw/apticket.der`。启动时 `babylon-cellular` 从挂载的 OS 镜像提取 `/usr/standalone/update/Mav25.Release.bbfw` 到 `/private/var/ngpu/preboot`，必要时重启 `CommCenter` / `abm-helper`，并发布 `pdp_ip0` 的 SCDynamicStore 会话键。
- `patches/xnu-12377/babylon-vmm-present-proc-filter.patch` 让 `CommCenter`、`abm-helper`、`cellularcertd`、`WirelessRadioManagerd` 等相关进程把 `kern.hv_vmm_present` 读为 0，同时 AMFI 仍看到 `/defaults/vmm-present`。

**当前限制：** 蜂窝栈尚未在 babylon 上构建或开机验证；iPadOS 27.0.1（iPad17,3）系统镜像中是否存在 `/usr/standalone/update/Mav25.Release.bbfw` 仍未确认；语音通话暂时没有音频路由（`fuxi_audio_voice_callbacks` 目前解析为返回 `nullptr` 的弱默认实现，尚待适配 `QcomCs35l41Audio` 的 VCPM 语音回调）。EFS 写入在重启前仅保存在内存中。

## 硬件与前置条件

| 项目 | 要求 | 说明 |
| --- | --- | --- |
| 设备 | 小米 MIX Fold 3（`babylon`） | 严禁刷入为其他机型构建的镜像；内存 16 GB、存储 512 GB |
| Bootloader | 已解锁 | 需要 Fastboot；务必备份原厂 `boot_a` |
| 本机构建环境 | Apple Silicon 或 Intel Mac，Xcode 26.x、Homebrew LLVM/lld、`dtc`、`mtools`、`ipsw`、`zstd`、Python 3 | CI 使用 `macos-26`；打包入口为 `scripts/package.sh` |
| 原厂固件 | HyperOS `OS3.0.304.0.WMVCNXM`（Android 16）归档 | URL、SHA-256 与 MD5 固定在 [board.toml](board.toml)；`scripts/extract-files.py` 按 `proprietary-files.txt` 提取专有输入 |
| Apple 系统输入 | 默认配置：iPadOS 27.0.1 `24A446`（iPad17,3）恢复镜像；macOS 覆盖：macOS 27.3 `26C5035r` 恢复镜像 | 链接固定在对应的 `UniXNU` OS profile 中；IPSW 不入库 |

### 分区规划（512 GB `userdata`）

`userdata` 范围为 4 KiB LBA `3094592..124322810`（462.45 GiB）。[board.toml](board.toml) 中配置了两套布局：

- **iPadOS 27 默认配置：** `native-ufs-root-base=92224000`，96 GiB Data 种子（`payload.runtime.data_gib=96`），为原厂 HyperOS 保留较大空间。
- **macOS 27.3 覆盖配置：** `native-ufs-root-base=36665600`，315 GiB Data 种子，将 HyperOS 收缩到 128 GiB，尾部 334.39 GiB 划分为 16.4 GiB macOS root + 315 GiB Data + 1 GiB 日志。

请选定一套布局，先备份全部个人数据和原厂 `boot_a`；双系统设备上**绝不**直接 `fastboot flash userdata`。根镜像按配置的 `root_lba` 字节偏移写入，详见 [PORTING_NOTES.md](PORTING_NOTES.md) 与[双系统分区指南](https://unixnu.com/porting/dual-system-partition)。

## 构建、CI 与刷入教程

### 1. Fork 并选择工作流

Fork 本仓库并从 `main`（或你创建的 Release 标签）运行 CI。配套仓库版本固定在 [configs/companion-pins.toml](configs/companion-pins.toml)（`UniXNU`、`NativeMetal`、`uefi-sheng`），除非有意测试其他版本，否则 `unixnu_ref` 和 `nativemetal_ref` 留空即可。

### 2. 账号、Seed 与 Data 大小

- **用户名 / 密码：** 默认管理员 `unixnu`（自动登录、跳过设置向导）。在仓库 Secret 设置 `UNIXNU_LAB_PASSWORD`（未设置时回退为 `password`），首次登录后请修改。本地种子可用 `make-macos-data-seed.py --user NAME:PASSWORD`。
- **平台 Seed（可选）：** 工作流输入 `unique_chip_id` 或 Secret `UNIXNU_UNIQUE_CHIP_ID`（8 位十六进制，默认 `00000001`）。首次初始化 Data（`aks-data-identity=2`）生成每机独立的 AKS 身份；日常启动/升级使用 `aks-data-identity=1` 以保留钥匙串与 Apple ID 登录。自定义 Seed 还会派生独立的 Wi-Fi/蓝牙 MAC。
- **Data 大小：** 平板默认 96 GiB，macOS 覆盖默认 315 GiB。需要调整分区时用输入 `data_size_gib` 覆盖（仅在 `init_data=true` 时生效）。CI 会把生成的 `runtime/data.dbr` 作为 `installation-seed-*` 工件缓存/上传；如需跨重建保留同一套安装，请备份该工件。

### 3. 可选专有文件

- **厂商固件：** `scripts/package.sh` 会从 [board.toml](board.toml) 固定的 HyperOS 归档（或 `--vendor-source PATH`）中提取 [proprietary-files.txt](proprietary-files.txt) 列出的文件。仅在无固件的干净 OSS 构建中才使用 `--skip-extract` / `UNIXNU_ALLOW_MISSING_FIRMWARE=1`。
- **Apple Music FairPlay（可选）：** 默认通过 `MusicBridge` 即可播放。如需原生 FairPlay，从 `arm64-v8a` Android 版 Apple Music APK 提取 `libCoreFP.so`、`libFPDIFor3P.so`、`libCoreADI.so`、`libCoreLSKD.so`、`libstoreapi.so` 到平板 `/private/var/db/unixnu-corefp/lib/`，再重载 `org.unixnu.corefp-helper`。

### 4. Apple IPSW 与根镜像（仅首次安装）

1. 下载 Apple 的 iPadOS 27.0.1 `24A446`（`iPad17,3`）恢复镜像（链接见 `UniXNU` 的 `ipados-27.0.1-24A446` profile），或 macOS 覆盖配置所用的 macOS 27.3 `26C5035r` 恢复镜像。
2. 按上面的分区规划准备好双系统布局，保留 HyperOS 区域。
3. 将 `UniXNU` 检出到 `configs/companion-pins.toml` 固定的提交，然后构建根磁盘镜像：

```sh
# 默认 iPadOS 27.0.1（24A446）配置
./unixnu build userdata -D ../UniXNU-babylon --os 27 \
  --ipsw /path/to/iPad17,1,iPad17,2,iPad17,3,iPad17,4_27.0.1_24A446_Restore.ipsw --dry-run
./unixnu build userdata -D ../UniXNU-babylon --os 27 \
  --ipsw /path/to/iPad17,1,iPad17,2,iPad17,3,iPad17,4_27.0.1_24A446_Restore.ipsw

# macOS 27.3 覆盖配置（仅使用 macOS 布局时需要）
./unixnu build userdata -D ../UniXNU-babylon --os macos-27 \
  --ipsw /path/to/UniversalMac_27.3_26C5035r_Restore.ipsw --dry-run
./unixnu build userdata -D ../UniXNU-babylon --os macos-27 \
  --ipsw /path/to/UniversalMac_27.3_26C5035r_Restore.ipsw
```

按 [PORTING_NOTES.md](PORTING_NOTES.md) / UniXNU 双系统指南将根镜像写入 `userdata` 配置的 `root_lba`。升级已有安装时跳过此步，以保留现有 APFS Data 与 HyperOS。

### 5. 运行 CI

在你的 Fork 中进入 **Actions → `package` → Run workflow**：

| 输入 | 取值 |
| --- | --- |
| `os` | 默认 iPadOS 27.0.1（`24A446`）选 `27`；macOS 27.3（`26C5035r`）选 `macos`；旧版 iPadOS 配置选 `26` / `17` |
| `page_size` | `16k`（16 KiB CPU + 4 KiB GPU 混合页；27/macOS 唯一支持的选项） |
| `ram` | babylon 16 GB 机型选 `16gb`；选 `all` 会同时构建 `boot-8gb.img`、`boot-12gb.img`、`boot-16gb.img` |
| `init_data` | 首次安装种子选 `true`；复用已缓存/上传的 `data.dbr` 选 `false` |
| `data_size_gib` | 留空使用板级默认；或填写 Data 卷 GiB 大小 |
| `unixnu_ref`、`nativemetal_ref` | 留空（由 `configs/companion-pins.toml` 自动固定） |

等价命令行触发：

```sh
gh workflow run package.yml -f os=27 -f page_size=16k -f ram=16gb -f init_data=true
```

下载 `images-<os>-16k-*` 工件（包含 `boot-16gb.img`、`payload.img`、`kernel.macho`、`package.manifest.json`），并按需保存 `installation-seed-*`。

### 6. 启动与刷入

```sh
# 先做纯内存测试：不向设备写入任何内容
fastboot boot boot-16gb.img

# 纯内存启动全部通过后，再考虑刷入当前槽位
fastboot flash boot_a boot-16gb.img
fastboot reboot
```

- 工作流默认 `os` 是 `macos`；要构建默认的 iPadOS 27.0.1 配置及蜂窝栈，请明确选择 `os=27`。
- 务必备份原厂 `boot_a`：`fastboot flash boot_a stock-boot_a-hyperos.img` 可随时恢复原厂 HyperOS 启动链路。
- 双系统设备**不要**执行 `fastboot flash userdata`；CI 只分发 Data 种子（`data.dbr`），不包含完整根镜像。
- 本地构建可用 `scripts/package.sh --os 27 --page-size 16k --ram 16gb --gpu-backend native --unixnu ../UniXNU --uefi ../uefi-sheng`；构建完成后可运行 `scripts/preflight_audit.py --no-cache` 执行 Gate A/C/D 检查。
- `scripts/check-*-host.py` 主机自检需要 macOS、Xcode 与 Homebrew LLVM；主机检查不能替代真机验证。

## 仓库结构

| 路径 | 内容 |
| --- | --- |
| [board.toml](board.toml) | 板级配置：SM8550 SoC、默认 iPadOS 27.0.1 profile、macOS 27.3 覆盖、ADT、启动参数、分区几何与运行时工具 |
| [porting.toml](porting.toml) | 结构化移植记录；每个子系统包含输入、发现、完成条件、限制与证据 |
| [PORTING_NOTES.md](PORTING_NOTES.md) | 中文移植日志、硬件寄存器契约与现场排查笔记 |
| [configs/](configs/) | 内核 defconfig（`sheng_ipados27_defconfig`、`sheng_macos_defconfig` 与 4K 版本）及 `companion-pins.toml` |
| [dts/babylon.dts](dts/babylon.dts) | 板级设备树：内存布局、保留内存方案、触控/显示/电源节点 |
| [patches/](patches/) | `xnu-12377` 补丁序列（`patches/xnu-12377/series`），含 babylon vmm-hide 补丁 |
| [package/](package/) | 板级内核代码：probe、DPU 9.0 后端、相机/ISP、Virtual UVC、传感器、`ModemProbe.cpp`、watchdog 策略 |
| [drivers/](drivers/) | 子模块：`ShengUfs`、`ShengHidInput`、`NativeTouchID`、`QcomSdx70Baseband`、`QcomDwc3`、`QcomIris`、`QcomCamera`、`QcaBluetooth`、`Ath12kWifi`、`ShengNovatekTouch`、`ShengPreflight` |
| [hal/](hal/) | CoreAudio `ShengAudio.driver` 插件与内置 Xiph RNNoise 数据 |
| [tools/](tools/) | `BabylonTouchControl`、`BabylonUnlock`、相机与双系统工具 |
| [tests/](tests/) | 主机 ASan+UBSan 回归测试（Gate C） |
| [scripts/](scripts/) | 打包（`package.sh`）、运行时（`build-babylon-runtime.py`）、内核归档（`build-gop-legacy-display-27.py`）、刷机/双系统辅助脚本与主机检查 |
| [firmware/](firmware/) | `proprietary-files.txt` 引用的固件元数据/输入；厂商二进制不入库或在本地提取 |

## 致谢与署名

本项目能存在，是因为许多人以开源方式分享了工作。感谢以下所有项目与贡献者；如有遗漏或署名不当，请开 issue 指出，我们会尽快更正。

### UniXNU 上游与原作者

- **[UniXNU/UniXNU](https://github.com/UniXNU/UniXNU)** — UniXNU 框架、组件目录、OS profile、XNU 预链接工具链、构建系统与公共脚本。本仓库 README 的组织结构遵循 UniXNU 作者制定的设备仓库风格。
- **[UniXNU/UniXNU-sheng](https://github.com/UniXNU/UniXNU-sheng)** — 原作者维护的 UniXNU-sheng 设备仓库：板级基线、README 规范、启动/watchdog 策略、电源处理与 SM8550 平台调试模式。没有它就没有本项目。
- **[UniXNU/UniXNU-sm8550-common](https://github.com/UniXNU/UniXNU-sm8550-common)** — 共享 SM8550 平台支持：`Sm8550Platform` kits、DPU 9.0、I2C/SPMI/GENI、SMMU、QRTR、TFTP、monaco/内存原语与补丁。
- **[UniXNU/uefi-sheng](https://github.com/UniXNU/uefi-sheng)**（及其 Mu-Silicium / Project SILICIUM 血统）— SM8550 UEFI 固件与动态内存映射支持。
- **[UniXNU/NativeMetal](https://github.com/UniXNU/NativeMetal)** — 原生 Adreno 740 Metal 后端。

### babylon 底座与移植

- **[J3n5en/UniXNU-babylon](https://github.com/J3n5en/UniXNU-babylon)** — 本仓库所基于的完整社区版 babylon 底座，保留了它的全部提交历史；它提供了 iPadOS 27.0.1 与 macOS 27.3 配置、显示/触控/GPU/音频/相机/电源驱动、ABI 夹具、工具、测试与文档。本仓库所有非蜂窝部分的工作均源自于此。
- **[NougatNeo/UniXNU-sheng](https://github.com/NougatNeo/UniXNU-sheng)**（原 `niuzicheng666-source/UniXNU-sheng`，我们早期的 babylon fork）— babylon 初期移植与 Wi-Fi 扫描修复（`touch-fts-clean` 分支），以及被 J3n5en 底座沿用的文件：`dts/babylon.dts`、`scripts/fetch-babylon-abldtb.py` 与 `scripts/apply-shengufs-root-base.py`。它的 babylon 分支与 296 次 Actions 运行历史保存在本仓库的合并历史中。
- **[UniXNU/UniXNU-fuxi](https://github.com/UniXNU/UniXNU-fuxi)** — UniXNU 社区的小米 13（`fuxi`）移植，本仓库移植的全部 SDX70/Mav25 蜂窝栈来源：`QcomSdx70Baseband` 集成、`package/ModemProbe.cpp`、`QcomCellularAgent` 用户态守护进程与 launchd 集成、Mav25 bbfw 预启动暂存、`/baseband` ADT 身份、`modem=1`、vmm-hide 进程过滤补丁，以及可用的 `ShengUfs` pin `d9cdb02c`。
- **[UniXNU/QcomSdx70Baseband](https://github.com/UniXNU/QcomSdx70Baseband)** — 自包含的 SDX70 MPSS / IPA v5.5 / IMS / CommCenter 桥接与 `QcomCellularAgent`；它进一步致谢了 `ljhhkx529/QcomBaseband` 的前期 QRTR/GLINK 工作。

### 触控与折叠屏参考

- **[qiumochen/UniXNU-zizhan](https://github.com/qiumochen/UniXNU-zizhan)** — 小米 MIX Fold 2（`zizhan`，SM8475）的 UniXNU 移植，是本项目折叠屏 ST FingerTip 触控处理、保留内存/DTS 生成思路与 `pong_fts` 输入栈行为的重要参考；其 README/第三方声明格式也启发了本文档。
- **[Chengdong-Yu/UniXNU-pong](https://github.com/Chengdong-Yu/UniXNU-pong)** — zizhan 派生的上游折叠屏基线，Pong 输入/FTS 栈血统的参考。

### 其他项目与参考

- **[GuangYiDing/OPPO-Pad-Mini-macOS-Release](https://github.com/GuangYiDing/OPPO-Pad-Mini-macOS-Release)** — 系统工程与交互设计参考：触控控制中心 / Liquid Glass 虚拟键盘 / 自定义锁屏、原生多档 `TimingElements`、4-Slice 并行 ISP、OLED DSI ULPS、USB-C OTG 安全策略、`DarwinBoot` 每机身份、PMIC SDAM boot guard、双系统布局与文档结构。
- **[lenzhang/UniXNU-xiaomipad8pro](https://github.com/lenzhang/UniXNU-xiaomipad8pro)** 与 **[mccding/Snapdragon8Elite-Hackintosh](https://github.com/mccding/Snapdragon8Elite-Hackintosh)** — 骁龙平台 macOS 移植、沙盒兼容与外设调试参考。
- **[ianchb/xiaomi-mipps-auth](https://github.com/ianchb/xiaomi-mipps-auth)** — 小米 Mi-PPS 67 W 充电认证协议参考。
- **[ianchb/sm8550-mainline](https://github.com/ianchb/sm8550-mainline)** — 被 SoC kit 与板级 DTS 使用的 SM8550 mainline DTS 事实来源。
- **Qualcomm / Linux 内核 / Mesa Turnip / Apple 开源发布** — 基带、IPA、WCN7850、Adreno 与 XNU/IOKit 参考头文件与驱动；[unixnu.lock](unixnu.lock) 中固定的 `IOHIDFamily`、`IOStorageFamily`、`AvailabilityVersions`、`libplatform`、`libdispatch` 与 `libpthread` 源码。
- **Xiph.Org RNNoise** 与 **Mbed TLS** — `hal/rnnoise` 中的语音降噪数据与 AppleAuthStore/Anisette 兼容构建输入。
- **[UniXNU/Ath12kWifi](https://github.com/UniXNU/Ath12kWifi)**、**[UniXNU/QcaBluetooth](https://github.com/UniXNU/QcaBluetooth)**、**[UniXNU/QcomDwc3](https://github.com/UniXNU/QcomDwc3)**、**[UniXNU/QcomIris](https://github.com/UniXNU/QcomIris)**、**[UniXNU/QcomCamera](https://github.com/UniXNU/QcomCamera)**、**[UniXNU/ShengUfs](https://github.com/UniXNU/ShengUfs)**、**[UniXNU/ShengHidInput](https://github.com/UniXNU/ShengHidInput)**、**[UniXNU/NativeTouchID](https://github.com/UniXNU/NativeTouchID)**、**[UniXNU/ShengNovatekTouch](https://github.com/UniXNU/ShengNovatekTouch)** 与 **[UniXNU/ShengPreflight](https://github.com/UniXNU/ShengPreflight)** — 本仓库固定的驱动与预检子模块。

## 记录与许可证

- 移植记录：[porting.toml](porting.toml)（子系统状态、限制、证据与下一步，由 UniXNU 文档站渲染）。
- 许可证：本设备仓库采用 [BSD-2-Clause-Patent](LICENSE)；导入的组件与子模块保留各自的文件级 SPDX 标识与许可证，见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

本项目与 Apple、高通、小米均无关联。使用风险自负；请保留备份，并优先使用纯内存 `fastboot boot` 验证。
