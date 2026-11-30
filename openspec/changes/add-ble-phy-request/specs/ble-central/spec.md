# Spec Delta

## ADDED Requirements

### Requirement: PHY 请求

系统 SHALL 提供显式请求当前连接链路层 PHY 的能力；请求 SHALL 为 advisory，提交成功
不代表链路已经切换，最终结果 MUST 通过 PHY 变化通知或再次查询确认。

#### Scenario: 支持的后端提交请求

- **WHEN** 当前后端支持 PHY 请求且外设已连接，调用方传入合法的 tx/rx/option
- **THEN** 请求成功提交，方法返回 true，且系统不阻塞等待 PHY 切换

#### Scenario: 结果需要观测确认

- **WHEN** 请求已提交
- **THEN** 链路真正切换时已注册的 PHY 变化回调收到新 tx/rx；调用方可再次调用
  `peripheral_Get_Phy()` 读取当前值

#### Scenario: 参数非法

- **WHEN** tx/rx 为 `PHY_UNKNOWN`、Coded 与非 Coded 混合，或 Coded 与 option 不匹配
- **THEN** 系统报告 InvalidArgument，且不向平台层提交请求

#### Scenario: 平台不支持

- **WHEN** 当前平台没有按连接的 PHY 请求接口
- **THEN** 系统报告 NotSupported，方法返回 false

#### Scenario: Coded PHY 映射

- **WHEN** Android 返回或接受 Coded PHY
- **THEN** 公共枚举使用 `PHY_LE_CODED`，不得把 Android 常量 3 与公共值 4 混淆

## MODIFIED Requirements

### Requirement: PHY 只读观测

系统 SHALL 提供查询当前连接链路层 PHY 的能力。默认 SHALL NOT 主动请求、切换或修改
PHY；仅当调用方显式调用 `peripheral_Request_Phy` 时，系统才可向对端提交 PHY 偏好请求。
能力查询、PHY 读取、PHY 请求和变化通知 SHALL 通过公共接口暴露，且不影响既有方法签名。

#### Scenario: 支持的后端返回真实 PHY

- **WHEN** 当前后端支持 PHY 查询且外设已连接
- **THEN** 能力查询返回 true，PHY 读取返回该连接实际的 tx/rx PHY（1M、2M 或 Coded），不伪造数值

#### Scenario: 不支持的后端明确降级

- **WHEN** 当前后端没有可用的按连接 PHY 接口
- **THEN** 能力查询返回 false，PHY 读取返回 PHY_UNKNOWN，并通过错误回调报告 NotSupported

#### Scenario: 链路 PHY 变化

- **WHEN** 系统栈在连接期间改变链路 PHY
- **THEN** 已注册的 PHY 变化回调收到新的 tx/rx PHY；断连后旧连接的迟到事件不得分发

#### Scenario: 接口不改变链路行为

- **WHEN** 调用方未调用 `peripheral_Request_Phy`，仅使用能力查询、PHY 读取或变化通知
- **THEN** 系统不向对端发送 PHY 请求，已连接链路的 PHY 与未使用该接口时保持一致
