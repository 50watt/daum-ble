#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>
#include "cycling_power.h"
#include "crank_estimator.h"
#include "daum_classic.h"
#include "ftms_ble.h"
#include "heart_rate.h"
#include "device_identity.h"

namespace {
NimBLECharacteristic* powerMeasurement = nullptr;
CrankEstimator crankEstimator;
NimBLECharacteristic* heartRateMeasurement = nullptr;
NimBLECharacteristic* cadenceMeasurement = nullptr;

void beginPowerBle() {
    NimBLEDevice::init(daumDeviceName());
    NimBLEDevice::setSecurityAuth(false, false, true);
    NimBLEServer* server = NimBLEDevice::createServer();
    server->advertiseOnDisconnect(false); // Peer callbacks manage advertising.
    beginFtms(server);
    NimBLEService* service = server->createService("1818");
    powerMeasurement = service->createCharacteristic("2A63", NIMBLE_PROPERTY::NOTIFY);
    auto* feature = service->createCharacteristic("2A65", NIMBLE_PROPERTY::READ);
    const uint8_t features[] = {0x08, 0x00, 0x00, 0x00};
    feature->setValue(features, sizeof(features));
    auto* location = service->createCharacteristic("2A5D", NIMBLE_PROPERTY::READ);
    const uint8_t sensorLocation = 0x00;
    location->setValue(&sensorLocation, 1);
    service->start();
    NimBLEService* heartRate = server->createService("180D");
    heartRateMeasurement = heartRate->createCharacteristic("2A37", NIMBLE_PROPERTY::NOTIFY);
    heartRate->start();
    auto* csc=server->createService("1816");
    cadenceMeasurement=csc->createCharacteristic("2A5B",NIMBLE_PROPERTY::NOTIFY);
    auto* cscFeature=csc->createCharacteristic("2A5C",NIMBLE_PROPERTY::READ);
    const uint8_t cscFeatures[]={2,0}; // crank only
    cscFeature->setValue(cscFeatures,sizeof(cscFeatures));
    csc->start();
    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID("1818");
    advertising->addServiceUUID("1826");
    // FTMS specification section 3.1: available indoor bike.
    const uint8_t ftmsAdvertisingData[] = {0x01, 0x20, 0x00};
    const bool ftmsAdvertised=advertising->setServiceData(
        NimBLEUUID("1826"), ftmsAdvertisingData, sizeof(ftmsAdvertisingData));
    // Put the name in the primary advertisement for scanners that omit scan responses.
    const bool nameAdvertised=advertising->setName(daumDeviceName());
    advertising->enableScanResponse(true);
    // The primary advertisement is full: announce heart rate in the scan response.
    NimBLEAdvertisementData scanResponse;
    scanResponse.addServiceUUID(NimBLEUUID("180D"));
    scanResponse.addServiceUUID(NimBLEUUID("1816"));
    const bool heartRateAdvertised=advertising->setScanResponseData(scanResponse);
    const bool started=advertising->start();
    Serial.printf("BLE advertising start=%u CPS=1818 FTMS=1826 serviceData=%u name=%u HRS=%u\n", started, ftmsAdvertised, nameAdvertised, heartRateAdvertised);
}

void printBleAdvertisement() {
    const auto payload=NimBLEDevice::getAdvertising()->getAdvertisementData().getPayload();
    Serial.printf("BLE advertisement (%u bytes):", unsigned(payload.size()));
    for (const uint8_t byte : payload) Serial.printf(" %02X", byte);
    Serial.println();
}

void serviceBleAdvertising() {
    if (bleUpdateLock.load()) return;
    static uint32_t lastAttempt=0;
    const uint32_t now=millis();
    if (uint32_t(now-lastAttempt)<3000) return;
    lastAttempt=now;
    auto* server=NimBLEDevice::getServer();
    auto* advertising=NimBLEDevice::getAdvertising();
    if (server->getConnectedCount()<kMaxBlePeers && !advertising->isAdvertising()) {
        Serial.printf("BLE advertising retry=%u\n", advertising->start());
    }
}

void invalidatePower() {
    crankEstimator.breakContinuity();
    ftBikeAverages.reset();
}

// The caller passes freshly received run data only. No value means no packet.
void publishHeartRate(const DaumRunData& data) {
    if (!data.valid(InvalidPulse) || !data.pulse) return;
    const auto encoded=encodeHeartRate(data.pulse);
    heartRateMeasurement->setValue(encoded.data(),encoded.size());
    heartRateMeasurement->notify();
}

void publishPower(const DaumRunData& data, uint32_t now) {
    const bool cadenceValid=data.valid(InvalidRpm);
    if (cadenceValid) {
        crankEstimator.update(uint8_t(data.measuredRpm()), now);
        const auto csc=encodeCsc(crankEstimator.revolutions(),crankEstimator.eventTime());
        cadenceMeasurement->setValue(csc.data(),csc.size());
        cadenceMeasurement->notify();
    }
    else crankEstimator.breakContinuity();
    // Instantaneous power is mandatory for CPS; do not send a fabricated 0.
    if (!data.valid(InvalidPower)) return;
    if (!cadenceValid) {
        const uint16_t watts=uint16_t(data.measuredWatts());
        const uint8_t powerOnly[]={0,0,uint8_t(watts),uint8_t(watts>>8)};
        powerMeasurement->setValue(powerOnly,sizeof(powerOnly));
    } else {
        const CyclingPowerSample sample = {
            static_cast<int16_t>(data.measuredWatts()),
            crankEstimator.revolutions(),
            crankEstimator.eventTime()
        };
        const auto encoded=encodeCyclingPower(sample);
        powerMeasurement->setValue(encoded.data(),encoded.size());
    }
    powerMeasurement->notify();
}
}  // namespace
