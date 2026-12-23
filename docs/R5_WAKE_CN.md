# A2-HS-R5 · Windows 与 Switch 2 唤醒测试

基线为 [A2-HS-R4](https://github.com/Sijiahui/ds5dongle-switch-pro/commit/77815df)。保留 High-Speed、底座握手、双摇杆方向、0x39 双帧输出和多帧震动。R4 实机曾出现手柄已回连但主机未亮屏。R5 尚未完成底座实测。

## Windows 准备

1. 保留昨晚实测通过的 R4 主固件、全片备份及校验值。先用 `git status -sb` 确认 Windows 工作区没有待保留的改动，切到 master 后执行 `git pull --ff-only origin master`。如果工作区有改动或无法快进，保留现场，另建目录克隆。
2. 沿用昨晚的专用 SDK 和工具链，在仓库根目录按 [High-Speed 构建说明](../README.md#构建和测试)编译，检查产物 `firmware/lctech616/ds5dongle-lctech616-hs.bin`。只有固件更新后才有 R5 唤醒逻辑。
3. 沿用已验证的仅主固件区流程，先双读备份，核对当前 R4、目标镜像、分区和板型。写入后回读，并确认主固件范围外字节未变。不要覆盖 boot2、分区或配对数据。仓库 HS-release 中的旧工具只批准历史 A2/A3 镜像，不能直接刷 R5。校验不通过时停止，不要跳过保护。

## 复测

1. 运行 `start-config.cmd`，连接接收器。确认版本含 `NS2HD-A2-HS-R5`，模式为 Switch 2 Pro（6）。在高级设置中开启唤醒，保存并重新连接确认。开关默认关闭，切换模式不会自动开启。
2. 将接收器插回已开机且开启 Pro 手柄有线通信的底座，重新注册（L1 + R1）。USB 注册现在优先使用 BLE 广播身份地址，主机可能视为新手柄。确认按键、双杆、游戏震动仍正常，保持连接至少 35 秒以保存底座诊断。
3. 让主机休眠，保持底座 USB 供电。等 15 秒，按一次 PS。分别记录手柄回连、主机亮屏、恢复输入是否成功。至少等 5 秒再拔出。建议短休眠和长休眠各试 3 次。
4. 回到电脑，使用本次代码的配置页导出「连接诊断」，查看顶层 `ns2Wake`。也可安装 `npm ci --prefix hil` 后运行只读命令 `node hil/host-read-r4.cjs`，该脚本兼容 R5。诊断的唤醒字段不包含地址或密钥。

| 字段或 lastAttempt 值 | 含义 |
|---|---|
| enabled | 当前开关。为 false 时不发送唤醒广播 |
| addressKnown | 已加载有效目标地址。为 false 时先确认开关，再接开机底座重新注册 |
| none | 没有已保存的尝试记录，检查供电、USB 状态及手柄回连 |
| missing-address | 触发时没有可用的主机地址 |
| start-failed | 蓝牙栈连续三次未能启动广播 |
| started-suspend | USB 挂起后蓝牙栈接受了广播请求 |
| started-usb-loss | 注册后出现 USB 复位或断开，持续未配置至少 2 秒后，由新按键或回连触发广播 |

lastAttempt 是最近一次成功保存的结果，跨重启保留，可能来自上次测试。广播启动不证明主机收到了信号。若底座断电，接收器无法监听。不要只看手柄灯判断主机已唤醒。

## 回退

只查看旧代码可运行 `git show 77815df`。需要独立的 R4 源码时，在当前仓库执行 `git archive --format=zip -o ../R4-source.zip 77815df`，解压到新目录。Git 保存源码，无法复原接收器闪存或本机未提交的固件。设备回退优先使用昨晚已核验的 R4 主固件，并沿用同样的备份和回读流程。
