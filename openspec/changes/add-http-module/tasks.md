# Tasks

## 1. 公共接口与构建

- [x] 1.1 新增 `SimpleCommKitHttp.h`：请求/响应结构、客户端、服务端、响应写入器与 TLS 配置；
  验证：示例、测试和 Python 绑定均编译通过。
- [x] 1.2 新增 `ModuleID::SimpleCommKitHttp` 与 HTTP 错误码及描述；验证：旧错误码值不变，
  新增错误码描述非 Unknown。
- [x] 1.3 根 CMake 增加 `ENABLE_SIMPLECOMMKIT_HTTP`、`SIMPLECOMMKIT_HTTP_TESTS`，注册模块、
  Python 与示例映射；验证：关闭 HTTP 时构建不包含 HTTP 目标。

## 2. 客户端

- [x] 2.1 实现同步 `request/get/post`，映射方法、URL、头部、body 与响应；
  验证：本机 HTTP 测试 GET/POST 通过。
- [x] 2.2 实现 TLS、代理、代理排除、超时；验证：HTTPS 请求与不可达代理错误映射。
  - 2026-12-01 自签证书 HTTPS 在 OpenSSL 构建下握手、证书校验与请求通过；Windows 亦通过；
  - 非法代理参数返回 InvalidArgument；2026-12-01 Windows 用本地最小代理完成真实 HTTP 转发验证；
  - 2026-12-01 错误映射细分：请求前解析连接目标，解析失败 ResolveError、连接拒绝 ConnectError、
    连接超时 Timeout、握手/证书校验 TlsError；C++ `tests/http` 与 PyHttp 冒烟均验证。
  - 代理排除沿用 libhv 对 `127.0.0.1`/`localhost` 的直连行为，已记录；
    HTTPS 经代理因 libhv 无 CONNECT 支持而显式返回 NotSupported，并由 C++/PyHttp 验证不会连接代理。
- [x] 2.3 实现有限次重定向与相对 Location 解析；验证：302 跟随、循环超过上限报
  RedirectError，`follow_redirects=false` 返回原始 302。
- [x] 2.4 实现 `OnChunk` 流式接收与分块传输；验证：分块响应逐块到达，`last=true` 只出现一次，
  流式模式 `response.body` 为空。
- [x] 2.5 实现异步请求、`cancel()` 与生命周期清理；验证：异步响应回调、取消后回调 Cancelled，
  析构不悬挂。

## 3. 服务端

- [x] 3.1 实现 `start/stop/isRunning` 与统一请求回调；验证：本机 GET/POST、302 与 404 通过。
- [x] 3.2 实现状态码、头部、分块流式写入与结束；验证：分块响应可被客户端逐块接收。
- [x] 3.3 实现 TLS 监听；验证：OpenSSL 构建下自签证书 HTTPS 请求成功；
  macOS AppleTLS 构建握手失败（-2），文档建议 macOS 也启用 OpenSSL。

## 4. Python、示例与测试

- [x] 4.1 新增 `SimpleCommKitPyHttp` 绑定；验证：Python 3.12 导入、GET/POST/流式回调、
  同进程服务端回调通过。
- [x] 4.2 新增 C++ 示例（服务端 + 客户端，含流式、重定向、超时、异步）；
  验证：示例完整运行并正常停止。
- [x] 4.3 新增 `tests/http` 集成测试并接入 ctest；验证：GET/POST/分块/重定向/循环/超时/
  取消/非法参数全部通过。

## 5. 文档与验收

- [x] 5.1 更新 README、BUILD、模块列表与 `doc/HTTP.md`；验证：文档与 CMake 选项一致。
- [x] 5.2 构建 HTTP 模块、示例、Python 与测试；记录 TLS 条件。
  - 2026-12-01 HTTP-only 构建 ctest 1/1；示例与 Python 绑定分别构建并运行；
    OpenSSL TLS 测试通过，AppleTLS 握手失败已记录。
  - 2026-12-01 Windows x64 构建、ctest 1/1、示例与 PyHttp 回环验证通过，详见 doc/HTTP.md；
    Linux 构建仍未执行；Windows TLS/代理已完成（见第 6 节）。

## 6. Windows 验证（2026-12-01）

- [x] 修复 Windows 编译错误：libhv 引入的 `<windows.h>` 定义 `max` 宏，与
  `SimpleCommKitHttpCommon_p.h` 的 `std::max` 冲突（C2589/C2059/C2062）；在包含 libhv 头前定义 `NOMINMAX`。
- [x] HTTP + 测试 + 示例构建通过，`ctest` 1/1；示例 GET/POST/重定向/chunked/超时/异步/stop 全部符合预期。
- [x] `_SimpleCommKitPyHttp` Windows 扩展构建通过，回环冒烟 GET/POST/chunked/404 通过。
- [x] Windows HTTPS：OpenSSL 3.0.12 构建，自签证书 PyHttp 回环 200；`verify_peer=True` 正确拒绝自签证书。
- [x] Windows 共享库构建：`SimpleCommKitHttp.dll`/`SimpleCommKitUtil.dll` 与测试、示例同目录，`ctest` 1/1 且示例正常。
- [x] Windows 真实代理：本地最小 HTTP 代理验证 `request.proxy` 实际转发；记录 libhv 对 127.0.0.1/localhost 的直连旁路。
- [x] 连接/TLS 错误细分：`ResolveError`/`ConnectError`/`Timeout`/`TlsError` 已实现并由 C++ 与 PyHttp 测试覆盖。
- [x] HTTPS + 代理：显式返回 `NotSupported`，C++ 测试与 PyHttp 冒烟确认不会连接代理或以明文降级。
- [ ] 最低 Windows 10 2004、Linux 完整构建及 libhv 许可核验。
