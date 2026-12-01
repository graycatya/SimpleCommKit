# Spec Delta

## ADDED Requirements

### Requirement: HTTP 服务端

系统 SHALL 提供 HTTP/HTTPS 服务端，能够监听端口、分发请求、写入响应并支持分块流式响应。

#### Scenario: 启动与停止

- **WHEN** 调用方在合法端口启动服务器
- **THEN** 服务器开始监听并回调请求；端口不可用时报告 ServerStartError；重复停止幂等

#### Scenario: 请求分发

- **WHEN** 收到请求
- **THEN** 回调收到方法、路径、查询、头部、body 和远端地址，调用方可设置状态码、头部并写入 body

#### Scenario: 分块流式响应

- **WHEN** 调用方多次写入数据且未设置 Content-Length
- **THEN** 系统使用 chunked 编码逐块发送，并在结束时发送终止块

#### Scenario: HTTPS 服务端

- **WHEN** 启用 TLS 且提供证书与私钥
- **THEN** 服务器使用 HTTPS 监听同一端口；TLS 后端不可用时报告 NotSupported
