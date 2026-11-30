# Design

## Context

- 只读观测已在 CLS-AL00 / Android 12 验证：连接 VOXAi_845D 后 `peripheral_Get_Phy()`
  返回 tx=2M、rx=2M，MTU 247；`onPhyUpdate` 在未发生切换时不会触发。
- Android `BluetoothGatt.setPreferredPhy(txPhy, rxPhy, phyOptions)` 自 API 26 提供，
  返回 void；控制器可以拒绝请求，真正结果通过 `onPhyUpdate` 上报。
- Android 常量：`PHY_LE_1M=1`、`PHY_LE_2M=2`、`PHY_LE_CODED=3`；选项
  `PHY_OPTION_NO_PREFERRED=0`、`S2=1`、`S8=2`。
- 公共枚举 `SimpleCommKitBlePhy` 使用 HCI mask：1M=1、2M=2、Coded=4。
- Apple CoreBluetooth、Windows WinRT、Linux BlueZ D-Bus 均没有按连接的 PHY 请求接口。

## Goals / Non-Goals

**Goals:**

- 提供显式 PHY 请求接口，默认不调用则不改变链路行为。
- 跨平台语义一致：Android 支持，其余平台返回 NotSupported。
- 请求与结果分离：提交成功和链路真正切换是两件事，调用方可观测、可验证。
- 修正 Coded PHY 在 Android 与公共枚举之间的 3/4 映射。

**Non-Goals:**

- 不保证请求被接受，不承诺特定 PHY 或吞吐。
- 不涉及连接间隔、连接优先级、数据长度扩展或自动重试。
- 不暴露 Coded PHY 的其它编码选项。
- 不改变既有 `peripheral_Get_Phy()`、`peripheral_Can_Configure_Phy()` 与
  `peripheral_Set_Callback_On_Phy_Updated()` 的语义。

## Decisions

### 1. 新增 `peripheral_Request_Phy`，返回提交结果

签名：

```cpp
bool peripheral_Request_Phy(SimpleCommKitBlePhy tx, SimpleCommKitBlePhy rx,
                            SimpleCommKitBlePhyCodedOption option = PHY_CODED_NO_PREFERRED);
```

返回 true 表示请求已提交给系统；返回 false 并触发错误回调表示不支持、参数非法或
GATT 调用失败。结果必须通过 `On_Phy_Updated` 或再次 `Get_Phy()` 确认。

替代方案：阻塞等待 `onPhyUpdate` 后返回最终 PHY。若请求值与当前值相同，系统通常
不会产生更新事件，阻塞接口只能靠超时区分“已是目标值”和“请求失败”，语义更差。

### 2. 请求只在显式调用时发生

不提供自动请求、不在连接时默认调用 `setPreferredPhy`。这样未使用新接口的调用方
与 `add-ble-phy-observation` 验证过的行为完全一致。

### 3. 参数校验在公共层完成

- tx/rx 不能为 `PHY_UNKNOWN`。
- Coded 与非 Coded 不能混合。
- 非 Coded 必须使用 `PHY_CODED_NO_PREFERRED`；Coded 允许
  `PHY_CODED_NO_PREFERRED`、`PHY_CODED_S2` 或 `PHY_CODED_S8`。
- 非法组合返回 InvalidArgument，不进入平台层。

### 4. Android 映射与 API 下限

- 公共 1/2/4 → Android 1/2/3；Android 回调 3 → 公共 4。
- API < 26 返回 NotSupported；调用前仍需 BLUETOOTH_CONNECT。
- 提交后不等待回调；探针在请求 1M 后等待 `onPhyUpdate`，再用 `Get_Phy()` 复读确认。

### 5. 其它平台

Apple、Windows、Linux 的 `requestPhy` 直接报告 NotSupported，`Can_Configure_Phy`
继续返回 false，与现有能力矩阵一致。

## Risks / Trade-offs

- 控制器可能忽略请求，探针只记录“请求已提交、链路保持 2M”，不把未切换判为 API 失败。
- Coded PHY 依赖设备和控制器支持，S2/S8 可能被拒绝；同样以观测结果为准。
- 新增公共方法扩大 ABI，但为追加，不破坏既有签名。
