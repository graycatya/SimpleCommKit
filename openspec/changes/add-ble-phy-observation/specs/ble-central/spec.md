# Spec Delta

## ADDED Requirements

### Requirement: PHY 只读观测

系统 SHALL 提供查询当前连接链路层 PHY 的能力，并 SHALL NOT 主动请求、切换或修改 PHY。能力查询、PHY 读取和 PHY 变化通知 SHALL 通过公共接口暴露，且不影响既有方法签名。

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

- **WHEN** 调用方使用能力查询、PHY 读取或 PHY 变化通知
- **THEN** 系统不向对端发送 PHY 请求，已连接链路的 PHY 与未使用该接口时保持一致
