# Design

## Context

- 仓库已经内置 libhv，并提供 `hv::HttpClient`、`hv::HttpServer`、`HttpMessage`、
  `HttpResponseWriter`、`hssl` 等接口；TCP/UDP/WebSocket 模块已经用它构建。
- `hv::HttpClient` 的 `HttpResponse::http_cb` 会在 HTTP/1.1 的 body 与 chunk 数据到达时
  回调，可用于流式接收；`HttpResponseWriter` 支持 chunked 流式发送。
- `http_client_send` 自带重定向递归，但没有次数上限，也无法区分相对/绝对 Location；
  本模块关闭内置重定向并自行实现有限次跳转。
- libhv 的超时单位为秒；取消通过关闭底层连接实现，属于 best-effort。
- 公共 TLS 配置沿用 TCP 模块的字段（证书、私钥、CA、校验开关），但 HTTP 模块单独定义
  `SimpleCommKitHttpTlsSetting`，避免模块间头文件耦合。

## Goals / Non-Goals

**Goals:**

- 提供与 TCP 模块风格一致的同步/异步客户端和服务器 API。
- 支持 HTTPS、重定向、代理、超时、取消和分块流式响应。
- 失败通过统一错误码回调报告，阻塞接口返回 false。
- Python 绑定和示例覆盖主要路径。

**Non-Goals:**

- 不实现 HTTP/2、HTTP/3、WebSocket 升级或 HTTP 缓存。
- 不实现自动重试、连接池复用或 DNS 轮询。
- 不实现 multipart 构造、cookie jar、认证流程或压缩。
- 不承诺微秒级超时精度；libhv 秒级超时作为上限。
- 不承诺取消立即中断 TLS 握手或 DNS 解析。

## Decisions

### 1. 客户端 API 沿用 TCP 风格

```cpp
class SimpleCommKitHttpClient {
    bool request(const SimpleCommKitHttpRequest&, SimpleCommKitHttpResponse&);
    bool get(const std::string& url, SimpleCommKitHttpResponse&);
    bool post(const std::string& url, const std::vector<uint8_t>&,
              const std::string& content_type, SimpleCommKitHttpResponse&);
    bool requestAsync(const SimpleCommKitHttpRequest&);
    void cancel();
    bool isBusy() const;
    void close();
    void setTls(const SimpleCommKitHttpTlsSetting&);
    void setDefaultProxy(const std::string& proxy);
    void setCallback_OnResponse(std::function<void(const SimpleCommKitHttpResponse&)>);
    void setCallback_OnChunk(std::function<void(const std::vector<uint8_t>&, bool last)>);
    void setCallback_OnError(std::function<void(ErrorCode)>);
};
```

同步 `request` 返回是否成功；异步通过 `OnResponse`/`OnError` 回调。同一实例同时只允许
一个在途请求；重复调用返回 false。

### 2. 流式响应由 `OnChunk` 决定

- 注册 `OnChunk` 时，body 数据按到达块回调，最后一个回调 `last=true`，不再累积到
  `response.body`，避免大响应占内存。
- 未注册时，body 累积到 `response.body`。
- `OnResponse` 在请求结束后调用，包含状态码、头部和空 body（流式模式）。

### 3. 重定向由模块实现

关闭 libhv 内置重定向，循环最多 `max_redirects` 次：

- 解析绝对/协议相对/根相对/路径相对 Location。
- 303 与 301/302 的 POST 改为 GET 并移除 body 相关头部；307/308 保持方法。
- 超过上限报告 RedirectError。

### 4. 代理与 TLS

- `proxy` 支持 `http://host:port` 与 `https://host:port`；按目标协议调用
  `setHttpProxy`/`setHttpsProxy`。
- TLS 通过 `hssl_ctx_new` 创建客户端上下文；没有 SSL 后端时返回 NotSupported。
- 服务端启用 TLS 时只监听 HTTPS 端口（libhv 的 `https_port`），不额外开明文端口。

### 5. 超时与取消

- 请求的 `timeout_ms` 向上取整为秒传给 libhv，最小 1 秒。
- 异步请求运行在独立线程；`cancel()` 设置取消标记并关闭底层 client，等待线程退出。
- 同步请求不支持中途取消，避免在调用线程内关闭正在使用的句柄。

### 6. 服务端

- 使用 `hv::HttpService::processor` 接管全部路径，用户回调接收方法、路径、查询、
  头部、body 和远端地址。
- 用户通过 `SimpleCommKitHttpServerResponse` 写状态、头部、分块数据和结束；首次写入
  自动发送头部，未设置 Content-Length 时使用 chunked。
- `start(port, host)` 启动异步监听；`stop()` 幂等；启用 TLS 时使用同一端口作为 HTTPS。
- 回调在 libhv 工作线程执行，用户不得在回调内销毁 server。

### 7. 错误码

新增 `ModuleID::SimpleCommKitHttp = 8` 与模块错误码（InvalidArgument、ResolveError、
ConnectError、Timeout、Cancelled、RequestError、ResponseError、TlsError、
ServerStartError、ServerStopError、NotSupported、RedirectError、Busy）。只追加，不改旧值。

## Risks / Trade-offs

- libhv 秒级超时精度不足，毫秒参数会被向上取整；文档明确说明。
- 取消依赖关闭 socket，DNS/TLS 握手阶段可能延迟感知。
- 服务端回调在 IO/工作线程，长时间阻塞会占用工作线程；流式接口鼓励分块写出。
- TLS 是否可用取决于构建选项和系统后端；运行时以 NotSupported 明确失败。
