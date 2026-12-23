# DualSense 接入 Switch 2 · BL616 接收器

> **当前源码为 A2-HS-R5 唤醒测试版**，基于 [R4 实测提交](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/77815df)。固件编译与软件回归已通过，主机唤醒仍待实测。升级后先在模式 6 开启「高级设置 → 唤醒」并保存，再连接已开机的底座重新注册。见 [Windows 测试、诊断和回退](docs/R5_WAKE_CN.md)。

**A2-HS-R4 已在 Switch 2 底座实测通过主机识别、按键、双摇杆方向和游戏 HD 震动 2。** 使用 DualSense 通过蓝牙连接 BL616，接收器通过 USB 接入底座。实测组合为 LCTech BL616 兼容接收器、USB High-Speed、模式 6。其他板型与 DualSense Edge 需要单独验证。

这次适配基于 [infinitytom 的 r18](https://github.com/infinitytom/ds5dongle-switch-pro/tree/476da5e)，重点是 Switch 2 的输入和震动。**模式 6 暂不提供麦克风、游戏声音或耳机输出。** 使用时请从主机或电视收听游戏声音。

## 功能与实测范围

| 功能 | A2-HS-R4 的状态 |
|---|---|
| 主机识别和操作 | 修正 `0B/07`、`09/07` 应答。底座实测方向键、ABXY 和双摇杆可用 |
| 摇杆方向 | 根据底座握手切换双杆 Y 轴。Switch 2 和 Windows 均已实测，上下方向正常，水平轴保持原映射 |
| HD 震动 2 | 游戏可触发双侧震动。支持停止及单帧、双帧、三帧转译。不同游戏的波形还原程度可能不同 |
| 体感 | 已实现 IMU 数据转换，电脑端已观察到三轴响应。游戏内方向与精度仍需专项验证 |
| 麦克风和游戏音频 | 模式 6 未适配。模式 4 有独立 USB 耳麦实验实现，Switch 2 的音频路由仍待验证 |
| 休眠唤醒、重连、延迟 | 已实现唤醒尝试和有限回连。实机成功率、端到端延迟与长时间稳定性仍待测量 |

## 快速开始

1. **确认版本。** 使用本仓库的 [High-Speed 构建](#构建和测试)，或确认接收器已运行 `NS2HD-A2-HS-R5`。上游在线更新源不提供本次适配。刷写前请确认板型、引脚、闪存布局、完整备份和恢复方式。仓库不含原厂镜像或私人配对数据。
2. **配对。** 将接收器插到电脑，手柄关机后同时按住 **Create + PS**，直到蓝灯快速闪烁。首次配对完成后，按 PS 即可回连。若 PS 会启动原主机，先用组合键进入配对状态。
3. **进入模式 6。** 手柄连上后，同时按住 **PS + Options + ↓** 约 2 秒。也可以在本地配置页选择 Switch 2 Pro 并保存。切换成功后接收器会重启，电脑上显示为 `057E:2069`。
4. **连接底座。** 在 Switch 2 上开启「Pro 手柄的有线通信」，将接收器直接插到底座，按 PS 回连。需要注册时，在手柄界面按 L1 + R1。进入支持震动的游戏，分别检查两根摇杆和震动。
5. **调节震动。** 插回电脑，使用 Python 3 和桌面 Chrome / Edge。Windows 双击 `start-config.cmd`，macOS / Linux 运行 `python3 web/serve.py`。点击「连接接收器」并授权，在「触觉强度」中选择 **1.00–2.00 倍**，保存并应用。实测使用 2.00 倍，升级会沿用已有配置。改变增益不会改变游戏发出的震动指令。

按实体位置映射为 **○ → A、× → B、△ → X、□ → Y**。Create 对应 −，Options 对应 +，PS 对应 HOME，按下触摸板对应 Capture，静音键对应 C。L2/R2 作为数字 ZL/ZR 使用。

## 常见问题

- **电脑试振正常，游戏没有震动。** 先检查模式 6、主机和游戏里的震动设置。本地试振只验证接收器到手柄的输出。游戏发包和实际合成增益可通过底座诊断区分。
- **主机识别但无输入，或方向异常。** 请在插入底座的前 30 秒内复现，满 35 秒后正常插回电脑，在「连接诊断」中导出数据。查看 [R4 诊断说明](docs/NS2HD_CN.md)。
- **想用手柄插孔听游戏或语音。** 模式 6 没有 USB 音频端点。模式 4 可单独测试 USB 耳机播放和麦克风，切换后会离开 Pro 2 模式，不能同时使用 HD 震动 2。
- **按 PS 没有唤醒主机。** 在高级设置打开唤醒并保存，先接已开机的主机完成注册。休眠期间底座需要持续供电。唤醒与手柄回连请分别记录。
- 目前未验证主机的手柄固件更新流程。请勿将系统更新提示作为输入或震动是否正常的判据。

## 组合键切换与自动连接

同时长按 **PS + Options + 下表按键 2 秒** 即可切换模式。

| 按键 | 目标模式 |
|---|---|
| × | DS5 |
| ○ | DualSense Edge |
| □ | Auto |
| △ | Switch Pro |
| 方向键 ↑ | Pro + USB 耳麦（模式 4） |
| 方向键 → | Xbox + 音频 |
| 方向键 ↓ | Switch 2 Pro（模式 6） |

仅按 PS + Options 不切换。一次只选一个目标；改变目标按键会重新计时。保存成功后自动重启，失败则保持原模式；选择当前模式不保存、不重启。再次触发前需松开 PS 和 Options；上电或输入中断后也需先松手。网页连接后可查看实际模式。

网页打开、接收器重新插入或组合键切换后，自动连接已授权的配置接口。首次连接以及新的 USB 模式身份仍需点击连接按钮授权。多接收器时自动连接第一个可用接口，也可点击连接按钮手动选择。

## 版本与开发

| 版本 | 用途 |
|---|---|
| **A2-HS-R4** | 当前实测版本。基于 A2 的 64 对采样输出，增加底座握手修复、双杆方向切换、多帧震动和诊断 |
| [A3 历史源码](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/445505b105b50fab637c4a822fc8345e8bea6454) | 实验性 `0x32` 短包，每包 32 对采样，约 10.67 ms。仍保留独立短包测试，当前 R4 不使用这条发送路径 |
| [A2](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/340da75) | 按 USB 时间戳分段合成震动，加入有限回连 |
| [A1](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/626abec) | 双频震动、唤醒实验及模式 4 耳机输出 |

当前发送周期约 21.33 ms，仅表示蓝牙触觉包的调度间隔。延迟测量还要考虑无线传输、手柄缓冲及马达响应。对比 A3 时可在独立目录检出历史版本，避免混用 32 对和 64 对采样的实现。

## 构建和测试

使用 [专用 Bouffalo SDK](https://github.com/sqlCRT/bouffalo_sdk/tree/b3532953322194233f80436701e7fb6bb4ad8275) 和 T-Head RISC-V 工具链。先按[构建说明](docs/SWITCH_PRO_CN.md#构建)准备环境。构建脚本默认使用 Full-Speed，复现实测请显式指定 `hs`。以下命令只编译。

**Windows · cmd**

```bat
set BOARD_TYPE=lctech616
set USB_SPEED=hs
call build_windows.bat build
```

**macOS**（同级目录放置 `bouffalo_sdk`，安装 CMake 和 GNU Make 4）

```sh
CMAKE_POLICY_VERSION_MINIMUM=3.5 BOARD_TYPE=lctech616 USB_SPEED=hs bash build_macos.sh build
```

主固件生成在 `firmware/lctech616/ds5dongle-lctech616-hs.bin`。历史 [HS 构建记录](HS-release/README.md) 中的 A2/A3 校验值和刷写白名单仅适用于当时的版本。请勿使用旧版白名单刷入 R4 或 R5。

**离线回归**（Node.js、Python 3、C 编译器）

```sh
npm ci
npm test
sh tests/ns2-test.sh
```

[固件诊断与实机记录](docs/NS2HD_CN.md) · [Windows 硬件测试](hil/README.md) · [板型核对](hil/compatibility.md) · [上游文档](README_UPSTREAM.md)

## 上游版本记录

<details>
<summary>展开 infinitytom 的 r18 及更早版本说明（不含 NS2HD 定制功能）</summary>

**alpha.18 / r18（主机协议修正与断电诊断）**。按成功连接主机的 GP2040-CE / PicoSwitch2 对照，修正 Pro2 USB 功能回复状态字、初始化请求、查询回复，以及 Pro SPI 读取和配对 ACK。需要更新固件与配置工具；主机兼容仍待实测。详见 [r18 测试说明](docs/CONSOLE_R18_CN.md)。

**alpha.17 / r17（版本选择与历史升级回补）**。在「软件更新」中选择已发布版本，可重刷当前固件或确认后回退；配置工具独立保持新版。12 个历史 Release 已更新配置工具，其中 r16 之前的固件增加 `u1` USB 升级回补，保留各自原有功能与原始附件备份。原始旧固件首次仍需手动刷入支持升级的版本；软件验证通过，真实刷写、启动切换和断电恢复仍待实机验收。参见 [更新说明](docs/UPDATES_CN.md)。

- `ds5dongle-switch-pro-lctech616-fs-*.zip`：LCTech BL616 Full-Speed 实验固件、boot2、分区文件、刷机说明与校验值。
- `ds5dongle-local-config-*.zip`：电脑离线配置工具，包含赞赏码，不依赖在线配置网站。
- 发布页的 Source code：与该版本对应的完整项目源码。

上游本地配置需要 **Python 3 + 桌面 Chrome / Edge**。解压配置工具后双击 `start-config.cmd`，点击「连接接收器」，选择 USB 接收器。Linux/macOS 可执行 `python3 web/serve.py`。

启用 Switch Pro 需刷入 **alpha.3 或更新固件**，再在配置页选择 **Switch Pro → 保存并应用**。页面等待闪存确认后会自动重启接收器、尝试重新连接；浏览器首次见到新 USB 身份时，按提示授权。主机端需开启「Pro 手柄的有线通信」，通过底座 USB 接入。Pro 模式保留本地配置接口，可以切回 DualSense 模式。

兼容进度：[平台兼容表](docs/COMPATIBILITY_CN.md)；详细步骤：[中文使用说明](docs/SWITCH_PRO_CN.md) · [验证记录](docs/VALIDATION.md) · [上游说明](README_UPSTREAM.md)

`v0.1.0-alpha.2` 是启动器编码补丁；`alpha.3` 包含 USB 固件修复，需更新配置包并刷入新固件。

**alpha.3 需要更新固件**：已在旧固件上复现 SDL 打开时报 `Couldn't setup USB mode`，定位到 BL616 SDK 对同编号 IN/OUT 端点使用同一 FIFO。新版使用 **IN 0x84 / OUT 0x01**，并增加标准 0x3F 输入报告、可选 USB 麦克风、实时诊断和重新设计的控制台。2026-11-06 已在新固件上通过 Windows USB 握手、SDL3 打开及麦克风真实采集，详见验证记录。

**alpha.4** 进一步将 Pro 模式的网页设备选择限定到厂商配置接口（Usage Page `0xFF00`），避免误选到不能读配置的游戏手柄接口。其固件与 alpha.3 相同，版本标记仍为 `Pro-dev1 r3`。

**alpha.5 / r4 本地测试版**：恢复 Xbox 360 / XInput 输出（模式 5），保留旧模式编号和配置布局。提供模拟扳机、双摇杆、A/B/X/Y、Guide 与双马达震动；独立厂商 HID 接口用于网页配置及切回其他模式。Xbox 模式不提供音频、体感、自适应扳机或 Xbox 主机认证。需要刷入 r4 固件并使用同版配置页；r3 固件会被页面阻止写入模式 5。本轮完成软件验证，尚未刷写和验证 Xbox 实机效果。

**alpha.6 / r5 本地测试版**：模式 5 补上 XInput 与四通道 USB 音频/触觉并存，使用复合设备测试身份 `1209:DB05`；保留 r4 身份的网页连接兼容。新增独立的 **Switch 2 Pro 实验模式 6**，包含 SDL 风格初始化、输入、体感与单帧基础震动转换，未提供耳麦音频或完整 HD Rumble 2。现有 Pro+麦克风保持模式 4。模式与主机兼容不是一回事，详见[平台兼容表](docs/COMPATIBILITY_CN.md)。本轮不承诺 PS / Xbox 主机认证或 Switch 2 主机原生支持。

**alpha.7 / r6**：本地控制台文字、按钮和状态数字加大加粗；修复 Pro 2 默认 `0x09` 的逐键位序、HID 按钮索引和浏览器四轴布局，`0x05` 保留原 Nintendo 坐标约定。更新页面即可使用新界面，Pro 2 修复需要重新刷入 r6。刷后拔插接收器并刷新测试网站；本轮没有自动刷写或主机实测。

**alpha.12 / r11（电量灯与 Pro2 扩展）**：任系三种模式的默认白色配置改为灯条自动显示电量；自定义 RGB 保持固定色。页面补充低电量与等待连接的闪灯说明，修正异常电量显示。接收器红紫交替不能单凭灯色判断掉线，本次尚无故障时诊断，未宣称掉线已修复。

**alpha.11 / r10（Pro2 本地测试版）**：新增主机 `09` 原生体感、Edge 背键、玩家灯、校准分片读写与持久化路径，兼容已知格式的主机短震动包。参考有真实 NS2 体感验证的新版 PicoSwitch2；本接收器尚未实测，耳麦、完整 HD Rumble 2、NFC 和唤醒仍未完成。见 [Pro2 功能清单](docs/PRO2_FEATURES_CN.md)。

**alpha.10 / r9（断线排查测试版）**：纯 Pro / Pro＋麦克风的触觉发送堵塞改为退避重试，避免仅输出失败就主动断开整个手柄。连接诊断新增最近断线原因和断线前电量（需 r9，历史仅在 RAM）。用户本次掉线原因尚未复现，r9 未完成实机长测；详见验证记录。

**alpha.9 / r8（主机握手测试版）**：用户反馈 r7 任系模式无法在 NS2 识别。现参考有真实主机记录的 PicoSwitch2 / GP2040-CE 补充 Pro 启动通知与 Pro2 原生身份、USB 配对和初始化；目标为 NS1 纯 Pro，NS2 三种任系模式。BL616 接收器仍待主机验收；Pro2 的主机 0x09 体感与完整 HD Rumble 2 未完成。详见 [主机协议对照](docs/NS2_CONSOLE_RESEARCH_CN.md)。

**alpha.8 / r7（龙神体感修复）**：已在 r6 实机复现龙神 HD 初始化的 `80 05` 被错误解释为退出完整报告，从 `0x30` 变成不含 IMU 的 `0x3F`。r7 保留完整报告和 IMU 状态，并新增连接诊断页的实时体感与限时 HD 试振。此修复适用于纯 Pro / Pro+麦克风；Pro 2 继续为实验协议，不代表完整 HD Rumble 2。需要刷入 r7，重新在龙神选择当前 SDL 设备后进游戏验证，不能只更新网页。

</details>

## 支持上游开发

如果上游项目对你有帮助，欢迎 Star 或自愿赞赏，支持后续开发和硬件测试。赞赏不影响功能使用。

<img src="web/assets/alipay-donate.jpg" alt="支付宝赞赏码，收款名称 infinitytom(*昊)" width="240">

支付宝收款名称：**infinitytom(*昊)**。这是上游作者的赞赏码；上游项目的贡献与权利仍归各自作者。

## 致谢与许可

- [infinitytom/ds5dongle-switch-pro](https://github.com/infinitytom/ds5dongle-switch-pro) 提供 Switch Pro、Pro 2 和本地配置基础。
- [PicoSwitch2](https://github.com/notsosaelin/PicoSwitch2/tree/v1.3.0) 提供 Switch 2 握手与应答参考。
- [sqlCRT/ds5dongle-bl618-opensource](https://github.com/sqlCRT/ds5dongle-bl618-opensource)：本分支基于其蓝牙、USB、音频与触觉实现。
- [awalol/DS5Dongle](https://github.com/awalol/DS5Dongle)：上游原始移植来源。
- [Nintendo Switch Reverse Engineering](https://github.com/dekuNukem/Nintendo_Switch_Reverse_Engineering)：公开协议研究。
- [SDL](https://github.com/libsdl-org/SDL)：坐标转换与校准协议参考，未复制驱动实现。
- Bouffalo SDK、CherryUSB、Opus 及其他上游贡献者，见 [NOTICE](NOTICE)。

源代码遵循 [GPL-3.0](LICENSE)，第三方组件保留各自许可。发布修改后的产品时请同时提供对应源码。本项目与 Sony、Nintendo 无关联、未获其认可；相关名称与商标归各自权利人所有。

---

**English** — A2-HS-R4 connects a DualSense to a Switch 2 dock through a BL616 USB High-Speed receiver. Console recognition, buttons, stick directions and in-game haptics were tested on hardware. Mode 6 does not expose game audio or microphone endpoints. Mode 4 is a separate experimental USB headset mode. See the [hardware notes](docs/NS2HD_CN.md).
