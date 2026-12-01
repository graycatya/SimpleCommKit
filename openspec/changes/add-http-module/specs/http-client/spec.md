# Spec Delta

## ADDED Requirements

### Requirement: HTTP 客户端请求

系统 SHALL 提供 HTTP/HTTPS 客户端，支持以方法、URL、头部和二进制 body 发起请求，
并 SHALL 返回状态码、响应头部和响应 body。

#### Scenario: 同步请求返回完整响应

- **WHEN** 调用方发起合法的 HTTP 请求并等待完成
- **THEN** 系统返回状态码、头部、body 和最终 URL，失败时返回 false 并报告错误码

#### Scenario: 异步请求

- **WHEN** 调用方使用异步接口
- **THEN** 请求在独立线程执行，完成后通过响应或错误回调通知；同一实例不允许并发在途请求

#### Scenario: 参数非法

- **WHEN** URL 缺少 scheme/host、方法为空或 TLS 配置非法
- **THEN** 系统报告 InvalidArgument，不发起网络连接

### Requirement: HTTP 客户端 TLS、代理与重定向

系统 SHALL 支持 HTTPS、HTTP/HTTPS 代理和有限次重定向，并 SHALL NOT 无限跟随跳转。

#### Scenario: HTTPS 请求

- **WHEN** 构建包含可用的 TLS 后端且调用方提供合法证书配置
- **THEN** 系统完成 TLS 握手并按配置校验证书；无 TLS 后端时报告 NotSupported

#### Scenario: 代理

- **WHEN** 请求配置了 `http://` 或 `https://` 代理
- **THEN** HTTP 目标使用 HTTP 代理，HTTPS 目标使用 HTTPS 代理；代理不可达时报告 ConnectError

#### Scenario: 重定向

- **WHEN** 响应为 301/302/303/307/308 且存在 Location
- **THEN** 系统按 `max_redirects` 跳转；303 与 301/302 的 POST 改为 GET，307/308 保持方法与 body；
  超过上限报告 RedirectError

### Requirement: HTTP 客户端超时、取消与流式响应

系统 SHALL 支持请求超时、异步取消和按块接收响应体。

#### Scenario: 超时

- **WHEN** 请求超过配置的 `timeout_ms`
- **THEN** 系统中止请求并报告 Timeout

#### Scenario: 取消

- **WHEN** 调用方取消在途异步请求
- **THEN** 系统关闭底层连接，请求以 Cancelled 结束，且不触发成功响应回调

#### Scenario: 流式响应

- **WHEN** 调用方注册了分块回调且响应使用分块传输或普通 body
- **THEN** 每个到达的数据块回调一次，最后一块标记 `last=true`；流式模式下不累积完整 body
