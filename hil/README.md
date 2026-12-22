# Windows 实机测试与 4DS 兼容性记录

## A2-HS-R4 · Switch 2 实机复测

请先阅读[底座测试与字段说明](../docs/NS2HD_CN.md)。下列命令在仓库根目录执行，依赖 Node.js 和 `npm ci --prefix hil`。一次只连接一台模式 6 接收器。

- `node hil/host-read-r4.cjs` 只读导出上次主机诊断和当前 F3，双读核对保存的记录。
- `node hil/r4-y.cjs` 只读监听 Windows 输入。两杆同时上推到底停一秒，再同时下推到底停一秒。观察到两端后退出，超时四分钟。
- `node hil/r4-gain.cjs` 默认只读查看增益。明确添加 `--set-2` 会将增益改为 2.00 并保存，核对其余设置不变。单独添加 `--pulse` 会在已连接且增益为 2.00 时触发一次 150 ms 双侧试振。两个选项仅适用于 A2-HS-R4。

本地生成的日志、全片备份和个人设备配置请保留在本机。旧测试记录描述当时版本。


本目录对应 NS2HD A3 之后的 Windows 检查。测试用接收器返回 Haute42 3.27。原厂完整镜像、蓝牙配对数据、串口实例路径、原始设备清单和本机工具链均未公开。

## 2026-12-22 测试记录

|环境|结果|能说明什么|
|---|---|---|
|Windows，原厂固件|首次监听 10 秒，无设备。重新插入后 10 秒收到 8 包，出现两次超过 500 ms 的停流，其中一次在约 3.92 秒后恢复。|启动和配对期样本，不用于推算稳定状态延迟。|
|Windows，原厂固件|后续 4 秒收到 1663 包，报告到达间隔中位数 1.54 ms，P95 为 5.45 ms，最大 23.52 ms。|只有短时 USB 到达数据，无法代表端到端延迟、实际马达响应或长期稳定性。|
|只读备份|按住侧键插入后出现 349B:6160。首次等待未捕获 ROM，重新监听后成功。JEDEC C86016，4 MiB 两次读取逐字节一致，磁盘复读和 SHA-256 校验通过。重新枚举为 054C:0CE6 High-Speed，版本仍为 Haute42 3.27。|确认 ROM 入口和读取能力，未实测恢复写入。|
|离线检查|A2、A3 交接包中的应用均强制 FS。Boot2 和分区表匹配。模式 6 的两种速度和两种描述符类型共 8 个组合通过。|没有验证实验版在该板上启动、HS 枚举、Switch 2 游戏、唤醒或震动。|

[脱敏采样记录](results/2026-12-22.json) 保留了各采集窗口和体感字段变化计数。descTest 来自主机上独立运行的 C 描述符测试。[板型、引脚、分区和 USB 分析](compatibility.md) 记录了二进制偏移和复核条件。

## 使用

在 Windows 上安装 Node.js 22.15 或更新版本与 Python 3.12。以下命令在本目录执行。

```bat
npm ci --ignore-scripts
node mock.js
python -m pip install pyserial==3.5
python mock_read4ds.py
```

两项模拟均不需要接收器。mock.js 的日志文件以 mock- 开头。其余 .log、.jsonl 文件和根目录 private-backups/ 应保留在本机。

- node scan.js 列出 USB/HID 标识，node hil.js 记录 HID 接口。node identify.js 和 node bus.js 检查 ROM 串口属性。
- node monitor.js 60 采集一分钟，改为 28800 可运行八小时。只打开唯一匹配的游戏手柄集合，停止时退出码 2 表示未收到数据。停流可能来自主机调度，持续中性报告也无法证明蓝牙在线。
- node status.js 读取 DS 模式 F8、F9 和 FA。node motion.js 输出报告数和 IMU、摇杆、按键字段的不同取值数。旧版 F9 可能缺少连接状态。
- 用 .NET Framework 的 csc.exe 编译 Speed.cs 后在本机查看 USB 速度。此工具查询集线器，不发送手柄输出。
- read4ds.py 专用于已核对的 4DS 3.27、4 MiB 设备，参数是设备当前的 COM 口。监听约十分钟，仅在唯一匹配的 ROM 端口出现时读取。备份写入仓库根目录 private-backups/ 下的独立时间目录。使用 node verify-backup.js 加该目录路径验证，node table.js 加本地镜像路径核对分区表。Flash 转储不含 eFuse。

ROM 接口参数依据 [Bouffalo SDK](https://github.com/bouffalolab/bouffalo_sdk) 和 [4DS 协议实现](https://github.com/up2urheadlights/DS5Dongle-OTS/tree/b2f570df3b2356c5c1dc64b35276d5ae0016ca06/tools/flasher/src/bl616)。不运行第三方默认刷写流程。
