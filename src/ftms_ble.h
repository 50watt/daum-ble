#pragma once
#include <NimBLEDevice.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "ftms.h"
#include "ble_reason.h"
#include <esp_timer.h>
#include <time.h>

namespace {
struct FtEvent { uint16_t handle; uint8_t bytes[7]; uint8_t length; uint32_t personEpoch; };
QueueHandle_t ftQueue = nullptr;
NimBLECharacteristic *bikeDataChar=nullptr, *controlChar=nullptr,
                     *statusChar=nullptr, *trainingChar=nullptr;
constexpr uint8_t kMaxBlePeers=2;
// Callbacks run on the BLE task. Counters are safe to read from the web loop.
std::atomic<uint32_t> bleConnects{0}, bleDisconnects{0};
std::atomic<int> bleDisconnectReason{0};
QueueHandle_t ftDisconnectQueue=nullptr;
struct BleDisconnectEvent {
    int reason;
    uint64_t uptimeMs;
    time_t epoch;
};
constexpr size_t kBleHistorySize=8;
QueueHandle_t bleHistoryQueue=nullptr;
std::atomic<uint32_t> bleHistoryDropped{0};
// Owned by the main loop, newest first. Cleared on reboot.
BleDisconnectEvent bleHistory[kBleHistorySize]{};
size_t bleHistoryCount=0;
uint64_t bleUptimeMs() { return uint64_t(esp_timer_get_time())/1000; }
void serviceBleHistory() {
    BleDisconnectEvent event{};
    while (xQueueReceive(bleHistoryQueue,&event,0)==pdTRUE) {
        for (size_t i=kBleHistorySize-1;i>0;--i) bleHistory[i]=bleHistory[i-1];
        bleHistory[0]=event;
        if (bleHistoryCount<kBleHistorySize) ++bleHistoryCount;
    }
}
// Reconstruct events recorded before NTP synchronized within this boot.
time_t bleEventEpoch(const BleDisconnectEvent& event) {
    if (event.epoch>=1704067200) return event.epoch;
    const time_t now=time(nullptr);
    const uint64_t uptime=bleUptimeMs();
    if (now<1704067200 || uptime<event.uptimeMs) return 0;
    return now-time_t((uptime-event.uptimeMs)/1000);
}

std::atomic<bool> ftDisconnectOverflow{false};
// Shared with BLE callbacks: no control requests may be queued during updates.
std::atomic<bool> bleUpdateLock{false};
// Odd epoch: explicit person switch in progress. Tag writes so a callback
// racing either edge cannot leave a stale control request for the new person.
std::atomic<uint32_t> ftPersonEpoch{0};

class FtControlCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& info) override {
        const auto value = ch->getValue();
        FtEvent e{};
        e.handle = info.getConnHandle();
        e.personEpoch = ftPersonEpoch.load();
        e.length = value.size() > sizeof(e.bytes) ? sizeof(e.bytes)+1 : value.size();
        for (size_t i=0; i<e.length && i<sizeof(e.bytes); ++i) e.bytes[i]=value[i];
        if (bleUpdateLock.load() || (e.personEpoch & 1u)) {
            const uint8_t response[] = {0x80, uint8_t(value.size() ? value[0] : 0), 0x05};
            ch->indicate(response, sizeof(response), e.handle);
            return;
        }
        if (xQueueSend(ftQueue, &e, 0) != pdTRUE) {
            const uint8_t response[] = {0x80, uint8_t(value.size() ? value[0] : 0), 0x04};
            ch->indicate(response, sizeof(response), e.handle);
        }
    }
};
class FtServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* server, NimBLEConnInfo&) override {
        ++bleConnects;
        // Connectable advertising stops when a central connects.
        if (!bleUpdateLock.load() && server->getConnectedCount() < kMaxBlePeers) server->startAdvertising();
    }
    void onDisconnect(NimBLEServer* server, NimBLEConnInfo& info, int reason) override {
        bleDisconnectReason.store(reason);
        ++bleDisconnects;
        const BleDisconnectEvent event{reason,bleUptimeMs(),time(nullptr)};
        if (xQueueSend(bleHistoryQueue,&event,0)!=pdTRUE) ++bleHistoryDropped;
        const uint16_t handle=info.getConnHandle();
        if (xQueueSend(ftDisconnectQueue, &handle, 0) != pdTRUE)
            ftDisconnectOverflow=true;
        if (!bleUpdateLock.load() && server->getConnectedCount() < kMaxBlePeers) server->startAdvertising();
    }
};
FtControlCallbacks ftCallbacks;
FtServerCallbacks ftServerCallbacks;

void ftReply(uint16_t handle, uint8_t op, ftms::Result result) {
    const uint8_t response[] = {0x80, op, result};
    controlChar->indicate(response, sizeof(response), handle);
}
void ftStatus(uint8_t op, const uint8_t* data=nullptr, size_t n=0) {
    uint8_t buf[8] = {op};
    for (size_t i=0; i<n && i<sizeof(buf)-1; ++i) buf[i+1]=data[i];
    statusChar->setValue(buf, n+1);
    statusChar->notify();
}
void ftTraining(uint8_t state) {
    const uint8_t buf[] = {0, state};
    trainingChar->setValue(buf, sizeof(buf));
    trainingChar->notify();
}
void beginFtms(NimBLEServer* server) {
    ftQueue=xQueueCreate(8, sizeof(FtEvent));
    ftDisconnectQueue=xQueueCreate(8, sizeof(uint16_t));
    bleHistoryQueue=xQueueCreate(16, sizeof(BleDisconnectEvent));
    configASSERT(ftQueue && ftDisconnectQueue && bleHistoryQueue);
    server->setCallbacks(&ftServerCallbacks, false);
    auto* service=server->createService("1826");
    auto* feature=service->createCharacteristic("2ACC", NIMBLE_PROPERTY::READ);
    // Distance, cadence, heart rate, elapsed time and power. Power target and simulation.
    const uint8_t features[] = {0x06,0x54,0,0, 0x08,0x20,0,0};
    feature->setValue(features, sizeof(features));
    auto* range=service->createCharacteristic("2AD8", NIMBLE_PROPERTY::READ);
    uint8_t limits[6]{};
    ftms::powerRange(limits);
    range->setValue(limits, sizeof(limits));
    bikeDataChar=service->createCharacteristic("2AD2", NIMBLE_PROPERTY::NOTIFY);
    controlChar=service->createCharacteristic("2AD9", NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::INDICATE);
    controlChar->setCallbacks(&ftCallbacks);
    statusChar=service->createCharacteristic("2ADA", NIMBLE_PROPERTY::NOTIFY);
    trainingChar=service->createCharacteristic("2AD3", NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    const uint8_t idle[] = {0,1};
    trainingChar->setValue(idle, sizeof(idle));
    service->start();
}
void ftPublish(unsigned speed, unsigned rpm, unsigned watts, unsigned pulse, uint16_t distance, uint16_t elapsed, bool rpmValid, bool powerValid) {
    uint8_t buf[16];
    const size_t n=ftms::bikeData(buf, speed, rpm, watts, pulse, distance, elapsed, rpmValid, powerValid);
    bikeDataChar->setValue(buf,n);
    bikeDataChar->notify();
}
}  // namespace

