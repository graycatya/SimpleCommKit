#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <system_error>

#include <SimpleCommKitExport.h>

namespace SimpleCommKit {

// Define the base type for error codes
using ErrorCode = uint32_t;

// Module domain (8 bits)
enum class ModuleID : uint8_t {
    SimpleCommKitBle = 0,         // Bluetooth module
    SimpleCommKitSerialPort = 1,  // Serial Port module
    SimpleCommKitHid = 2,         // HID module
    SimpleCommKitUsb = 3,         // USB module
    SimpleCommKitTcp = 4,         // TCP module
    SimpleCommKitUdp = 5,         // UDP module
    SimpleCommKitWebSocket = 6,   // WebSocket module
    SimpleCommKitMqtt = 7,         // MQTT module
    SimpleCommKitHttp = 8,         // HTTP module
    SimpleCommKitMaxModule = 0xFF
};

// Error type domain (8 bits)
enum class ErrorType : uint8_t {
    SimpleCommKitSuccess = 0,  // Operation succeeded
    SimpleCommKitError = 1,
    SimpleCommKitMaxType       = 0xFF
};

// Macro to construct error code (concatenate each field)
#define MAKE_ERROR_CODE(module, type, sub_type, code) \
    (static_cast<ErrorCode>( \
        (static_cast<uint32_t>(module) << 24) | \
        (static_cast<uint32_t>(type) << 16) | \
        (static_cast<uint32_t>(sub_type) << 8) | \
        static_cast<uint32_t>(code) \
    ))

// Specific error code definitions (classified by module)
namespace ErrorCodes {
    // SimpleCommKitBle module error codes
    constexpr ErrorCode SimpleCommKitBleSuccess = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitBleGetAdaptersError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitBleSetAdapterError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitBleCurrentAdapterNotSet = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitBleAdapterScanStartError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitBleAdapterScanStopError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitBleAdapterSetScanTimeoutError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitBleAdapterScanGetResultsError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitBleAdapterGetPairedPeripheralsError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitBleAdapterGetConnectedPeripheralsError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 9);
    constexpr ErrorCode SimpleCommKitBleCurrentPeripheralSetError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 10);
    constexpr ErrorCode SimpleCommKitBleCurrentPeripheralNotSet = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 11);
    constexpr ErrorCode SimpleCommKitBleCurrentPeripheralSubIndicateError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 12);
    constexpr ErrorCode SimpleCommKitBleCurrentPeripheralSubNotifyError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 13);
    constexpr ErrorCode SimpleCommKitBleCurrentPeripheralUnSubScribeError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 14);

    // Native BLE failures: append only; values 0..14 remain unchanged.
    constexpr ErrorCode SimpleCommKitBleNotSupported = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 15);
    constexpr ErrorCode SimpleCommKitBlePermissionDenied = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 16);
    constexpr ErrorCode SimpleCommKitBleTimeout = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 17);
    constexpr ErrorCode SimpleCommKitBleInvalidArgument = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 18);
    constexpr ErrorCode SimpleCommKitBleCancelled = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 19);
    constexpr ErrorCode SimpleCommKitBleReentrantOperation = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 20);
    constexpr ErrorCode SimpleCommKitBleGattError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 21);
    constexpr ErrorCode SimpleCommKitBleAmbiguousIdentity = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 22);
    constexpr ErrorCode SimpleCommKitBleBackendUnavailable = MAKE_ERROR_CODE(ModuleID::SimpleCommKitBle, ErrorType::SimpleCommKitError, 0, 23);

    // SimpleCommKitSerialPort module error codes
    constexpr ErrorCode SimpleCommKitSerialPortSuccess = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitSerialPortInitError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitSerialPortOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitSerialPortCloseError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitSerialPortNotOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitSerialPortReadError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitSerialPortWriteError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitSerialPortHotPlugError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitSerialPortFlushError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitSerialPort, ErrorType::SimpleCommKitError, 0, 8);

    // SimpleCommKitHid module error codes
    constexpr ErrorCode SimpleCommKitHidSuccess = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitHidInitError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitHidExitError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitHidOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitHidCloseError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitHidNotOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitHidReadError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitHidWriteError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitHidFeatureReportError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitHidHotplugError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 9);
    constexpr ErrorCode SimpleCommKitHidEnumerateError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHid, ErrorType::SimpleCommKitError, 0, 10);

    // SimpleCommKitUsb module error codes
    constexpr ErrorCode SimpleCommKitUsbSuccess = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitUsbInitError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitUsbExitError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitUsbOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitUsbCloseError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitUsbNotOpenError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitUsbReadError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitUsbWriteError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitUsbControlTransferError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitUsbBulkTransferError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 9);
    constexpr ErrorCode SimpleCommKitUsbInterruptTransferError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 10);
    constexpr ErrorCode SimpleCommKitUsbClaimInterfaceError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 11);
    constexpr ErrorCode SimpleCommKitUsbReleaseInterfaceError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 12);
    constexpr ErrorCode SimpleCommKitUsbHotplugError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 13);
    constexpr ErrorCode SimpleCommKitUsbEnumerateError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 14);
    constexpr ErrorCode SimpleCommKitUsbIsochronousTransferError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 15);
    constexpr ErrorCode SimpleCommKitUsbGetConfigError = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUsb, ErrorType::SimpleCommKitError, 0, 16);

    // SimpleCommKitTcp module error codes
    constexpr ErrorCode SimpleCommKitTcpSuccess             = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitTcpConnectError        = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitTcpDisconnectError     = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitTcpNotConnectedError   = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitTcpSendError           = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitTcpStartError          = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitTcpStopError           = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitTcpNotRunningError     = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitTcpBroadcastError      = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitTcpTlsError            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitTcp, ErrorType::SimpleCommKitError, 0, 9);

    // SimpleCommKitUdp module error codes
    constexpr ErrorCode SimpleCommKitUdpSuccess            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitUdpOpenError          = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitUdpCloseError         = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitUdpNotOpenError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitUdpSendError          = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitUdpStartError         = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitUdpStopError          = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitUdpNotRunningError    = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitUdpBroadcastError     = MAKE_ERROR_CODE(ModuleID::SimpleCommKitUdp, ErrorType::SimpleCommKitError, 0, 8);

    // SimpleCommKitWebSocket module error codes
    constexpr ErrorCode SimpleCommKitWebSocketSuccess              = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitWebSocketConnectError         = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitWebSocketDisconnectError      = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitWebSocketNotConnectedError    = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitWebSocketSendError            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitWebSocketStartError           = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitWebSocketStopError            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitWebSocketNotRunningError      = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitWebSocketBroadcastError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitWebSocketTlsError             = MAKE_ERROR_CODE(ModuleID::SimpleCommKitWebSocket, ErrorType::SimpleCommKitError, 0, 9);

    // SimpleCommKitMqtt module error codes
    constexpr ErrorCode SimpleCommKitMqttSuccess            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitMqttConnectError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitMqttDisconnectError    = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitMqttNotConnectedError  = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitMqttPublishError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitMqttSubscribeError     = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitMqttUnsubscribeError   = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitMqttTlsError           = MAKE_ERROR_CODE(ModuleID::SimpleCommKitMqtt, ErrorType::SimpleCommKitError, 0, 7);

    // SimpleCommKitHttp module error codes
    constexpr ErrorCode SimpleCommKitHttpSuccess            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitSuccess, 0, 0);
    constexpr ErrorCode SimpleCommKitHttpInvalidArgument    = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 1);
    constexpr ErrorCode SimpleCommKitHttpResolveError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 2);
    constexpr ErrorCode SimpleCommKitHttpConnectError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 3);
    constexpr ErrorCode SimpleCommKitHttpTimeout            = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 4);
    constexpr ErrorCode SimpleCommKitHttpCancelled          = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 5);
    constexpr ErrorCode SimpleCommKitHttpRequestError       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 6);
    constexpr ErrorCode SimpleCommKitHttpResponseError      = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 7);
    constexpr ErrorCode SimpleCommKitHttpTlsError           = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 8);
    constexpr ErrorCode SimpleCommKitHttpServerStartError   = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 9);
    constexpr ErrorCode SimpleCommKitHttpServerStopError    = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 10);
    constexpr ErrorCode SimpleCommKitHttpNotSupported       = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 11);
    constexpr ErrorCode SimpleCommKitHttpRedirectError      = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 12);
    constexpr ErrorCode SimpleCommKitHttpBusy               = MAKE_ERROR_CODE(ModuleID::SimpleCommKitHttp, ErrorType::SimpleCommKitError, 0, 13);
}

// Error code resolver — 符号由编译库导出
class SIMPLECOMMKIT_API SimpleCommKitErrorMap {
public:
    // Get error code description string
    static std::string GetErrorDescription(ErrorCode error_code);

    // Resolve module ID from error code
    static ModuleID ResolveModuleID(ErrorCode error_code);

    // Resolve error type from error code
    static ErrorType ResolveErrorType(ErrorCode error_code);

private:
    // Error code - description mapping table（定义于 .cpp）
    static const std::unordered_map<ErrorCode, std::string> error_descriptions_;
};

} // namespace SimpleCommKit
