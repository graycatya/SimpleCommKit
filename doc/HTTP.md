# HTTP 模块

`SimpleCommKitHttp` 提供 HTTP/HTTPS 客户端与服务端，基于仓库内置的 libhv，公共 API 风格
与 `SimpleCommKitTcpClient` / `SimpleCommKitTcpServer` 一致。

启用方式：

```bash
cmake -S . -B build -DENABLE_SIMPLECOMMKIT_HTTP=ON
cmake --build build --parallel
```

HTTPS 需要 TLS 后端；Linux 使用 `-DWITH_SIMPLECOMMKIT_OPENSSL=ON`，Darwin 默认使用
AppleTLS。当前实测：OpenSSL 构建下自签证书握手通过；AppleTLS 构建握手失败，macOS 上
建议同样启用 OpenSSL。

## 客户端

```cpp
#include <SimpleCommKitHttp/SimpleCommKitHttp.h>
using namespace SimpleCommKit;

SimpleCommKitHttpClient client;
client.setCallback_OnError([](ErrorCode code) {
    // 错误码可交给 SimpleCommKitErrorMap::GetErrorDescription
});

SimpleCommKitHttpResponse response;
if (client.get("https://example.com/api", response)) {
    // response.status_code / headers / body
}

client.post("https://example.com/echo", {1, 2, 3},
            "application/octet-stream", response);
```

### 重定向、代理、超时

```cpp
SimpleCommKitHttpRequest request;
request.url = "https://example.com/redirect";
request.timeout_ms = 2000;          // 后端按秒向上取整
request.max_redirects = 3;          // 0 表示不跟随
request.proxy = "http://127.0.0.1:8080";
request.headers["Authorization"] = "Bearer token";
client.request(request, response);
```

重定向规则：301/302/303 的 POST 改为 GET 并移除 body；307/308 保持方法和 body；
超过 `max_redirects` 报告 `SimpleCommKitHttpRedirectError`。

### 流式响应

```cpp
client.setCallback_OnChunk([](const std::vector<uint8_t>& data, bool last) {
    if (!data.empty()) { /* 处理分块 */ }
    if (last) { /* 结束 */ }
});
client.get("https://example.com/large", response);
// 流式模式下 response.body 为空
```

### 异步与取消

```cpp
client.setCallback_OnResponse([](const SimpleCommKitHttpResponse& response) {});
client.setCallback_OnError([](ErrorCode code) {});
client.requestAsync(request);
client.cancel();   // best-effort，关闭底层连接
```

同一实例同时只允许一个在途请求；重复调用返回 false 并报告 `SimpleCommKitHttpBusy`。

## 服务端

```cpp
SimpleCommKitHttpServer server;
server.setCallback_OnRequest([](const SimpleCommKitHttpServerRequest& request,
                                SimpleCommKitHttpServerResponse& response) {
    if (request.path == "/stream") {
        response.setHeader("Content-Type", "text/plain");
        response.write("part-1;");
        response.write("part-2");
        response.end();
    } else if (request.path == "/hello") {
        response.send(200, {{"Content-Type", "text/plain"}}, {'h', 'i'});
    } else {
        response.send(404, {}, {});
    }
});
server.start(8080);   // 0.0.0.0:8080
// ...
server.stop();
```

- 回调运行在 libhv 工作线程，不要在其中销毁 server。
- `write()` 使用 chunked 编码，首次写入自动发送状态和头部。
- `send()` 一次性返回完整响应，自动补 Content-Length（空响应使用空 chunked）。
- 启用 TLS 前调用 `enableTls()`，服务器只监听 HTTPS 端口：

```cpp
SimpleCommKitHttpTlsSetting tls;
tls.crt_file = "server.crt";
tls.key_file = "server.key";
server.enableTls(tls);
server.start(8443);
```

## 错误码

新增 `ModuleID::SimpleCommKitHttp`，错误码包括 InvalidArgument、ResolveError、
ConnectError、Timeout、Cancelled、RequestError、ResponseError、TlsError、
ServerStartError、ServerStopError、NotSupported、RedirectError 和 Busy。

### 错误码映射

- 目标或代理主机名无法解析 → `SimpleCommKitHttpResolveError`（请求前先解析连接目标）。
- 连接被拒绝、主机/网络不可达 → `SimpleCommKitHttpConnectError`；连接超时 → `Timeout`。
- HTTPS 握手或证书校验失败 → `SimpleCommKitHttpTlsError`；未编译 TLS 后端或 HTTPS 经代理时 → `NotSupported`。
- 参数、代理 URL 或 URL 格式错误 → `InvalidArgument`；重定向超限 → `RedirectError`。
- 响应解析/状态异常 → `ResponseError`；其它请求阶段失败 → `RequestError`。

## 限制

- 只支持 HTTP/1.1，不支持 HTTP/2、HTTP/3、WebSocket 升级和缓存。
- 响应头部使用 map，重复头部会被合并；需要重复头部的场景尚未支持。
- 超时由 libhv 按秒处理，毫秒参数向上取整。
- 取消通过关闭底层连接实现，DNS/TLS 握手阶段可能延迟感知。
- 代理实现基于 libhv：请求主机恰为 `127.0.0.1` 或 `localhost` 时 libhv 强制直连（本机回环联调可用
  `localhost.` 等别名绕过）；HTTPS 目标不支持经代理转发（libhv 内置客户端不实现 CONNECT），
  传入 `proxy` 的 HTTPS 请求返回 `NotSupported`，不会降级为明文发送。
- 未实现 multipart 构造、cookie jar、自动认证和压缩。
- libhv 的 CMake 会把 TLS 配置写入源码树 `3rdparty/libhv/hconfig.h`。切换
  `WITH_SIMPLECOMMKIT_OPENSSL` 后必须先在目标构建目录重新运行一次 CMake 配置，否则会因
  hconfig.h 与缓存不一致出现 `openssl/ssl.h` 找不到或反向的链接错误。

## Windows 验证（2026-12-01）

环境：Windows 10.0.26300 x64、MSVC 19.39.33519、Windows SDK 10.0.26100.0、CMake 3.27.7、
Visual Studio 17 2022 生成器、x64 Release。

- 首次构建失败于 `src/SimpleCommKitHttpCommon_p.h` 的 `std::max`：libhv 在 Windows 引入
  `<windows.h>`，其 `max` 宏导致 C2589/C2059/C2062。修复为在包含 libhv 头之前定义 `NOMINMAX`。
- `build/win64-http`（仅启用 HTTP，关闭 BLE/TCP/UDP/WebSocket/MQTT）：`hv_static.lib`、`hv.dll`、
  `SimpleCommKitHttp.lib`、`tests/http` 与示例全部构建通过；`ctest` 1/1 通过（1.6 s）。
- 示例回环运行退出码 0：`GET /hello` 返回 `200 hello`；`POST /echo` 回显 `payload`；
  `/redirect` 跟随到 `/hello` 且 `final_url` 正确；chunked `/stream` 依次收到 `chunk-1/2/3`
  且 `last=true` 只出现一次、`response.body` 为空；`timeout_ms=500` 的 `/slow` 按预期超时并通过
  错误回调报告 `SimpleCommKitHttpTimeout`；异步请求收到 200；`server.stop()` 正常。
- `build/win64-http-py`：`_SimpleCommKitPyHttp.cp312-win_amd64.pyd` 构建通过；回环冒烟覆盖
  GET/POST/chunked（最后一帧为空且 `last=true` 仅一次）/404，全部通过。
- HTTPS（OpenSSL 3.0.12，Qt `OpenSSLv3/Win_x64`）：`build/win64-http-tls` 以
  `-DWITH_SIMPLECOMMKIT_OPENSSL=ON` 构建，测试与 PyHttp 通过。PyHttp 以自签证书起 HTTPS 服务，
  客户端默认配置返回 `200 secure`；`enable_tls(True)` 会拒绝该自签证书并报 `SimpleCommKitHttpTlsError`。
- 共享库：`build/win64-http-shared` 使用 `SIMPLECOMMKIT_BUILD_SHARED_LIBS=ON` 构建出
  `SimpleCommKitHttp.dll`、`SimpleCommKitUtil.dll`、`hv.dll`，测试与示例同在 `bin/Release`，
  无需修改 `PATH`，`ctest` 1/1 通过且示例退出码 0。
- 代理：用本地最小 HTTP 代理（`build/win64-http-py/proxy_smoke.py`）验证真实转发，
  `request.proxy` 命中代理 1 次并返回预期响应。由于 libhv 对 `127.0.0.1`/`localhost` 强制直连，
  联调使用 `localhost.` 作为目标主机。HTTPS + 代理在 TLS 构建下返回 `NotSupported` 且不会连接代理
  （`build/win64-http-tls/connect_proxy_smoke.py`），避免请求以明文发往代理。
- 错误映射：连接拒绝 → `ConnectError`、未知域名 → `ResolveError`、自签证书校验失败 → `TlsError`，
  由 C++ `tests/http`（含 TLS 用例）与 PyHttp 冒烟共同覆盖。
- 未验证：最低 Windows 10 2004、Linux 完整构建以及 libhv 分发许可核验。
