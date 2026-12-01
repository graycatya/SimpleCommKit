#pragma once
#include "BleRuntime.h"
namespace SimpleCommKit::Ble {
// Shared test controls outlive backend destruction to inject late system events.
struct FakeControl {
    std::mutex mutex;
    EventSink sink;
    std::atomic<uint64_t> generation{1};
    std::atomic<bool> scanning{false}, connected{false}, stopped{false}, blockRead{false}, reading{false};
    std::atomic<int> phyRequestTx{-1}, phyRequestRx{-1}, phyRequestOption{-1};
    std::atomic<int> servicesCalls{0}, readCalls{0}, writeCalls{0}, subscribeCalls{0}, unsubscribeCalls{0};
    std::vector<Peripheral> devices;
    std::vector<SimpleCommKitBleService> serviceTree;
    std::string selectedId;
    // Last GATT arguments, guarded by mutex.
    std::string readService, readCharacteristic, readDescriptor;
    std::string writeService, writeCharacteristic, writeDescriptor;
    std::vector<uint8_t> writeData;
    WriteType writeType = WriteType::Request;
    SubscriptionType subscriptionType = SubscriptionType::Notify;
    std::string subscribeService, subscribeCharacteristic;
    void emit(Event event) { EventSink copy;{std::lock_guard<std::mutex> lock(mutex);copy=sink;}if(copy)copy(std::move(event)); }
    void event(EventType type){emit(Event{type,generation.load()});}
    void advertise(const Peripheral& p){Event e{EventType::Advertisement,generation.load()};e.peripheral=p;emit(std::move(e));}
};
inline std::shared_ptr<FakeControl> fake;
class FakeBackend final : public IBleCentralBackend {
    std::shared_ptr<FakeControl> control_;
    bool selected_=false;
public:
    FakeBackend():control_(std::make_shared<FakeControl>()){fake=control_;}
    Capabilities capabilities()const override{Capabilities c;c.phy=true;return c;}
    void setEventSink(EventSink sink)override{std::lock_guard<std::mutex> lock(control_->mutex);control_->sink=std::move(sink);}
    void shutdown()noexcept override{control_->stopped=true;setEventSink({});}
    bool enabled(const Operation& o)override{o.check();return true;}
    std::vector<Adapter> adapters(const Operation&)override{return {{"adapter",{"adapter","01"}}};}
    void selectAdapter(const std::string&,const Operation& o)override{control_->generation=o.generation;}
    bool powered(const Operation&)override{return true;}
    void setPowered(bool,const Operation&)override{throw Failure(ErrorCodes::SimpleCommKitBlePermissionDenied);}
    void startScan(const Operation& o)override{control_->generation=o.generation;if(!control_->scanning.exchange(true))control_->event(EventType::ScanStarted);}
    void stopScan(const Operation& o)override{control_->generation=o.generation;if(control_->scanning.exchange(false))control_->event(EventType::ScanStopped);}
    bool scanning(const Operation&)override{return control_->scanning;}
    std::vector<Peripheral> peripherals(DeviceFilter,const Operation&)override{return control_->devices;}
    void selectPeripheral(const std::string& id,const Operation& o)override{std::lock_guard<std::mutex> lock(control_->mutex);control_->selectedId=id;selected_=true;control_->generation=o.generation;}
    void connect(const Operation& o)override{if(!selected_)throw Failure(ErrorCodes::SimpleCommKitBleCurrentPeripheralNotSet);control_->generation=o.generation;control_->connected=true;control_->event(EventType::Connected);}
    void disconnect(const Operation& o)override{control_->generation=o.generation;control_->connected=false;control_->event(EventType::Disconnected);}
    bool connected(const Operation&)override{return control_->connected;}
    bool connectable(const Operation&)override{return selected_;}
    bool paired(const Operation&)override{return false;}
    void unpair(const Operation&)override{throw Failure(ErrorCodes::SimpleCommKitBleNotSupported);}
    int16_t txPower(const Operation&)override{return -7;}
    uint16_t mtu(const Operation&)override{return 247;}
    SimpleCommKitBlePhyInfo phyInfo(const Operation&)override{return {PHY_LE_1M,PHY_LE_2M};}
    void requestPhy(SimpleCommKitBlePhy tx,SimpleCommKitBlePhy rx,SimpleCommKitBlePhyCodedOption option,const Operation&)override{
        control_->phyRequestTx=static_cast<int>(tx);control_->phyRequestRx=static_cast<int>(rx);
        control_->phyRequestOption=static_cast<int>(option);
    }
    std::vector<SimpleCommKitBleService> services(const Operation&)override{
        control_->servicesCalls.fetch_add(1);
        std::lock_guard<std::mutex> lock(control_->mutex);
        return control_->serviceTree;
    }
    std::vector<uint8_t> read(const std::string& service,const std::string& characteristic,
                              const std::string& descriptor,const Operation& o)override{
        control_->readCalls.fetch_add(1);
        {std::lock_guard<std::mutex> lock(control_->mutex);
         control_->readService=service;control_->readCharacteristic=characteristic;control_->readDescriptor=descriptor;}
        control_->reading=true;while(control_->blockRead){o.check();std::this_thread::sleep_for(std::chrono::milliseconds(1));}return {0,1,255};
    }
    void write(const std::string& service,const std::string& characteristic,const std::string& descriptor,
               const std::vector<uint8_t>& data,WriteType type,const Operation&)override{
        control_->writeCalls.fetch_add(1);
        std::lock_guard<std::mutex> lock(control_->mutex);
        control_->writeService=service;control_->writeCharacteristic=characteristic;control_->writeDescriptor=descriptor;
        control_->writeData=data;control_->writeType=type;
    }
    void subscribe(const std::string& service,const std::string& characteristic,SubscriptionType type,const Operation&)override{
        control_->subscribeCalls.fetch_add(1);
        std::lock_guard<std::mutex> lock(control_->mutex);
        control_->subscribeService=service;control_->subscribeCharacteristic=characteristic;control_->subscriptionType=type;
    }
    void unsubscribe(const std::string&,const std::string&,const Operation&)override{
        control_->unsubscribeCalls.fetch_add(1);
    }
};
} // namespace SimpleCommKit::Ble
