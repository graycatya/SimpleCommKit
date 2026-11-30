# Tasks

## 1. 公共接口与内部契约

- [x] 1.1 在 `SimpleCommKitBleCentral.h` 新增 `SimpleCommKitBlePhy`、`SimpleCommKitBlePhyInfo` 和三个公共方法；验证：公共头可被测试与 Python 绑定编译引用。
- [x] 1.2 扩展内部契约 `Capabilities.phy`、`IBleCentralBackend::phyInfo`、`EventType::PhyUpdated`；验证：四个平台后端及 `FakeBackend` 全部通过编译。

## 2. Android 实现

- [x] 2.1 在 `NativeBle.kt` 增加 action 9（`readPhy` 等待 `onPhyRead`）与 `onPhyUpdate` 事件（type 3），并在 `AndroidScanState.h` 转换为 `PhyUpdated`；验证：JNI 侧编译通过，C++ 事件路径由契约测试覆盖。
  - 修正（2026-11-30）：`BluetoothGatt.readPhy()` 的官方签名为 `void`，原 `if (!readPhy())` 无法编译；已改为调用后等待 `onPhyRead`，重新构建 AAR 与探针通过。
- [x] 2.2 在 Android 工程构建 Kotlin 桥接，并在真机确认 `peripheral_Get_Phy()` 返回真实 tx/rx PHY、`onPhyUpdate` 可收到；验证：记录设备型号、Android 版本与实际 PHY 值。
  - 2026-11-30 真机 CLS-AL00 / Android 12（API 31）：连接 VOXAi_845D（50:C0:F0:6D:84:5D），MTU 247，`peripheral_Get_Phy()` 返回 tx=2M/rx=2M，等待 5 秒后复读仍为 2M，PHY 读取 PASS。
  - 2026-11-30 通过后续 `add-ble-phy-request` 的显式请求多次重试后观察到
    `onPhyUpdate` 2M → 1M → 2M，事件回调与变化链路均已验证。
  - 探针新增设备选择界面与 `phy_only` 模式，可用任意可连接 BLE 设备复测。

## 3. 非 Android 后端降级

- [x] 3.1 Apple、Windows、Linux 后端声明不支持并返回 `PHY_UNKNOWN`/NotSupported；验证：`-Wall -Wextra -Werror` 编译通过，BlueZ 模拟测试无回归。

## 4. 绑定、测试与文档

- [x] 4.1 补充 `tests/ble/FakeBackend.h` 与 `tests/ble/test_native.cpp`，覆盖能力查询、PHY 读取与 `PhyUpdated` 事件分发；验证：`ctest` 全部通过。
- [x] 4.2 在 `SimpleCommKitPyBle` 注册 `Phy` 枚举、`PhyInfo` 与三个方法；验证：Python 扩展编译通过，冒烟脚本输出 `PHY_LE_2M = 2` 且三个方法可见。
- [x] 4.3 更新 `doc/BLE_ANDROID.md` 与 `doc/BLE_BACKENDS.md`，记录只读语义、API 26 下限与非 Android 平台限制；验证：文档审阅与能力矩阵一致。

## 5. 集成检查

- [x] 5.1 独立测试目录全量运行；验证：`ctest --test-dir build/ble-tests --output-on-failure` 5/5 通过。
- [x] 5.2 真机回归：确认新增观测接口不改变连接、MTU 协商、读写与订阅行为；验证：Android 与至少一个桌面后端完成一轮既有会话。
  - Linux 桌面端已完成（2026-11-30，GO 3S 1XKXWJ / FB:1E:BB:27:DC:0C）：连接 3.93 s、6 个服务 12 个特征、读取 0x2A00 返回 12 字节设备名、Notify 配置与退订、断连均正常；PHY 与 MTU 均返回 0 并报告 NotSupported。
  - Android 侧已完成（2026-11-30，用户确认）：扫描、连接、MTU 247、PHY 读取与断开正常；完整 GATT 载荷回归未单独记录，本次改动不涉及读写与订阅路径。

## 6. 验证工具与构建（2026-11-30）

- [x] Android 探针加入手动界面：扫描并选择设备，按钮执行 PHY 或 IM948 测试；保留 `device_address` 自动模式和新增 `run_scan` 扫描回归入口。
- [x] `NativeProbe.cpp` 新增 `nativeScanDevices()`、`nativePhy()`；修复 `adapter_Scan_For()` 秒/毫秒单位错误、结果重复输出以及 `readPhy()` 返回值编译问题。
- [x] `tests/android/ble-probe/build_probe.py` 按平台选择 `aapt`/`zipalign`，可在 macOS 构建。
- [x] 验证：APK 构建、安装与界面操作通过；扫描 26–60 个设备无重复；PHY 真机读取 PASS；主机 `ctest` 3/3 通过。

## Workflow follow-up

- 归档前确认 `native-ble-backends` 已先归档，使 `openspec/specs/ble-central/spec.md` 成为本 delta 的基线。
