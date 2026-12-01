# Proposal

## Why

SimpleCommKit 目前提供 TCP、UDP、WebSocket、MQTT 和 BLE，但没有 HTTP 客户端或服务端。
业务侧只能手写 HTTP 报文，或额外引入一个与现有 PIMPL、错误码、回调和 Python 绑定风格
不一致的第三方库。仓库已经内置 libhv，其 HTTP 实现可以直接复用，不需要新增依赖。

## What Changes

- 新增 `SimpleCommKitHttp` 模块，包含 `SimpleCommKitHttpClient` 与
  `SimpleCommKitHttpServer`，公共 API 延续 TCP 模块的命名和生命周期风格。
- 客户端支持同步/异步请求、TLS、有限次重定向、HTTP/HTTPS 代理、超时、取消，
  以及按块接收响应体（分块传输、流式下载）。
- 服务端支持可选 TLS 监听、统一请求回调、状态码/头部写入、分块流式响应和生命周期管理。
- 新增 HTTP 模块错误码与 `ModuleID::SimpleCommKitHttp`，不改变既有错误码值。
- 新增 `SimpleCommKitPyHttp` Python 绑定和 C++ 示例。
- 新增 HTTP 集成测试，覆盖 GET/POST、分块、重定向、超时和取消。
- CMake 增加 `ENABLE_SIMPLECOMMKIT_HTTP` 与 `SIMPLECOMMKIT_HTTP_TESTS` 选项。

## Capabilities

### New Capabilities

- `http-client`：HTTP/HTTPS 客户端请求、TLS、重定向、代理、超时/取消与流式响应。
- `http-server`：HTTP/HTTPS 服务端监听、请求分发、分块流式响应与生命周期。

### Modified Capabilities

无。

## Impact

- 代码：新增 `src/SimpleCommKitHttp`、`src/SimpleCommKitPyHttp`、
  `examples/SimpleCommKitHttp`、`tests/http`。
- 构建：根 CMake 模块列表、Python 模块列表、示例映射和错误码模块表。
- 依赖：复用 `3rdparty/libhv`；TLS 依赖 OpenSSL（`WITH_SIMPLECOMMKIT_OPENSSL=ON`），
  Darwin 可使用系统 AppleTLS。无新增第三方库。
- 兼容性：只追加新模块、新枚举值和新错误码，不修改既有公共签名。
- 许可：沿用 libhv 与现有 TLS 后端的许可；不新增分发义务。
