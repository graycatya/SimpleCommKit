# Design

## Context

动机见 `proposal.md - Why`。当前实现约束：

- `IBleCentralBackend` 已有四个平台实现和一个测试假后端；`Capabilities` 结构此前没有任何调用者。
- Android `minSdkVersion` 为 23，而 PHY API 从 API 26 开始提供。
- Android 的 `BluetoothGatt.readPhy()` 本身异步，结果经 `onPhyRead` 返回；`onPhyUpdate` 是链路自发事件，可能在任意时刻到达。
- Android 后端已用 `begin/await/finish` 串行化 GATT 事务，失败会关闭连接域。
- Apple CoreBluetooth 不公开 PHY；Windows WinRT 没有按连接的 PHY 设置/查询接口；Linux BlueZ D-Bus 同样没有。

## Goals / Non-Goals

**Goals:**

- 以最小公共 API 面提供真实 PHY 观测，且不改变现有链路行为。
- 跨平台降级语义一致：能力为 false、读取返回未知、错误可区分。
- 观测结果可验证：查询返回当前值，变化经独立事件通知。

**Non-Goals:**

- 不请求或切换 PHY，不提供 `setPreferredPhy` 等价接口。
- 不暴露 Coded PHY 的 S2/S8 选项。
- 不涉及连接间隔、连接优先级或吞吐调优。
- 不承诺任何平台一定运行在 2M。

## Decisions

### 1. 用独立公共方法暴露，而不是公开 `Capabilities`

`capabilities()` 此前是内部死代码，直接公开会泄露后端概念并扩大 ABI。改为新增 `peripheral_Can_Configure_Phy()`，内部仍由 `Capabilities.phy` 驱动。

替代方案：在公共头暴露 `SimpleCommKitBleCapabilities` → 后续每个能力都要扩结构，改动面更大。

### 2. 查询走阻塞式 `readPhy`，而不是缓存 `onPhyUpdate`

`peripheral_Get_Phy()` 复用 `transact` 的 action 9，在 `onPhyRead` 中完成等待。这样返回的是查询时刻的真实值；若只缓存 `onPhyUpdate`，从未收到更新时只能长期返回未知。

替代方案：仅缓存事件 → 无事件时无法区分“1M”与“未上报”。

代价：查询会触发一次 HCI 命令并受公共 Operation deadline 约束。

### 3. `onPhyUpdate` 使用独立 `EventType::PhyUpdated`

PHY 更新是链路自发事件，与通知订阅无关，也可能在任意 GATT 事务之间到达。复用 `Notification` 会污染订阅版本校验，复用 `pending` 会与并发事务竞争。

替代方案：把 PHY 更新塞进 `Notification` 的 data → 调用方需解析隐藏语义，且订阅未开启时会被丢弃。

### 4. 失败语义沿用项目既有契约

查询失败返回 `PHY_UNKNOWN`（0），通过 `set_Callback_Error` 报告 `SimpleCommKitBleNotSupported` 或超时。这与 MTU、TX power 等既有查询一致，不新增错误码。

替代方案：返回 `std::optional` → 与现有标量查询风格不一致。

### 5. 本次不提供 `Request_Phy`

Apple 无公开 API，Windows/Linux 无按连接接口，加入请求接口会让 3/4 平台只能返回 NotSupported，且“请求成功”不等于“已切换”。先取得真机 PHY 落点证据，再决定是否需要第二次变更。

替代方案：直接实现 `setPreferredPhy` → 无法在非 Android 平台验证，容易让调用方误以为已强制 2M。

### 6. 枚举值与 Android 常量对齐

`PHY_LE_1M = 1`、`PHY_LE_2M = 2`、`PHY_LE_CODED = 4` 与 `BluetoothDevice.PHY_LE_*` 一致，JNI 只需按字节传递，不做映射表。

## Risks / Trade-offs

- [查询失败会关闭连接域] `await` 的既有策略是所有事务失败即 `closeGatt`。→ 与 MTU 查询保持一致；`readPhy` 在正常连接下失败罕见，后续如出现误断连再单独放宽该 action。
- [厂商栈可能不回调 `onPhyRead`] → 依赖公共 deadline 结束等待；调用方通过错误回调感知超时。
- [Kotlin 改动未在本机编译验证] → 需要在 Android 工程构建并真机确认 `readPhy`/`onPhyUpdate` 实际回调。
- [跨平台预期偏差] 非 Android 平台永远返回未知，调用方需先用能力查询分支处理。

## Migration Plan

- 纯追加变更，无数据或配置迁移；既有消费者重新编译即可。
- 回滚方式：移除新增枚举、结构与三个方法及其内部实现，无持久化状态需要清理。

## Open Questions

- 无。显式请求已由后续变更 `add-ble-phy-request` 实现：新增 `peripheral_Request_Phy()` 与 Coded 的 NO_PREFERRED/S2/S8 选项，并在 Android 真机验证 2M→1M→2M。
