# Proposal

## Why

`add-ble-phy-observation` 已在 Android 真机验证只读观测：连接后 `peripheral_Get_Phy()` 返回
tx=2M、rx=2M。但该变更把“请求或切换 PHY”明确列为 Non-Goals，调用方仍无法主动请求
1M、2M 或 Coded PHY。本变更在观测能力之上增加显式、可验证的 PHY 请求，用于吞吐调优、
弱信号复现和跨设备对比，同时保持“未调用则不改变链路”的既有行为。

## What Changes

- 新增 `SimpleCommKitBlePhyCodedOption` 枚举，表达 Coded PHY 的无偏好、S2、S8 选项。
- 新增 `peripheral_Request_Phy(tx, rx, option)` 公共方法；Android API 26+ 调用
  `BluetoothGatt.setPreferredPhy()`，API 23–25 与其它平台报告 NotSupported。
- 请求语义为 advisory：返回 true 仅表示请求已提交，结果 SHALL 通过 `onPhyUpdate`
  和显式 `peripheral_Get_Phy()` 验证，不承诺控制器一定接受。
- 修正 Android Coded PHY 的映射：Android 常量为 1/2/3，公共枚举为 1/2/4。
- 同步 Python 绑定、内部后端契约、假后端与契约测试、Android 探针验证和文档。

## Capabilities

### New Capabilities

无。

### Modified Capabilities

- `ble-central`：在“PHY 只读观测”之上增加“PHY 请求”要求，并明确默认不请求、
  请求结果需观测确认；修改原要求中禁止任何主动请求的约束。

## Impact

- 公共头文件与 ABI：追加枚举与方法，既有调用方无需修改。
- 平台实现：`src/SimpleCommKitBle/src/backends/android`、`apple`、`linux`、`windows`，
  以及 `NativeBle.kt`、`BleCentralNative.cpp`。
- 内部契约：`IBleCentralBackend::requestPhy`。
- 绑定与测试：`SimpleCommKitPyBle`、`tests/ble/FakeBackend.h`、`tests/ble/test_native.cpp`、
  `tests/android/ble-probe`。
- 文档：`doc/BLE_ANDROID.md`、`doc/BLE_BACKENDS.md`。
- 不新增第三方依赖，不涉及许可变化。
- 归档顺序：`native-ble-backends` → `add-ble-phy-observation` → 本变更。
