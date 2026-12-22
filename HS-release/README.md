# A2-HS / A3-HS · Windows 构建与核对

2026-12-22 的两份 HS 构建分别基于 A2（340da75）和 A3（accfb54）源码快照。保留 FS 版本。此目录提供开发工具和[本地构建、离线验证记录](2026-12-22.txt)。本仓库未附设备备份、编译产物或私有配置。

|产物|字节|SHA-256|
|---|---:|---|
|A2-HS.bin|812016|`61362c33016ffad41f407e45f9f2fd905e1436611da4dffb5801f6efcc3180ab`|
|A3-HS.bin|812016|`3bf70a63af3b96dfd28670da6ba61f7640c84922b1f59c9b4a8ee4745b472f99`|

两份应用在相对偏移 0x94BD2 清除 FORCE_FS。镜像头 CRC 校验通过，Boot2 和分区表与原机对应区域一致。应用从 0x10000 开始，末字节为 0xD63EF，4 KiB 对齐的擦除窗口止于 0xD6FFF。窗口按本次镜像计算，不可作为其他文件的固定范围。

## 复现条件

- 在 Windows 上设置 BL_SDK_BASE、TOOLCHAIN_PATH 和可用的 Python 3。记录使用 [sqlCRT SDK](https://github.com/sqlCRT/bouffalo_sdk/tree/b3532953322194233f80436701e7fb6bb4ad8275) 和玄铁 GCC 10.4.0 V2.10.2。编译时间与环境变化可能使哈希不同。
- 需要本地交接包的 packages/A2.zip、packages/A3.zip 和 SHA256SUMS.txt。将各自的 source-snapshot.zip 解压至 HS-build/A2 和 HS-build/A3，在仓库根目录运行 `HS-build\build.cmd A2` 和 `HS-build\build.cmd A3`。脚本仅调用 build。
- 公开版移除了本机备份路径和设备专属哈希。私有文件 HS-release/local_approval.json 的 directory 字段是 private-backups 下的原始备份目录名，sha256 字段是已独立核对的整片摘要。两次备份必须逐字节相同。不要把这些文件提交到仓库。
- HS-build/check.py 需要 Capstone 5.0.6 和本地备份。它会生成两份本地应用副本并重写 approved.py。重建后应复核差异，不要将新摘要直接视为既有验证记录。test_offline.py 使用内存模拟 ROM，依赖对应镜像和本机双读备份。
- firmware_only.py 默认只做离线计划校验。实机写入路径会擦除活动应用区，存在中断后不能正常启动的风险。未经独立核对不要启用。脚本没有整片恢复功能。备份和分区资料见 [Windows HIL](../hil/README.md)。

本地开发版本 9 项模拟测试通过，涵盖错误输入、备份错误、读回损坏、地址越界等。该结果未验证实体写入、恢复、HS 协商或 Switch 2 运行。
