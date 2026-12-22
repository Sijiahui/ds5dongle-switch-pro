# Haute42 3.27 与 A2、A3 兼容性核对

本次兼容性核对只读文件，未连接 ROM，未生成刷写镜像，未更改原工程、固件或设备。依据本机双读的 4 MiB 备份、原始 ZIP 内实际 .bin 和各自 source-snapshot.zip。设备外观和商品详情未核实，型号依据固件和 USB 行为推断为 Haute Adapter 4DS 系列。

## 结论

原厂活动 FW 槽可以容纳任一完整实验应用镜像，启动头布局匹配。侧键和单灯的用脚高度吻合。现成两包强制 FS。若目标包含保持 Windows 480 Mbps，请先另构建并验证 HS 版本。暂不建议直接用现成整包。未验证实体启动、无线、马达、NS2、恢复回写。

## 原厂及应用二进制证据

- JEDEC C86016，4 MiB，双读 SHA-256 在本机私存。原厂两个分区表相同且 CRC 正确，FW 活动索引 0，表内 len=0，起点 0x010000，容量 0x200000。原厂有效应用长 869920 字节。另一地址 0x210000 与 mfg 重叠，未假定为空。
- 两个 ZIP 均复核交接清单。各自 Boot2 文件 52576 字节及分区表文件 308 字节与原厂对应字节完全一致。应用 BFNP 头、FCFG 和 PCFG CRC 均通过。首 4096 字节仅镜像长度与头 CRC 字节不同。A2/A3 各 799488 字节，包含不可省略的 4096 字节头部区域。
- 内存模拟覆盖范围 0x010000–0x0D32FF（含末字节）。按 4 KiB 对齐共 196 扇区，末扇区止于 0x0D3FFF。模拟范围外全片一致，包括 Boot2、两张表、备用槽及用户数据。原应用尾部仍有 67104 字节超出模拟擦除范围，不在新镜像声明的有效长度中。未在板上验证加载器或工具行为。
- 两包 flash_prog_cfg.ini 都列出 Boot2、partition、FW。现有升级实现 src/firmware_update_port.c 写非活动槽并切换分区表，而且只开放 LCTech FS，不能用来证明原厂 OTA 支持实验包。若以后授权只刷主程序，需限定地址和擦除范围，先验证实际工具不会重打包、改表或擦全片，写后首次启动前全片回读核对。活动槽替换若中断可能无法启动，依赖 ROM 恢复。不可视为自动回滚。
- 只替换应用也不能保证首次运行后保留全部配对。main.c:1484–1495 初始化 MTD、EasyFlash、配置与映射，config.c 和 bt_hid_host.c 会持久化状态。保留两份原机备份，避免公开分发。

## 板型和引脚

A2/A3 的 board_config.h、构建配置、Pro2 描述符实现相同。Makefile 为 bl616/bl616dk，板级宏 BOARD_LCTECH_616。4DS 第三方资料称 QFN40，未拆机核对封装、PCB 修订号或实测电平。SDK 参考版本见下，原构建未附完整 SDK 和 ELF。应用源码未见直接配置 GPIO32/33。

|信号|原厂镜像相对偏移|A2 / A3 相对偏移|判断|
|---|---|---|---|
|侧键|0x35698|0x2FA74 / 0x2FC76|均有 GPIO2 检查、偏移 0x8CC 和输入位 28 掩码，原厂非零分支符合按下逻辑。A2/A3 高有效，长按 3 秒清配对。|
|状态灯|0x53612、0x5364C|0x50FE6 / 0x51176|单灯逻辑均出现 27 和 1<<27，寄存器偏移 0xAF4、0xAEC。实验源码低电平点亮，原厂输出分支一致。|
|USB|0x613FC、0x61402|0x31A5C / 0x31BEE|原厂具备设置和清除 FORCE_FS 的分支，实测 HS。A2/A3 固定置位 bit 9 后置复位位。|
|调试串口|4DS 移植资料|参考 SDK GPIO21/22|未核实本机引出情况，ROM USB 串口正常并不能证明外部 UART 接线。|

## USB 与低延迟

- FS 12 Mbps，HS 480 Mbps。A2/A3 均有 LCT616-DS5 3.18 标识，无 H 后缀。build_windows.bat、build_macos.sh 和 CMakeLists.txt 区分 FS/HS，HS 需要重新构建。建议保留现成 FS 做对照，先独立核对 HS 生成物，再另行决定上板。
- 从两份源码快照分别抽取 pro2.c 的描述符代码，在 Windows 用 Zig 0.13.0 的 C 编译器运行。FS/HS 与当前/其他速度组合共 8 项通过，详见 desc-test.log。模式 6 的中断端点 0x84/0x01 均 64 字节，FS bInterval=4，HS bInterval=6，标称均为 4 ms。Bulk 0x82/0x03 由 64 增到 512 字节。该测试不覆盖控制器 FIFO、PHY、实际调度或端到端时延。
- Windows DS 模式的轮询设置与模式 6 不同。另有一项精细触觉风险，DS 模式 USB 音频 OUT 承载触觉的通道，ds5_usb_audio.c:125–139 的 OUT 端点固定 bInterval=4，注释按 HS 1 ms 设计。usb_gamepad.c:698–706、729–752、1271–1276 仅看到其他速度描述符改为 1。实际 FS 枚举需抓取当前配置和等时流验证，不能据此认定失效。模式 6 使用另一套描述符。

## 复核

从 A3 版本的仓库根目录运行。需自行提供原始交接包的 packages/A2.zip、packages/A3.zip、SHA256SUMS.txt，以及本机双读备份及校验文件。请将 YYYYMMDD-HHMMSS 换成本地备份目录名。第一条只需 Python 3，第二条另需 capstone 5.0.6，第三条需要 Zig 0.13.0。Capstone 对部分 T-Head 扩展只显示原始字节，指令定位限定本次镜像。
```
python hil/compat.py private-backups/YYYYMMDD-HHMMSS
python hil/fw_evidence.py private-backups/YYYYMMDD-HHMMSS
python hil/desc_test.py C:/Tools/zig/zig.exe
```
参考 [4DS 引脚记录](https://github.com/up2urheadlights/DS5Dongle-OTS/blob/b2f570df3b2356c5c1dc64b35276d5ae0016ca06/src/port/bl616/board_haute.h)、[SDK USB 初始化](https://github.com/sqlCRT/bouffalo_sdk/blob/b3532953322194233f80436701e7fb6bb4ad8275/drivers/lhal/src/bflb_usb_v2.c#L763-L775)、[USB 寄存器](https://github.com/sqlCRT/bouffalo_sdk/blob/b3532953322194233f80436701e7fb6bb4ad8275/drivers/lhal/include/hardware/usb_v2_reg.h)、[Windows USB 端点说明](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/usbspec/ns-usbspec-_usb_endpoint_descriptor)。
