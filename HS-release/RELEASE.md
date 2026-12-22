# NS2HD · A2-HS / A3-HS 实验版 1（BL616 USB High-Speed） · `ns2hd-hs-exp.1`

> [!WARNING]
> **实验版，仅供具备同机备份和 ROM 恢复条件的开发者测试。** 尚未在目标接收器上验证这两份镜像的启动、USB 高速协商、恢复写入或 Switch 2 兼容性。

## 本次更新

两份应用均使用 LCTech BL616 板级定义，改为 USB High-Speed 构建，保留原 FS 版本。两份镜像分别对应不同的震动实现，每次只选一份。建议先测 A2-HS，再用 A3-HS 对比短促震动、停止拖尾和断连恢复。

| 文件 | 字节数 | 主要变化 |
|---|---:|---|
| `A2-HS.bin` | 821,952 | 对照版。保留震动更新的时间顺序，改进 USB 挂起后传输恢复和重复休眠时的重连处理。 |
| `A3-HS.bin` | 821,968 | 在 A2 基础上，模式 6 试用 142 字节 `0x32` 单帧蓝牙包，每包 32 帧。实际马达起振延迟和连续性待测。 |

模式 6 的 HID 标称轮询周期仍为 4 ms。HS 提高可用带宽，不能据此推断端到端延迟。HD 震动 2、主机唤醒、游戏兼容性和长期稳定性仍需实测。

## 刷写前必读

1. 先核对板型、GPIO、4 MiB Flash、活动槽及分区表。Haute42 3.27 样机只完成原厂读回与离线比对。同为 BL616 的接收器可能使用不同布局。条件不符请停止。
2. 在本机独立读取两次完整 Flash，确认逐字节相同并异地保存。先确认即使应用不能启动也可以进入 ROM，并准备好本机恢复方案。**不要公开含配对数据的备份。**
3. 每个 `.bin` 仅含主应用和 4096 字节启动头区域，不能去头、不能从地址零写入。仅对已核对的活动槽 0（起点 `0x010000`、容量 `0x200000`），此次两份文件按 4 KiB 对齐的范围均为 `0x010000–0x0D8FFF`。禁止整片擦除、覆盖 Boot2 或分区表、写入 eFuse。不要使用默认整包配置或网页 OTA。
4. 活动槽更新遇断电可能导致无法启动。保持供电稳定，完成后先全片回读，核对应用和范围外数据，再重启。校验异常应保留现场，避免继续尝试写入。启动后固件可能更改配对、校准或配置。

## 文件校验与来源

补齐 SDK 回溯表工具后，A2、A3 各自在空目录中重新构建。**请勿使用早期 812,016 字节的构建。** 最终镜像头 CRC、版本标识和 USB 初始化指令已核对，9 项模拟 ROM 测试通过。未执行实体刷写。

```text
7fa4b418548680ea1f94e32bf0cf741f66d3457ed31840e46c773fa3209ce576  A2-HS.bin
36a7e18341e5e6a3d12a1804a4c8236d77381548f5581aef66917f5cb05f4d0e  A3-HS.bin
```

[源码 A2](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/340da7520e0cff78fa8bf07ff0addda9788aca05) · [源码 A3](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/accfb5472b38a43396780115539a77e14d5f3784) · [SDK](https://github.com/sqlCRT/bouffalo_sdk/tree/b3532953322194233f80436701e7fb6bb4ad8275) · [构建与测试记录](https://github.com/Sijiahui/ds5dongle-switch-pro/tree/master/HS-release) · [GPL-3.0](https://github.com/Sijiahui/ds5dongle-switch-pro/blob/master/LICENSE) · [第三方声明](https://github.com/Sijiahui/ds5dongle-switch-pro/blob/master/NOTICE)

GitHub 自动生成的 Source code 对应此发布标签。A2 应用源码请使用上方单独的 A2 链接。
