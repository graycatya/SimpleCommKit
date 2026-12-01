# Tasks

## 当前进度快照（2026-11-09）

- Linux、Windows、macOS、Android、iOS 均已接入原生后端；SimpleBLE 的有效构建/下载/链接路径已于 9272a1a 移除。
- macOS、Android 12、iOS 18.7.9 已有 IM948 真机会话证据；iOS 新增 UIKit App、构建脚本、静态/动态库及两种模拟器架构构建。
- iOS 两轮 AE10 读取、AE05 配置/退订、48 个传感器包和原参数恢复通过，详情见 doc/BLE_IOS.md。
- 各主任务包含最低系统、真实故障、其它消费者和发布许可验收，不能因基础会话通过就整项勾选。
- 下方按日期保留实施历史，其中旧的“未实施”“SimpleBLE 保留”由本快照及平台文档更新。
- 2026-11-30 Windows 补齐静态/动态/关闭 BLE 构建与 IM948 两轮数据会话验证，详见文末 Windows 验证记录；权限/无线电/多适配器/服务变化等故障项仍未验收。
- 2026-12-01 完成 2.4、1.1、7.1，并汇总跨平台构建/消费者/真机证据矩阵；4.x/5.x/6.x、1.2/1.3、
  7.3/7.4 仍缺硬件故障、AI 消费者与分发许可证据。

## Android IM948 统一测试（2026-11-07）

- [x] Kotlin BluetoothGatt 串行连接/发现、特征与描述符读写、CCCD 订阅退订、MTU 协商。
- [x] C++ Operation deadline/取消桥接、连接代次隔离、失败关闭 GATT、服务变化处理。
- [x] 测试 App 复用原 Im948ReadProbe.hpp 的 testIm948()，显式 device_address 启用。
- [x] Android 12 真机两轮 AE10 Read、AE05 订阅退订、IM948 命令/通知、原参数恢复和重连通过。
- [ ] 实际 Write Request/Indicate 数据、故障/压力、其它版本及最低 API 的真机验收。

6.2/6.3 已有实现和真机证据，主任务仍保留剩余验收项；详见 doc/BLE_ANDROID.md。

## Android Kotlin 扫描阶段（2026-11-07）

- [x] Kotlin/JNI 初始化、适配器、扫描、权限映射、epoch/handle 回调隔离。
- [x] NDK 25.1 / API 23 两个 ABI 共享库、Kotlin 2.3.10 AAR 和 JNI 签名校验。
- [x] Android 12 真机：两轮扫描发现 IM948，停止后事件检查和 20 次创建/销毁通过。
- [x] 修复首次选择适配器前的扫描状态检查；3 项主机回归通过。
- [ ] 权限拒绝/撤销、蓝牙切换、BluetoothGatt 连接/读写/订阅、IM948 完整会话。

6.1–6.3 主项保持未完成，接入与真机证据见 doc/BLE_ANDROID.md。

## 实施记录（2026-11-05）

当前完成公共基础层与 Linux 实验路径；通过 `SIMPLECOMMKIT_BLE_NATIVE=ON` 选择。
原有 SimpleBLE 路径仍保留，不构成最终迁移交付。基于当前 Linux 开发环境，平台实现顺序
调整为 Linux 优先；Windows 已实施 3.1（进展见文末）；macOS 已接入实验后端（见文末），iOS、Android 仍待实现及对应工具链/硬件验证。

- 已建立 doc/BLE_BACKENDS.md 和 doc/BLE_DEPENDENCIES.md，记录逐方法 Linux 行为、其它平台未实现状态和 libdbus 1.16.2 本机许可原文。
- 已完成 Linux 静态/动态库、原 C++ 示例与 Python 扩展编译；假后端和独立模拟 BlueZ 总线集成测试通过。
- 已修复 Python 回调持有、后台释放及等待/销毁时的 GIL 边界；Python 模拟会话通过。
- BLE 关闭或原生路径启用时均不会进入 SimpleBLE 下载路径；关闭 BLE 的最小构建通过。
- 1.1–1.3、2.4、4.1–4.3、7.x 仍有跨平台、消费者、真实服务故障或硬件验收项，保持未完成。具体范围见能力文档。

## 1. 接口与依赖基线

- [x] 1.1 建立 doc/BLE_BACKENDS.md，逐项核对公共头文件，记录所有方法的平台支持、限制与错误行为。
  - 2026-12-01 新增「公共方法 × 平台能力矩阵」，按方法组覆盖 Windows/Linux/macOS/iOS/Android 的支持状态；
    各平台的限制与错误行为引用对应章节。同步修正“仅 Linux 工厂”“iOS/Android 尚未原生实现”等过时描述。
- [ ] 1.2 固定各平台最低系统/工具链及依赖版本，建立 doc/BLE_DEPENDENCIES.md；逐项核对许可原文、授权选择、修改和 notices，包含 libdbus。
- [ ] 1.3 建立现有公共接口编译基线，验证 C++ 示例、Python 绑定及两类 BLE AI 消费者并记录环境。
  - 2026-11-30 Windows 已完成 C++ 示例、Python 绑定与两类 BLE AI 消费者构建/冒烟；Linux/macOS/Android 消费者环境仍未汇总。
  - 2026-12-01 证据已汇总到 doc/BLE_BACKENDS.md「跨平台构建与消费者证据」；Linux/macOS 的 BLE AI
    消费者与 Android/iOS 的 Python/AI 仍无证据，因此保留未勾选。

## 2. 内部统一后端

- [x] 2.1 实现后端契约、值类型、能力表、平台工厂和假后端；验证公共头文件不暴露后端类型。
- [x] 2.2 增加错误码和描述，测试旧码值保持及不支持、权限、超时、取消、无效参数、歧义和重入映射。
- [x] 2.3 实现调度、deadline、取消、连接代次及锁外回调；假后端测试迟到事件、重入、操作中及回调中销毁。
- [x] 2.4 改造 PImpl 和公共方法实现，测试扫描去重、身份、GATT 数据及断连缓存失效，更新内部架构说明。
  - 2026-12-01 核对公共头仅暴露值类型与 PImpl；新增 `ble_public_header_tests` 固定
    `sizeof == sizeof(void*)` 且不可拷贝/移动，防止实现细节回流公共头。
  - 扩展 `tests/ble`：扫描去重与 `Found`/`Updated` 区分、同地址不同地址类型身份、名称歧义与按名称选择、
    读写 Request/Command/描述符载荷、Notify/Indicate 分发与退订、断连清空订阅以及每次重新查询服务。
  - 内部架构（执行器、代次、扫描与订阅缓存、关闭顺序、回调重入）写入 doc/BLE_BACKENDS.md。

## 3. Windows

- [ ] 3.1 实现 WinRT 枚举、扫描、权限与设备身份；编译并真机验证扫描、拒绝授权及蓝牙关闭错误。
- [ ] 3.2 实现连接、GATT、订阅及配对相关能力；真机验证完整会话、取消订阅、断连和超时。
- [ ] 3.3 接入 CMake 与系统链接项，补齐平台能力/权限/许可说明；验证静态、动态及消费者构建。

## 4. Linux

- [ ] 4.1 实现 BlueZ D-Bus 对象枚举、扫描和状态同步；编译并验证对象移除及总线不可用错误。
- [ ] 4.2 实现连接、GATT、电源及配对映射；真机验证完整会话、多适配器、权限和服务重启。
- [ ] 4.3 接入依赖检测并补齐构建/能力/许可文档；验证静态、动态消费者及关闭 BLE 不要求 D-Bus。

## 5. macOS / iOS

- [ ] 5.1 实现 CoreBluetooth Objective-C++ 身份、扫描和权限状态；分别编译两平台并验证无 MAC 身份与权限拒绝。
- [ ] 5.2 实现连接、发现、GATT 和订阅；两平台真机验证完整会话、断连、回调销毁与不支持错误。
- [ ] 5.3 接入 OBJCXX 和 frameworks，补齐隐私、权限、能力与许可说明；验证两平台 C++ 消费者链接和应用打包。

## 6. Android

- [ ] 6.1 实现 Java/JNI 初始化、Context 生命周期和扫描；验证最低版本编译、打包、JNI 释放及权限错误。
- [ ] 6.2 实现 BluetoothGatt 串行队列、连接、发现、读写与订阅；真机验证完整会话、蓝牙切换、迟到事件及反复销毁。
- [ ] 6.3 接入 NDK/CMake 与 Java 打包，补齐初始化入口、权限、混淆及许可文档；验证目标 ABI 构建与应用启动。

## 7. 迁移与集成

- [x] 7.1 移除根和模块 CMake、下载脚本及补丁中的 SimpleBLE；检索并用干净构建确认无有效下载、编译及链接路径。
  - 2026-12-01 `git ls-files` 与全仓跟踪文件检索无 simpleble/SimpleBLE 路径或引用；
  - 全新 `build/clean-ble`（BLE+示例+测试）与 `build/clean-noble`（全关）的配置日志和生成的
    vcxproj/sln/cmake 文件均无 simpleble 引用；两者构建通过，`clean-ble` CTest 4/4；
  - 本机 `3rdparty/simpleble` 是 gitignore 的旧缓存，不参与配置、编译或链接。
- [x] 7.2 更新 README、BUILD、AI_DEPLOY、BLE AI README/技能参考与示例说明；检索核对架构图和依赖说明。
  - 2026-11-30 检索 README/README_CN/BUILD/AI_DEPLOY/SimpleCommKitAi 及示例说明，确认无 SimpleBLE 依赖残留；
  - README 与 README_CN 的 ASCII 架构图和 Mermaid 依赖图移除 simpleble，改为平台原生 BLE；
  - BUILD.md 的 Windows 段补充 BLE 前置（SDK 19041+、windowsapp.lib、manifest 权限）与共享库输出布局。
- [ ] 7.3 全平台构建 BLE、示例、Python 与 AI 消费者；记录实际结果及不可执行环境，修复兼容问题。
  - 2026-11-30 Windows 侧 BLE、示例、Python 绑定与两类 AI 消费者构建/冒烟通过，Python wheel 与 editable 安装已补齐；其它平台待记录。
  - 2026-12-01 跨平台结果与“不支持/未验证”环境已汇总到 doc/BLE_BACKENDS.md；Linux/macOS 的 AI
    消费者、iOS/Android 的 Python/AI 仍未执行，保留未勾选。
- [ ] 7.4 完成跨后端验收和 BLE 关闭回归，核验 notices、清单及产物；逐平台记录硬件证据，未验证项明确标注。
  - 2026-12-01 跨平台构建/消费者/真机证据与 notices、产物清单已写入 doc/BLE_BACKENDS.md；
    BLE 关闭回归（`build/win64-noble`、`build/clean-noble`）通过。
  - 权限/无线电/服务变化等硬件故障、最低系统与 SDK 分发许可仍未完成，保留未勾选。


## Windows 3.1 实施进展（2026-11-05）

- [x] WinRT LE 枚举、默认适配器选择、扫描、权限错误映射、地址类型身份及回调撤销。
- [x] MSVC 19.39 / SDK 22621 x64 Debug 静态库、C++ 示例构建；公共契约和 Windows 专项 CTest。
- [x] 沙箱外真机：1 个 LE 适配器，两次三轮扫描通过；开始/停止事件、重复停止及迟到事件检查通过。
- [ ] 真机拒绝授权、蓝牙关闭错误验收；多适配器限制验收。

3.1 主项保持未勾选，因为硬件错误场景尚未全部验证。连接和 GATT 的后续实现进展见下文 3.2。

## Windows 3.2 实施进展（2026-11-05）

- [x] WinRT 连接/断连、连接状态与回调、服务/特征/描述符发现、MTU、配对状态/解除配对和已配对/已连接枚举实现。
- [x] 特征/描述符读写、Write Request/Command、Notify/Indicate/取消订阅实现；连接代次、服务变化、订阅版本及取消/deadline 清理。
- [x] MSVC x64 静态库和原 C++ 示例构建；公共契约、Windows 错误映射/UUID/前置条件测试通过。
- [x] UAF028 真机两次探针，每次两轮连接/发现/标准属性和 CCCD 读取、Notify/Indicate 配置/取消、断连重连通过，MTU 512。
- [ ] 非空读写业务载荷、实际通知/指示载荷、解除配对及权限/离线/真实超时/服务变化/操作中销毁故障验收。

3.2 主项保留未勾选：实现已接入，但上述完整硬件验收仍未完成。具体边界和原始结果见 doc/BLE_BACKENDS.md。

## Windows 平台验证记录（2026-11-30）

环境：Windows 10.0.26300 x64、MSVC 19.39.33519、SDK 10.0.26100.0、CMake 3.27.7、VS 2022 x64；1 个 LE 适配器。

- [x] 静态构建 `build/win64`：BLE 库、C++ 示例、4 个 CTest 在 Debug/Release 均通过（新增公共头契约测试）。
- [x] 关闭 BLE 的 `build/win64-noble` 只生成 SimpleCommKitUtil，无 BLE/WinRT/windowsapp 引用与第三方下载。
- [x] 修复共享库构建缺陷：SimpleCommKitUtil 未定义 SIMPLECOMMKIT_SHARED 导致无导出符号/无导入库、SimpleCommKitBle LNK1181；修复后 DLL、示例与 CTest 通过，示例在 PATH 含 DLL 时可扫描。
- [x] Windows 共享构建统一运行库输出到 `bin/<Config>`，示例/测试无需修改 PATH 即可运行；静态构建布局与第三方子项目输出不变。
- [x] 消除 canonicalUuid 的 C4244；C4819/C4251 告警保留并已记录。
- [x] 真机扫描：1 个 LE 适配器，三轮 3/3/4 设备，开始/停止、重复停止幂等及无迟到事件通过。
- [x] 真机连接：IM948-V3.05 两轮连接/重连，MTU 512，5 个服务，读取 2a00/2a19，CCCD 读取，Notify/Indicate 配置与取消，30 个通知载荷。
- [x] IM948 统一两轮测试：AE10 Read 4 字节、AE05 订阅退订、AE01 17 字节 Write Command、25 字节 Notify 传感器帧、原参数读回一致、两次断连重连，退出码 0。
- [x] Python 绑定 `build/win64-py`：pybind11 3.0.4 + CPython 3.12.2 构建 `_SimpleCommKitPyBle.cp312-win_amd64.pyd`，导入、适配器、4 秒扫描 7 设备、20 次构造/销毁、连接 IM948（MTU 512/5 服务/断连）通过；CTest 3/3。
- [x] C++ Fastmcpp 消费者 `build/win64-ai`：构建 `simplecommkitaible-fastmcpp.exe`，stdio MCP `initialize`/`tools/list`（16 工具）/`tools/call bluetooth_enabled` 通过。
- [x] Python AI 版 `SimpleCommKitAiBle`：stdio MCP 16 工具与 `bluetooth_enabled` 通过；HTTP `/` 与 `/adapters` 返回本机适配器。
- [x] Python 包打包路径：新增 `setup.py` 的 `build_ext` 调 CMake 构建扩展；`pip wheel` 产出含 `.pyd` 的 wheel，干净 venv 安装导入通过；`pip install -e` 验证通过。修正 `pyproject.toml` 越界读取 `../../VERSION`，移除未使用的 scikit-build，旧 `.pyd` 遮蔽问题已定位并清理。
- [ ] 权限拒绝/撤销、蓝牙关闭及多适配器真机场景（本机仅 1 个适配器，未切换无线电与隐私策略）。
- [ ] Write Request 业务载荷（AE10 写协议未确认）、Indicate 实际载荷（需设备触发）。
- [ ] 设备离线/真实超时、连接或发现中销毁/取消、服务变化、解除配对。
- [ ] 最低 Windows 10 2004 实机与 Windows SDK/C++/WinRT 分发许可核验；共享库部署布局未固定。

Windows 数据通路、消费者与 Python 打包证据已补充；故障与许可范围未完成，3.1–3.3 主项继续保持未勾选。
1.3/7.3 的 Windows 部分已完成，其它平台消费者仍未汇总。原始日志与命令见 doc/BLE_BACKENDS.md。


## macOS 实施进展（2026-11-06）

- [x] 5.1 代码：Objective-C++ ARC CoreBluetooth 后端、逻辑适配器、UUID 无 MAC 身份、扫描去重、每轮扫描 delegate 撤销及权限状态映射。
- [x] 5.2 代码：连接/断连、主服务/特征/描述符发现、二进制读写、Notify / Indicate / 取消订阅、能力检查、deadline / 取消、服务变化和旧事件域清理。
- [x] 5.3 macOS 构建接入：仅 Darwin 启用 OBJCXX，PRIVATE 链接系统 frameworks；命令行示例及扫描探针嵌入隐私用途描述。
- [x] 本机 arm64 静态/动态库、原 C++ 示例、Python 3.12 扩展编译；公共契约及 Objective-C 模拟 delegate 会话测试；Python 导入/构造销毁；BLE 关闭最小构建。
- [ ] 成功真机扫描/连接/GATT/通知与故障验收：沙箱内探针 NotSupported，沙箱外 PermissionDenied，尚未完成成功数据会话。
- [ ] Intel / 最低 OS、两类 AI 消费者、真实 Python 会话、应用签名打包及 SDK 分发条款核验。
- [ ] iOS 原生接入与工具链/真机验证。

5.1–5.3 的主项包含 macOS 与 iOS，以及硬件与打包验收，因此保持未勾选。详细平台限制及实际证据见 doc/BLE_BACKENDS.md。


### macOS 扫描反馈与字段调整（2026-11-06）

- [x] 用户提供真机扫描日志：38 个设备、更新回调和停止扫描成功（连接/GATT 尚未提供证据）。
- [x] 按用户要求 Identifier 显示设备名称，Address 使用平台 UUID 虚拟地址，类型 UNSPECIFIED；同名/无名称设备按 UUID 区分，保留本轮已知名称。
- [x] 补充后端字段/名称保留测试，以及公共层同名设备按虚拟地址选择和名称歧义回归测试。
- [ ] iOS 后端尚未实施；后续沿用相同名称/虚拟地址字段约定。


### IM948-V3.05 macOS 真机会话（2026-11-06）

- [x] 原 C++ 示例通过 25 秒扫描选择目标，两次连接、4 个服务发现、AE01 Write Command / AE02 Notify 会话。
- [x] 保持连接和状态查询回复，23 个完整传感器通知包，解析加速度、角速度和欧拉角。
- [x] 临时功能订阅 0x0046，其他参数原样；测试结束恢复原标识 0，并读回确认原参数字节完全一致；正常退订和断连。
- [x] 日志及范围追加至 doc/BLE_BACKENDS.md；静态/动态示例重建，公共契约和 macOS 模拟测试通过。
- [ ] 标准 GATT Read / Write Request、Indicate、描述符写入及真实故障/压力场景仍需单独验收；iOS 尚未接入。


## iOS 实施与验收（2026-11-09）

- [x] CMake iOS 15+ 原生分支复用 CoreBluetooth；Apple 编译选项修复，关闭 BLE 不引入蓝牙框架。
- [x] 前台 UIKit App：扫描/选择、权限用途声明、统一 IM948 两轮测试、日志、停止/进入后台后的有限清理。
- [x] 真机 arm64 静态/动态库、模拟器 arm64 App 与 x86_64 库构建；签名并安装到 iPhone XR。
- [x] iOS 18.6 模拟器启动与界面、NotSupported 错误展示检查；macOS/公共契约/Android 模拟测试 3 项回归。
- [x] iPhone XR / iOS 18.7.9：两轮 AE10 4 字节 Read、AE05 配置/退订、48 个传感器包、两次原参数恢复及重连通过。
- [ ] 实际 Write Request / Indicate 载荷、描述符写入、权限拒绝/撤销、电源/离线/真实超时、前后台和销毁故障、最低 iOS / 压力验收。
- [ ] 生产打包与 SDK 分发条款核验。

5.1–5.3 已有两平台实现和会话证据，因上述故障、最低系统与生产交付范围，主项保持未整体验收。
