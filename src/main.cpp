#if defined(DAUM_LEOTRO_C3)
#include "leotro_app.h"
#else
#include <Arduino.h>
#include <NimBLEDevice.h>

#include "cycling_power.h"
#include "simulated_sensor.h"

namespace {
constexpr uint32_t kNotifyIntervalMs = 1000;

NimBLECharacteristic* measurement = nullptr;
uint32_t previousMillis = 0;
uint32_t lastNotify = 0;
uint64_t elapsedMs = 0;

void updateMeasurement() {
    const auto data = encodeCyclingPower(simulatedSample(elapsedMs));
    measurement->setValue(data.data(), data.size());
}
}

void setup() {
    Serial.begin(115200);
    NimBLEDevice::init("Daum Power Test");
    NimBLEServer* server = NimBLEDevice::createServer();
    server->advertiseOnDisconnect(true);
    NimBLEService* service = server->createService("1818");
    measurement = service->createCharacteristic("2A63", NIMBLE_PROPERTY::NOTIFY);
    auto* feature = service->createCharacteristic("2A65", NIMBLE_PROPERTY::READ);
    const uint8_t features[] = {0x08, 0x00, 0x00, 0x00};
    feature->setValue(features, sizeof(features));
    auto* location = service->createCharacteristic("2A5D", NIMBLE_PROPERTY::READ);
    const uint8_t sensorLocation = 0x00;  // Other
    location->setValue(&sensorLocation, 1);
    updateMeasurement();
    service->start();
    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID("1818");
    advertising->enableScanResponse(true);
    advertising->setName("Daum Power Test");
    advertising->start();
    previousMillis = millis();
    lastNotify = previousMillis;
    Serial.println("Cycling Power simulation advertising");
}

void loop() {
    const uint32_t now = millis();
    elapsedMs += static_cast<uint32_t>(now - previousMillis);
    previousMillis = now;
    if (static_cast<uint32_t>(now - lastNotify) >= kNotifyIntervalMs) {
        lastNotify = now;
        updateMeasurement();
        measurement->notify();
    }
    delay(10);
}

#endif
