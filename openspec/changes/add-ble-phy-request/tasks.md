# Tasks

## 1. 公共接口与内部契约

- [x] 1.1 在 `SimpleCommKitBleCentral.h` 新增 `SimpleCommKitBlePhyCodedOption` 与
  `peripheral_Request_Phy(tx, rx, option)`；验证：公共头可被测试、示例与 Python 绑定编译引用。
- [x] 1.2 在 `IBleCentralBackend` 增加 `requestPhy`，四个平台后端与 `FakeBackend` 全部实现；
  验证：全平台编译通过，未支持平台返回 NotSupported。
  - 2026-11-30 macOS 主机契约测试与 CoreBluetooth 测试编译通过；Windows/Linux 未在本机编译。
  - 2026-11-30 Windows x64 静态与动态构建通过（MSVC 19.39、`/W4 /permissive- /EHsc /utf-8`），
    `WinrtBackend::phyInfo/requestPhy` 经 `unsupported()` 返回 NotSupported；`ctest` 3/3 通过，
    含 `FakeBackend` 的提交、参数校验与事件分发用例。

## 2. Android 实现

- [x] 2.1 `NativeBle.kt` 增加 action 10：参数校验、公共枚举与 Android 常量互转
  （1/2/4 ↔ 1/2/3）、API 26 下限、`setPreferredPhy` 调用；验证：JNI 编译通过。
- [x] 2.2 修正 `onPhyRead`/`onPhyUpdate` 的 Coded 映射（Android 3 → 公共 4），
  补充 action 9/10 的参数校验；验证：单元/契约测试与现有 2M 读取无回归。
- [x] 2.3 真机验证：请求 1M → 等待 `onPhyUpdate` → `Get_Phy` 复读确认；恢复 2M 并复读；
  记录设备、Android 版本、请求值与实际值。验证：Android 探针输出完整过程。
  - 2026-11-30 CLS-AL00 / Android 12：初始 2M，请求 1M；部分尝试控制器保持 2M，
    最终复测收到 `onPhyUpdate` tx=1M/rx=1M，复读确认 1M，恢复 2M 后再次收到
    tx=2M/rx=2M，`switch_observed=1, restored=1`。

## 3. 非 Android 后端降级

- [x] 3.1 Apple、Windows、Linux 后端实现 `requestPhy` 并报告 NotSupported；
  验证：`-Wall -Wextra -Werror` 编译与 BlueZ/CoreBluetooth 模拟测试无回归。
  - macOS 的 Apple 后端与主机测试已编译通过；Linux BlueZ 已构建且 `ble_bluez_tests` 5/5 通过。
  - 2026-11-30 Windows 已补齐：`WinrtBackend.cpp` 的 `phyInfo`/`requestPhy` 均调用 `unsupported()`，
    在 MSVC `/W4 /permissive-`（等价严格告警）下静态/动态构建与 `ctest` 3/3 通过；
    构建仅保留既有 C4819 与共享库导出相关的 C4251 告警，与 PHY 路径无关。

## 4. 绑定、测试与文档

- [x] 4.1 `SimpleCommKitPyBle` 注册 `PhyCodedOption` 与 `peripheral_request_phy`；
  验证：Python 扩展编译、方法可见、非法参数返回错误。
  - 2026-11-30 macOS Python 3.12 扩展重建通过；导入可见 `PhyCodedOption` 三个值与
    `peripheral_request_phy`。
- [x] 4.2 `FakeBackend` 记录 PHY 请求，`test_native.cpp` 覆盖提交、参数校验与能力降级；
  验证：`ctest` 全部通过。
- [x] 4.3 Android 探针增加 PHY 请求验证流程；更新 `doc/BLE_ANDROID.md`、
  `doc/BLE_BACKENDS.md`，说明 advisory 语义、API 26 下限与 Coded 映射。
  验证：真机输出与文档一致。

## 5. 集成检查

- [x] 5.1 重建 Android AAR、探针 APK，运行主机 `ctest` 与 Python 冒烟。
  - 2026-11-30 AAR/APK 构建、安装、主机 `ctest` 3/3 与 Python 3.12 导入通过。
- [x] 5.2 真机回归：确认未调用 `peripheral_Request_Phy` 时链路行为与只读观测一致；
  请求 1M/2M 后通过 `Get_Phy` 与 `onPhyUpdate` 核对实际值。
  - 2026-11-30 初始读取 2M；请求 1M 后观察到 1M，恢复 2M 后观察回 2M；
    另一台设备 AIPIN_00E9 请求 1M 被控制器忽略，链路保持 2M。

## Workflow follow-up

- 归档顺序：`native-ble-backends` → `add-ble-phy-observation` → 本变更。
- 归档前把本变更的 MODIFIED 要求与 `add-ble-phy-observation` 的基线文本对齐。
