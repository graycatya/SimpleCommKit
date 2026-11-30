#include <jni.h>
#include "SimpleCommKitBleCentral.h"
#include <atomic>
#include <chrono>
#include <sstream>
#include <thread>
#include <iomanip>
#include <mutex>
#include <algorithm>
using namespace SimpleCommKit;
namespace {
std::mutex outputMutex;
std::string output;
class ProbeMessage {
    std::ostringstream text;
public:
    ~ProbeMessage() { std::lock_guard<std::mutex> lock(outputMutex); output += text.str(); }
    template<class T> ProbeMessage& operator<<(const T& value) { text << value; return *this; }
    ProbeMessage& operator<<(std::ostream& (*fn)(std::ostream&)) { fn(text); return *this; }
};
ProbeMessage consoleOut() { return {}; }
ProbeMessage consoleError() { return {}; }
const char* phyName(SimpleCommKitBlePhy phy) {
    switch (phy) {
    case PHY_LE_1M: return "1M";
    case PHY_LE_2M: return "2M";
    case PHY_LE_CODED: return "CODED";
    default: return "UNKNOWN";
    }
}
struct PhyObservation {
    std::atomic<unsigned> updates{0};
    std::atomic<int> lastTx{0};
    std::atomic<int> lastRx{0};
};
}
#include "Im948ReadProbe.hpp"
extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativeUninitialized(JNIEnv* env, jclass) {
    std::string result = "FAIL uninitialized backend";
    try {
        auto error = std::make_shared<std::atomic<ErrorCode>>(0);
        SimpleCommKitBleCentral central;
        central.set_Callback_Error([error](auto code) { *error = code; });
        const auto adapters = central.get_Adapters();
        for (int i = 0; i < 100 && !error->load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        if (adapters.empty() && *error == ErrorCodes::SimpleCommKitBleBackendUnavailable)
            result = "PASS uninitialized backend reports BackendUnavailable";
        else result += " error=" + std::to_string(error->load());
    } catch (const std::exception& e) { result += std::string(": ") + e.what(); }
      catch (...) { result += ": unknown C++ exception"; }
    return env->NewStringUTF(result.c_str());
}
extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativeScan(JNIEnv* env, jclass) {
    std::ostringstream out;
    try {
        struct Capture { std::atomic<unsigned> error{0}, starts{0}, stops{0}, advertisements{0}; };
        auto capture = std::make_shared<Capture>();
        SimpleCommKitBleCentral central;
        central.set_Callback_Error([capture](auto e) { capture->error = e; });
        central.adapter_Set_Callback_On_Scan_Start([capture] { ++capture->starts; });
        central.adapter_Set_Callback_On_Scan_Stop([capture] { ++capture->stops; });
        central.adapter_Set_Callback_On_Scan_Found([capture](auto) { ++capture->advertisements; });
        central.adapter_Set_Callback_On_Scan_Updated([capture](auto) { ++capture->advertisements; });
        auto adapters = central.get_Adapters();
        out << "Adapters=" << adapters.size() << '\n';
        if (adapters.empty() || capture->error) throw std::runtime_error("adapter unavailable");
        central.set_CurrentAdapter(adapters.front());
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        out << "Adapter selected error=" << capture->error.load() << '\n';
        if (!central.adapter_Is_Powered() || capture->error) throw std::runtime_error("Bluetooth disabled or permission denied");
        bool foundAny = false;
        for (unsigned cycle = 1; cycle <= 2; ++cycle) {
            central.adapter_Scan_For(4000);
            central.adapter_Scan_Stop(); // Idempotent stop.
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            const auto count = capture->advertisements.load();
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (capture->error || central.adapter_Scan_Is_Active() || capture->starts != cycle ||
                capture->stops != cycle || count != capture->advertisements)
                throw std::runtime_error("scan lifecycle/error/late callback check failed");
            auto devices = central.adapter_Get_Scan_Results();
            foundAny |= !devices.empty();
            out << "PASS scan " << cycle << ": devices=" << devices.size() << " callbacks=" << count << '\n';
            for (const auto& device : devices)
                out << "  " << device.address << " " << device.identifier << " RSSI=" << device.rssi
                    << " manufacturers=" << device.manufacturer.size() << '\n';
        }
        for (int i = 0; i < 20; ++i) {
            SimpleCommKitBleCentral temporary;
            if (temporary.get_Adapters().empty()) throw std::runtime_error("repeated construction failed");
        }
        out << "PASS 20 create/enumerate/destroy cycles\n";
        if (!foundAny) throw std::runtime_error("no real advertisements received");
        out << "PASS Kotlin/JNI/public C++ scan integration\n";
    } catch (const std::exception& e) { out << "FAIL " << e.what() << '\n'; }
      catch (...) { out << "FAIL unknown native exception\n"; }
    return env->NewStringUTF(out.str().c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativePhySwitch(JNIEnv* env, jclass, jstring target, jint waitSeconds) {
    { std::lock_guard<std::mutex> lock(outputMutex); output.clear(); }
    const char* chars = env->GetStringUTFChars(target, nullptr);
    if (!chars) return nullptr;
    const std::string address(chars); env->ReleaseStringUTFChars(target, chars);
    try {
        SimpleCommKitBleCentral central;
        auto error = std::make_shared<std::atomic<int>>(0);
        central.set_Callback_Error([error](auto code) {
            error->store(static_cast<int>(code));
            consoleError() << "[BLE ERROR] " << code << std::endl;
        });
        auto adapters = central.get_Adapters();
        if (adapters.empty()) throw std::runtime_error("No Bluetooth adapter");
        central.set_CurrentAdapter(adapters.front());
        if (!central.adapter_Is_Powered()) throw std::runtime_error("Bluetooth disabled or permission denied");
        central.adapter_Scan_For(15000);
        auto devices = central.adapter_Get_Scan_Results();
        const auto found = std::find_if(devices.begin(), devices.end(), [&](const auto& p) { return p.address == address; });
        if (found == devices.end()) throw std::runtime_error("target not advertising; retry");
        auto observation = std::make_shared<PhyObservation>();
        central.peripheral_Set_Callback_On_Phy_Updated([observation](SimpleCommKitBlePhyInfo info) {
            observation->lastTx = static_cast<int>(info.tx_phy);
            observation->lastRx = static_cast<int>(info.rx_phy);
            ++observation->updates;
            consoleOut() << "[ANDROID PHY UPDATE] tx=" << phyName(info.tx_phy)
                         << " rx=" << phyName(info.rx_phy) << std::endl;
        });
        central.set_CurrentPeripheral(*found);
        central.peripheral_Connect();
        if (!central.peripheral_Is_Connected()) throw std::runtime_error("connection failed");
        consoleOut() << "[ANDROID PHY SWITCH] target " << found->identifier << " " << found->address << std::endl;
        const auto initial = central.peripheral_Get_Phy();
        consoleOut() << "[ANDROID PHY SWITCH] initial tx=" << phyName(initial.tx_phy)
                     << " rx=" << phyName(initial.rx_phy) << std::endl;
        if (initial.tx_phy == PHY_UNKNOWN || initial.rx_phy == PHY_UNKNOWN)
            throw std::runtime_error("initial PHY unavailable");
        const auto targetPhy = initial.tx_phy == PHY_LE_2M ? PHY_LE_1M : PHY_LE_2M;
        const int wait = waitSeconds > 0 ? static_cast<int>(waitSeconds) : 5;
        auto waitFor = [observation, wait](SimpleCommKitBlePhy tx, SimpleCommKitBlePhy rx) {
            const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(wait);
            while (std::chrono::steady_clock::now() < end) {
                if (observation->lastTx == static_cast<int>(tx) && observation->lastRx == static_cast<int>(rx)) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            return false;
        };
        error->store(0);
        const bool submitted = central.peripheral_Request_Phy(targetPhy, targetPhy);
        consoleOut() << "[ANDROID PHY REQUEST] " << phyName(initial.tx_phy) << " -> " << phyName(targetPhy)
                     << " submitted=" << submitted << " error=" << error->load() << std::endl;
        const bool updateSeen = waitFor(targetPhy, targetPhy);
        const auto switched = central.peripheral_Get_Phy();
        consoleOut() << "[ANDROID PHY SWITCH] after request tx=" << phyName(switched.tx_phy)
                     << " rx=" << phyName(switched.rx_phy) << " update_seen=" << updateSeen << std::endl;
        error->store(0);
        const bool restoreSubmitted = central.peripheral_Request_Phy(initial.tx_phy, initial.rx_phy);
        const bool restoreUpdateSeen = waitFor(initial.tx_phy, initial.rx_phy);
        const auto finalPhy = central.peripheral_Get_Phy();
        const bool restored = finalPhy.tx_phy == initial.tx_phy && finalPhy.rx_phy == initial.rx_phy;
        consoleOut() << "[ANDROID PHY SWITCH] restore submitted=" << restoreSubmitted
                     << " update_seen=" << restoreUpdateSeen
                     << " final tx=" << phyName(finalPhy.tx_phy) << " rx=" << phyName(finalPhy.rx_phy)
                     << " restored=" << restored << std::endl;
        const bool switchedToTarget = switched.tx_phy == targetPhy && switched.rx_phy == targetPhy;
        consoleOut() << ((submitted && restored) ? "[ANDROID PHY SWITCH PASS]" : "[ANDROID PHY SWITCH FAIL]")
                     << " request accepted, switch_observed=" << switchedToTarget
                     << ", original PHY restored=" << restored << std::endl;
        if (central.peripheral_Is_Connected()) central.peripheral_Disconnect();
    } catch (const std::exception& e) { consoleError() << "[ANDROID PHY SWITCH FAIL] " << e.what() << std::endl; }
      catch (...) { consoleError() << "[ANDROID PHY SWITCH FAIL] Unknown exception" << std::endl; }
    std::lock_guard<std::mutex> lock(outputMutex);
    return env->NewStringUTF(output.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativeScanDevices(JNIEnv* env, jclass, jint seconds) {
    std::ostringstream out;
    try {
        SimpleCommKitBleCentral central;
        auto error = std::make_shared<std::atomic<int>>(0);
        central.set_Callback_Error([error](auto code) { error->store(static_cast<int>(code)); });
        auto adapters = central.get_Adapters();
        if (adapters.empty()) throw std::runtime_error("No Bluetooth adapter");
        central.set_CurrentAdapter(adapters.front());
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (!central.adapter_Is_Powered()) throw std::runtime_error("Bluetooth disabled or permission denied");
        central.adapter_Scan_For(seconds > 0 ? static_cast<int>(seconds) * 1000 : 4000);
        central.adapter_Scan_Stop(); // Idempotent stop; flush pending advertisement callbacks.
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        if (error->load()) throw std::runtime_error("BLE error " + std::to_string(error->load()));
        for (const auto& device : central.adapter_Get_Scan_Results())
            out << device.address << '\t' << device.identifier << '\t' << device.rssi << '\n';
    } catch (const std::exception& e) { out << "!ERROR\t" << e.what() << '\n'; }
      catch (...) { out << "!ERROR\tunknown exception\n"; }
    return env->NewStringUTF(out.str().c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativeIm948(JNIEnv* env, jclass, jstring target) {
    { std::lock_guard<std::mutex> lock(outputMutex); output.clear(); }
    const char* chars = env->GetStringUTFChars(target, nullptr);
    if (!chars) return nullptr;
    const std::string address(chars); env->ReleaseStringUTFChars(target, chars);
    try {
        SimpleCommKitBleCentral central;
        central.set_Callback_Error([](auto code) { consoleError() << "[BLE ERROR] " << code << std::endl; });
        auto adapters = central.get_Adapters();
        if (adapters.empty()) throw std::runtime_error("No Bluetooth adapter");
        central.set_CurrentAdapter(adapters.front());
        central.adapter_Scan_For(15000);
        auto devices = central.adapter_Get_Scan_Results();
        const auto found = std::find_if(devices.begin(), devices.end(), [&](const auto& p) { return p.address == address; });
        if (found == devices.end()) throw std::runtime_error("IM948 not advertising; wake device and retry");
        consoleOut() << "[ANDROID IM948] " << found->identifier << " " << found->address << std::endl;
        auto phyObservation = std::make_shared<PhyObservation>();
        central.peripheral_Set_Callback_On_Phy_Updated([phyObservation](SimpleCommKitBlePhyInfo info) {
            phyObservation->lastTx = static_cast<int>(info.tx_phy);
            phyObservation->lastRx = static_cast<int>(info.rx_phy);
            ++phyObservation->updates;
            consoleOut() << "[ANDROID PHY UPDATE] tx=" << phyName(info.tx_phy)
                         << " rx=" << phyName(info.rx_phy) << std::endl;
        });
        central.set_CurrentPeripheral(*found);
        central.peripheral_Connect();
        if (!central.peripheral_Is_Connected()) throw std::runtime_error("IM948 connection failed");
        consoleOut() << "[ANDROID MTU] " << central.peripheral_Get_Mtu() << std::endl;
        const bool phyObservable = central.peripheral_Can_Configure_Phy();
        SimpleCommKitBlePhyInfo phy{};
        bool phyRead = false;
        try { phy = central.peripheral_Get_Phy(); phyRead = true; }
        catch (const std::exception& e) { consoleError() << "[ANDROID PHY] query failed: " << e.what() << std::endl; }
          catch (...) { consoleError() << "[ANDROID PHY] query failed: unknown exception" << std::endl; }
        consoleOut() << "[ANDROID PHY] observable=" << phyObservable << " tx=" << phyName(phy.tx_phy)
                     << " rx=" << phyName(phy.rx_phy) << std::endl;
        auto services = central.peripheral_Services();
        consoleOut() << "[ANDROID SERVICES] " << services.size() << std::endl;
        const bool passed = testIm948(central, services);
        const bool phyPassed = phyObservable && phyRead && phy.tx_phy != PHY_UNKNOWN && phy.rx_phy != PHY_UNKNOWN;
        consoleOut() << (phyPassed ? "[ANDROID PHY PASS]" : "[ANDROID PHY FAIL]")
                     << " read tx=" << phyName(phy.tx_phy) << " rx=" << phyName(phy.rx_phy)
                     << " updates=" << phyObservation->updates.load()
                     << " (update events require a link renegotiation)" << std::endl;
        consoleOut() << (passed ? "[ANDROID IM948 PASS]" : "[ANDROID IM948 FAIL]") << std::endl;
    } catch (const std::exception& e) { consoleError() << "[ANDROID IM948 FAIL] " << e.what() << std::endl; }
      catch (...) { consoleError() << "[ANDROID IM948 FAIL] Unknown exception" << std::endl; }
    std::lock_guard<std::mutex> lock(outputMutex);
    return env->NewStringUTF(output.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_simplecommkit_ble_probe_MainActivity_nativePhy(JNIEnv* env, jclass, jstring target, jint waitSeconds) {
    { std::lock_guard<std::mutex> lock(outputMutex); output.clear(); }
    const char* chars = env->GetStringUTFChars(target, nullptr);
    if (!chars) return nullptr;
    const std::string address(chars); env->ReleaseStringUTFChars(target, chars);
    try {
        SimpleCommKitBleCentral central;
        central.set_Callback_Error([](auto code) { consoleError() << "[BLE ERROR] " << code << std::endl; });
        auto adapters = central.get_Adapters();
        if (adapters.empty()) throw std::runtime_error("No Bluetooth adapter");
        central.set_CurrentAdapter(adapters.front());
        if (!central.adapter_Is_Powered()) throw std::runtime_error("Bluetooth disabled or permission denied");
        central.adapter_Scan_For(15000);
        auto devices = central.adapter_Get_Scan_Results();
        const auto found = std::find_if(devices.begin(), devices.end(), [&](const auto& p) { return p.address == address; });
        if (found == devices.end()) throw std::runtime_error("target not advertising; retry");
        consoleOut() << "[ANDROID PHY] target " << found->identifier << " " << found->address << std::endl;
        auto observation = std::make_shared<PhyObservation>();
        central.peripheral_Set_Callback_On_Phy_Updated([observation](SimpleCommKitBlePhyInfo info) {
            observation->lastTx = static_cast<int>(info.tx_phy);
            observation->lastRx = static_cast<int>(info.rx_phy);
            ++observation->updates;
            consoleOut() << "[ANDROID PHY UPDATE] tx=" << phyName(info.tx_phy)
                         << " rx=" << phyName(info.rx_phy) << std::endl;
        });
        central.set_CurrentPeripheral(*found);
        central.peripheral_Connect();
        if (!central.peripheral_Is_Connected()) throw std::runtime_error("connection failed");
        consoleOut() << "[ANDROID MTU] " << central.peripheral_Get_Mtu() << std::endl;
        const bool observable = central.peripheral_Can_Configure_Phy();
        SimpleCommKitBlePhyInfo phy{};
        bool read = false;
        try { phy = central.peripheral_Get_Phy(); read = true; }
        catch (const std::exception& e) { consoleError() << "[ANDROID PHY] query failed: " << e.what() << std::endl; }
          catch (...) { consoleError() << "[ANDROID PHY] query failed: unknown exception" << std::endl; }
        consoleOut() << "[ANDROID PHY] observable=" << observable << " tx=" << phyName(phy.tx_phy)
                     << " rx=" << phyName(phy.rx_phy) << std::endl;
        const int wait = waitSeconds > 0 ? static_cast<int>(waitSeconds) : 0;
        for (int i = 0; i < wait * 10; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (central.peripheral_Is_Connected()) {
            try {
                phy = central.peripheral_Get_Phy();
                consoleOut() << "[ANDROID PHY] after wait tx=" << phyName(phy.tx_phy)
                             << " rx=" << phyName(phy.rx_phy) << std::endl;
            } catch (...) {}
            central.peripheral_Disconnect();
        }
        const bool passed = observable && read && phy.tx_phy != PHY_UNKNOWN && phy.rx_phy != PHY_UNKNOWN;
        consoleOut() << (passed ? "[ANDROID PHY PASS]" : "[ANDROID PHY FAIL]")
                     << " read tx=" << phyName(phy.tx_phy) << " rx=" << phyName(phy.rx_phy)
                     << " updates=" << observation->updates.load()
                     << " (update events require a link renegotiation)" << std::endl;
    } catch (const std::exception& e) { consoleError() << "[ANDROID PHY FAIL] " << e.what() << std::endl; }
      catch (...) { consoleError() << "[ANDROID PHY FAIL] Unknown exception" << std::endl; }
    std::lock_guard<std::mutex> lock(outputMutex);
    return env->NewStringUTF(output.c_str());
}
