# A2-HS / A3-HS · Windows 构建与核对

2026-12-22 的两份 HS 构建分别基于 A2（340da75）和 A3（accfb54）源码快照。保留 FS 版本。此目录提供开发工具和[本地构建、离线验证记录](2026-12-22.txt)。本仓库未附设备备份、编译产物或私有配置。

|产物|字节|SHA-256|
|---|---:|---|
|A2-HS.bin|821952|`7fa4b418548680ea1f94e32bf0cf741f66d3457ed31840e46c773fa3209ce576`|
|A3-HS.bin|821968|`36a7e18341e5e6a3d12a1804a4c8236d77381548f5581aef66917f5cb05f4d0e`|

补齐 SDK 回溯表脚本后在空构建目录重建，替代前期 812016 字节版本。参阅[预发布说明与刷写注意事项](RELEASE.md)。

两份应用在相对偏移 0x94BD2 清除 FORCE_FS。镜像头 CRC 校验通过，Boot2 和分区表与原机对应区域一致。应用从 0x10000 开始，末字节分别为 0xD8ABF、0xD8ACF，4 KiB 对齐的擦除窗口止于 0xD8FFF。窗口按本次镜像计算，不可作为其他文件的固定范围。

## 复现条件

- 在 Windows 上设置 BL_SDK_BASE、TOOLCHAIN_PATH 和可用的 Python 3。记录使用 [sqlCRT SDK](https://github.com/sqlCRT/bouffalo_sdk/tree/b3532953322194233f80436701e7fb6bb4ad8275) 和玄铁 GCC 10.4.0 V2.10.2。编译时间与环境变化可能使哈希不同。
- 需要本地交接包的 packages/A2.zip、packages/A3.zip 和 SHA256SUMS.txt。将各自的 source-snapshot.zip 解压至 HS-build/A2 和 HS-build/A3，在仓库根目录运行 `HS-build\build.cmd A2` 和 `HS-build\build.cmd A3`。脚本仅调用 build。
- 公开版移除了本机备份路径和设备专属哈希。私有文件 HS-release/local_approval.json 的 directory 字段是 private-backups 下的原始备份目录名，sha256 字段是已独立核对的整片摘要。两次备份必须逐字节相同。不要把这些文件提交到仓库。
- HS-build/check.py 需要 Capstone 5.0.6 和本地备份。它会生成两份本地应用副本并重写 approved.py。重建后应复核差异，不要将新摘要直接视为既有验证记录。test_offline.py 使用内存模拟 ROM，依赖对应镜像和本机双读备份。
- firmware_only.py 默认只做离线计划校验。实机写入路径会擦除活动应用区，存在中断后不能正常启动的风险。未经独立核对不要启用。脚本没有整片恢复功能。备份和分区资料见 [Windows HIL](../hil/README.md)。

本地开发版本 9 项模拟测试通过，涵盖错误输入、备份错误、读回损坏、地址越界等。该结果未验证实体写入、恢复、HS 协商或 Switch 2 运行。
