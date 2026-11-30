# Proposal

## Why

当前 BLE 公共接口无法观测已连接链路的 PHY：Android 上系统栈可能已经协商到 2M PHY，也可能仍停留在 1M，调用方无从判断，吞吐问题只能靠猜测。本次先提供只读观测，不请求或修改 PHY，避免影响既有跨平台行为。

## What Changes

- 在 `SimpleCommKitBleCentral.h` 新增 `SimpleCommKitBlePhy` 枚举与 `SimpleCommKitBlePhyInfo` 结构，表达 1M、2M、Coded 与未知。
- 新增 `peripheral_Can_Configure_Phy()`、`peripheral_Get_Phy()`、`peripheral_Set_Callback_On_Phy_Updated()` 三个方法；本次不新增任何修改 PHY 的接口。
- Android 后端在 API 26+ 通过 `BluetoothGatt.readPhy()` 与 `onPhyRead` 返回当前 tx/rx PHY，并用 `onPhyUpdate` 汇报链路变化；API 23–25 报告 NotSupported。
- Apple、Windows、Linux 后端声明不支持：能力查询返回 false，读取返回 `PHY_UNKNOWN` 并通过错误回调报告 `SimpleCommKitBleNotSupported`。
- 同步更新 Python 绑定、内部后端契约、契约测试与能力矩阵文档。
- 不修改任何既有方法签名或错误码值；新增接口为 ABI 追加，不属于 **BREAKING** 变更。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `ble-central`：新增“PHY 只读观测”需求，约束能力声明、错误语义与跨平台差异。该 capability 由尚未归档的 `native-ble-backends` 变更引入，本变更的归档顺序依赖它先归档。

## Impact

- 公共头文件与 ABI：新增枚举、结构与三个方法，既有调用方无需修改。
- 平台实现：`src/SimpleCommKitBle/src/backends/android`、`apple`、`linux`、`windows`，以及 `NativeBle.kt`、`AndroidScanState.h`、`BleCentralNative.cpp`。
- 内部契约：`Capabilities.phy`、`IBleCentralBackend::phyInfo`、`EventType::PhyUpdated`。
- 绑定与测试：`SimpleCommKitPyBle`、`tests/ble/FakeBackend.h`、`tests/ble/test_native.cpp`。
- 文档：`doc/BLE_ANDROID.md`、`doc/BLE_BACKENDS.md`。
- 不新增第三方依赖，不涉及许可变化。
