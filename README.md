# DS5 Dongle · Switch Pro · NS2HD-A3

用 **LCTech BL616 接收器**把 DualSense / DualSense Edge 接到 Switch 2 底座。手柄通过蓝牙连接接收器，接收器通过 USB 连接主机。这个 Fork 基于 [infinitytom 的 r18](https://github.com/infinitytom/ds5dongle-switch-pro/tree/476da5e)，重点改进 Switch 2 震动、休眠唤醒和断线恢复。

> **A3 是实验固件。** 已完成 LCTech BL616 Full-Speed 构建、协议回放和软件测试。Switch 2 注册、实际唤醒成功率、蓝牙稳定性与手感仍待实机验证。请先核对板型、引脚和分区，备份原厂固件并确认恢复方法。

## 先选模式

| 想做什么 | 输出模式 | 手柄快捷键（同时按住 2 秒） |
|---|---|---|
| 在 Switch 2 上测试按键、体感、HD 震动 2 和 PS 键唤醒 | **6 · Pro 2**，无耳麦 | PS + Options + ↓ |
| 使用传统 Switch Pro 协议，排查手柄识别问题 | **3 · Switch Pro**，无音频 | PS + Options + △ |
| 测试耳机播放和麦克风输入 | **4 · Pro + USB 耳麦**，无 Pro 2 唤醒和 HD 震动 2 | PS + Options + ↑ |

模式 4 和 6 需要切换使用。模式 4 提供独立 USB 音频接口，Switch 2 是否同时识别手柄和耳麦仍待验证。其他模式和组合键见下文。

## 首次使用 Switch 2

1. **确认固件。** 从本仓库[构建 A3](#构建和测试)并按板型刷写。已刷入的用户可直接检查版本。上游 Releases 和配置页的在线更新源指向 infinitytom，下载上游 r18 或只更新网页都无法获得 A3。
2. **配对手柄。** 将接收器插入电脑的数据 USB 口。首次配对时，同时按住手柄的 **PS + Create** 约 3 秒，直到灯条闪烁。已配对的手柄按 PS 重连即可。
3. **打开配置页。** 安装 Python 3，使用桌面 Chrome 或 Edge。Windows 双击 `start-config.cmd`，macOS / Linux 在仓库根目录执行 `python3 web/serve.py` 并打开终端显示的本地地址。点击「连接接收器」，授权 USB 设备，确认固件标识包含 **`Pro-dev1 r18 NS2HD-A3`**。
4. **选择「Switch 2 Pro」（模式 6）。** 切换会自动保存并重启，若浏览器提示，请重新授权。需要唤醒时，在「高级设置」打开「唤醒」，点击「保存并应用」。默认关闭。
5. **先试振。** 在「体感与 HD 震动诊断」分别测试左侧、右侧和双侧，每次 600 毫秒后自动停止。这里可以检查手柄输出，游戏是否下发震动仍需单独测试。
6. **接入底座。** 打开 Switch 2，开启「Pro 手柄的有线通信」，将接收器直接插入底座。按 PS 连接手柄，在主机的手柄注册界面按 L1 + R1，再进游戏检查按键、体感和震动。
7. **测试唤醒。** 保持底座 USB 供电，让主机进入休眠，再按一次 PS。分别确认主机是否亮屏、恢复后能否操作。第一次使用或更换主机后，先在开机状态下完成注册，让接收器学习主机地址。

使用模式 4 时，将耳机插入 DualSense 的 3.5 mm 接口，在电脑的声音设置中选择接收器作为播放和录音设备，分别检查左右声道和麦克风。

## 这个 Fork 改了什么

- **[A1](https://github.com/Sijiahui/ds5dongle-switch-pro/commit/626abec) · 唤醒和双频震动。** 模式 6 从 USB 注册请求学习最近一台主机的地址，在 USB 挂起后响应 PS 键或手柄重连，发送约 3 秒的 BLE 唤醒广播。模式 4 增加耳机输出。
- **[A2](https://github.com/Sijiahui/ds5dongle-switch-pro/commit/340da75) · 短震动与重连。** 按 USB 到达时间分段合成左右两侧的高低频波形，减少短促震动被后续指令覆盖。修复连续休眠时遗漏重连请求的问题，恢复时重新提交 USB 读取。发生链路超时或符合条件的休眠断开后，分别等待 2、5、10 秒尝试回连，最多三次。
- **[A3](https://github.com/Sijiahui/ds5dongle-switch-pro/commit/accfb54) · 缩短震动发送周期。** 模式 6 改用 142 字节的 DualSense 蓝牙 `0x32` 报告，每包 32 对采样，发送周期从 21.33 ms 缩短到 **10.67 ms**。在同一段[原装手柄抓包](https://github.com/ndeadly/switch2_controller_research/tree/a3306b473acff0d6844fb1e288883a3940df0baf/captures/usb)的 1 ms 调度模拟中，两版均覆盖 1,023 条有效更新，平均发送等待加包内播放偏移从 21.34 ms 降至 10.72 ms。该值不含无线传输、手柄内部缓冲及马达响应。

## 遇到问题

- **主机识别但按键无响应**，保持连接至少 35 秒，再插回电脑，在「连接诊断」点击「导出诊断」。参见 [r18 诊断步骤](docs/CONSOLE_R18_CN.md)。
- **PS 键无法唤醒**，确认模式 6、唤醒开关、主机注册和底座持续供电。接收器断电或未收到 USB 挂起事件时，无法通过这条路径唤醒。
- **试振正常但游戏无震动**，检查游戏震动设置及主机下发格式。若 A3 试振也断续，可用 [A2 源码](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/340da75)构建对照版本。更多限制和测试步骤见 [NS2HD 指南](docs/NS2HD_CN.md)。

## 组合键切换与自动连接

同时长按 **PS + Options + 下表按键 2 秒**，直接切换到指定模式：

| 按键 | 目标模式 |
|---|---|
| × | DS5 |
| ○ | DualSense Edge |
| □ | Auto |
| △ | Switch Pro |
| 方向键 ↑ | Pro + USB 耳麦（模式 4） |
| 方向键 → | Xbox + 音频 |
| 方向键 ↓ | Pro 2（实验） |

仅按 PS + Options 不切换。一次只选一个目标；改变目标按键会重新计时。保存成功后自动重启，失败则保持原模式；选择当前模式不保存、不重启。再次触发前需松开 PS 和 Options；上电或输入中断后也需先松手。网页连接后可查看实际模式。

网页打开、接收器重新插入或组合键切换后，自动连接已授权的配置接口。首次连接以及新的 USB 模式身份仍需点击连接按钮授权。多接收器时自动连接第一个可用接口，也可点击连接按钮手动选择。

## 当前功能

| 功能 | 实现与限制 |
|---|---|
| USB 模式 | DualSense / Edge / 自动、Xbox+音频（1209:db05）、Switch Pro、Pro+耳麦（057e:2009）、Pro 2 实验（057e:2069） |
| 按键与摇杆 | Switch Pro 12 位摇杆、方向键、HOME、Capture、电量；两组按键映射 |
| 体感 | 双方 IMU 单位与坐标系转换、DualSense 工厂校准、传统 Pro 每报告重复当前样本三次，Pro 2 使用原生 0x09 体感数据块 |
| HD 震动 | 左右高低频参数解码 → 连续相位 3 kHz 波形 → 上游 DualSense 蓝牙触觉通道 |
| 本地配置 | 控制台、实时按键/摇杆、电量/信号、自动保存重连、映射、音频电平测试和诊断导出 |
| 手柄灯光 | 下方白灯数量表示电量，两侧灯条颜色表示实际 USB 模式；统一覆盖游戏颜色与玩家编号，见中文使用说明 |
| USB 耳麦 | 模式 4 支持 48 kHz、16 位立体声播放和麦克风输入。手柄检测到耳机后才转发播放音频，单声道麦克风复制为左右声道 |
| 停止处理 | 震动超时、禁用、USB 挂起/复位与手柄断线处理 |

按实体位置映射：**○→A、×→B、△→X、□→Y**；Create→−、Options→+、PS→HOME、触摸板按下→Capture。L2/R2 转为数字 ZL/ZR，不保留模拟行程。

传统 Switch Pro 使用每通道 4 字节震动编码。Pro 2 目前支持 HD 震动 2 的双频单帧和停止指令，多帧压缩格式尚未覆盖。普通强弱震动无法还原完整的频率信息，实际手感取决于手柄执行器。

模式 6 将静音键映射为 C，DualSense Edge 可使用背键。普通 DualSense 未增加触摸板 GL/GR 映射。暂不支持 NFC/amiibo、红外、直接无线连接 Switch 或飞智手柄。需要自适应扳机和键鼠功能时请使用 DS/Edge 模式。

协议参考：[DS5_Bridge Xbox 实现](https://github.com/SundayMoments/DS5_Bridge/tree/main/src/persona)。本分支使用独立 C 实现与 CherryUSB 传输层。

## 构建和测试

[A2-HS 与 A3-HS 构建和离线验证记录](HS-release/README.md) 包含本次镜像的 SHA-256 和模拟 ROM 测试结果。

[Windows 实机测试工具与 4DS 记录](hil/README.md) · [A2、A3 引脚与 USB 兼容性核对](hil/compatibility.md)。Haute42 3.27 的原厂读回与应用镜像比对已完成，实验固件仍待该板实测。

使用 [专用 Bouffalo SDK](https://github.com/sqlCRT/bouffalo_sdk/tree/b3532953322194233f80436701e7fb6bb4ad8275) 和 T-Head RISC-V 工具链。Windows 参考[构建与刷写说明](docs/SWITCH_PRO_CN.md#构建)。macOS 将 SDK 放在仓库同级的 `bouffalo_sdk` 目录，准备好工具链、CMake 和 GNU Make 4 后，在仓库根目录运行：

```sh
CMAKE_POLICY_VERSION_MINIMUM=3.5 BOARD_TYPE=lctech616 USB_SPEED=fs bash build_macos.sh build
```

固件输出到 `firmware/lctech616/ds5dongle-lctech616.bin`。该命令只构建，不会刷写。以下软件测试无需连接手柄：

```sh
# 配置协议与网页测试
npm ci
npm test

# 协议核心测试（Linux/macOS，需 C 编译器）
sh tests/ns2-test.sh
mkdir -p build-tests
cc -std=c11 -Wall -Wextra -Werror -Isrc tests/switch_pro_test.c src/switch_pro.c src/switch_usb.c -lm -o build-tests/switch-pro-test
./build-tests/switch-pro-test
```

Windows 可运行 `tests\run-native.cmd`（Visual Studio C++ Build Tools）。浏览器回归使用 Playwright 和模拟 WebHID，不能替代实机测试。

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
- [sqlCRT/ds5dongle-bl618-opensource](https://github.com/sqlCRT/ds5dongle-bl618-opensource)：本分支基于其蓝牙、USB、音频与触觉实现。
- [awalol/DS5Dongle](https://github.com/awalol/DS5Dongle)：上游原始移植来源。
- [Nintendo Switch Reverse Engineering](https://github.com/dekuNukem/Nintendo_Switch_Reverse_Engineering)：公开协议研究。
- [SDL](https://github.com/libsdl-org/SDL)：坐标转换与校准协议参考，未复制驱动实现。
- Bouffalo SDK、CherryUSB、Opus 及其他上游贡献者，见 [NOTICE](NOTICE)。

源代码遵循 [GPL-3.0](LICENSE)，第三方组件保留各自许可。发布修改后的产品时请同时提供对应源码。本项目与 Sony、Nintendo 无关联、未获其认可；相关名称与商标归各自权利人所有。

---

**English:** NS2HD-A3 is an experimental LCTech BL616 fork for DualSense and DualSense Edge. Mode 6 adds Switch 2 wake attempts and single-frame HD Rumble 2 translation with a 10.67 ms packet interval. Mode 4 provides separate USB headset audio. Switch 2 compatibility and end-to-end latency still need hardware testing. See the [NS2HD guide](docs/NS2HD_CN.md).
