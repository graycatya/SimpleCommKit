# Tasks

## 1. 公共接口与内部契约

- [x] 1.1 在 `SimpleCommKitBleCentral.h` 新增 `SimpleCommKitBlePhy`、`SimpleCommKitBlePhyInfo` 和三个公共方法；验证：公共头可被测试与 Python 绑定编译引用。
- [x] 1.2 扩展内部契约 `Capabilities.phy`、`IBleCentralBackend::phyInfo`、`EventType::PhyUpdated`；验证：四个平台后端及 `FakeBackend` 全部通过编译。

## 2. Android 实现

- [x] 2.1 在 `NativeBle.kt` 增加 action 9（`readPhy` 等待 `onPhyRead`）与 `onPhyUpdate` 事件（type 3），并在 `AndroidScanState.h` 转换为 `PhyUpdated`；验证：JNI 侧编译通过，C++ 事件路径由契约测试覆盖。
- [ ] 2.2 在 Android 工程构建 Kotlin 桥接，并在真机确认 `peripheral_Get_Phy()` 返回真实 tx/rx PHY、`onPhyUpdate` 可收到；验证：记录设备型号、Android 版本与实际 PHY 值。

## 3. 非 Android 后端降级

- [x] 3.1 Apple、Windows、Linux 后端声明不支持并返回 `PHY_UNKNOWN`/NotSupported；验证：`-Wall -Wextra -Werror` 编译通过，BlueZ 模拟测试无回归。

## 4. 绑定、测试与文档

- [x] 4.1 补充 `tests/ble/FakeBackend.h` 与 `tests/ble/test_native.cpp`，覆盖能力查询、PHY 读取与 `PhyUpdated` 事件分发；验证：`ctest` 全部通过。
- [x] 4.2 在 `SimpleCommKitPyBle` 注册 `Phy` 枚举、`PhyInfo` 与三个方法；验证：Python 扩展编译通过，冒烟脚本输出 `PHY_LE_2M = 2` 且三个方法可见。
- [x] 4.3 更新 `doc/BLE_ANDROID.md` 与 `doc/BLE_BACKENDS.md`，记录只读语义、API 26 下限与非 Android 平台限制；验证：文档审阅与能力矩阵一致。

## 5. 集成检查

- [x] 5.1 独立测试目录全量运行；验证：`ctest --test-dir build/ble-tests --output-on-failure` 5/5 通过。
- [ ] 5.2 真机回归：确认新增观测接口不改变连接、MTU 协商、读写与订阅行为；验证：Android 与至少一个桌面后端完成一轮既有会话。

## Workflow follow-up

- 归档前确认 `native-ble-backends` 已先归档，使 `openspec/specs/ble-central/spec.md` 成为本 delta 的基线。
