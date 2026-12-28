#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include "device_identity.h"
#ifdef DAUM_ARDUINO_OTA
#include <ArduinoOTA.h>
#else
// Push OTA costs too much flash. Web file and GitHub updates remain.
using ota_error_t=int;
struct NoArduinoOta {
    void setHostname(const char*) {}
    void setPassword(const char*) {}
    template<class F> void onStart(F) {}
    template<class F> void onEnd(F) {}
    template<class F> void onError(F) {}
    void begin() {}
    void handle() {}
    void end() {}
};
static NoArduinoOta ArduinoOTA;
#endif
#include <Preferences.h>

namespace {
String otaSsid, otaWifiPassword, otaPassword, webPassword;
uint32_t webPasswordGeneration=0;
bool wifiEnabled=false, otaReady=false, otaUpdating=false, portalActive=false, wifiProvisioning=false;

bool wifiConfigured() {
    return otaSsid.length()>0 && otaWifiPassword.length()>=8;
}
bool otaConfigured() {
#ifdef DAUM_ARDUINO_OTA
    return wifiConfigured() && otaPassword.length()>=12;
#else
    return false;
#endif
}
void connectWifi() {
    if (!wifiConfigured()) return;
    WiFi.persistent(false);
    WiFi.mode(portalActive ? WIFI_AP_STA : WIFI_STA);
    WiFi.setAutoReconnect(true);
    // Keep the Arduino/ESP-IDF default for WiFi/BLE coexistence.
    WiFi.begin(otaSsid.c_str(),otaWifiPassword.c_str());
}
void beginWifiOta(void (*stopForUpdate)()) {
    Preferences prefs;
    if (prefs.begin("daum-ota",true)) {
        otaSsid=prefs.getString("ssid","");
        otaWifiPassword=prefs.getString("wifi-pass","");
        otaPassword=prefs.getString("ota-pass","");
        webPassword=prefs.getString("web-pass","");
        wifiEnabled=prefs.getBool("enabled",false);
        prefs.end();
    }
    // Before any WiFi.mode()/begin()/softAP(), including first-time setup.
    WiFi.setHostname(daumDeviceName());
    ArduinoOTA.setHostname(daumDeviceName());
    ArduinoOTA.onStart([stopForUpdate]() {
        otaUpdating=true;
        Serial.println("OTA started; Daum polling and control stopped");
        stopForUpdate();
    });
    ArduinoOTA.onEnd([]() { Serial.println("OTA complete; rebooting"); });
    ArduinoOTA.onError([](ota_error_t error) {
        otaUpdating=false;
        Serial.printf("OTA error=%u; use start to resume Daum polling if stopped\n", unsigned(error));
    });
    if (wifiEnabled && wifiConfigured()) connectWifi();
    else wifiEnabled=false;
}
void serviceWifiOta() {
    if (!wifiEnabled || wifiProvisioning) return;
    if (WiFi.status()==WL_CONNECTED) {
        if (!otaConfigured()) return;
        if (!otaReady) {
            ArduinoOTA.setPassword(otaPassword.c_str());
            ArduinoOTA.begin();
            otaReady=true;
            Serial.print("OTA ready at "); Serial.println(WiFi.localIP());
        }
        ArduinoOTA.handle();
    } else if (otaReady) {
        ArduinoOTA.end();
        otaReady=false;
    }
}
// The setup AP and authenticated control page share this local NVS write.
bool saveWebPassword(const String& pass) {
    if (pass.length()<8 || pass.length()>64) return false;
    Preferences prefs;
    if (!prefs.begin("daum-ota",false)) return false;
    const bool ok=prefs.putString("web-pass",pass)>0;
    prefs.end();
    if (ok) { webPassword=pass; ++webPasswordGeneration; }
    return ok;
}
// Non-blocking 2.4 GHz scan for the USB installer. No credentials are returned.
bool usbScanRunning=false;
bool usbScanStarted=false;
uint32_t usbScanRequestedAt=0;
void serviceUsbWifiScan() {
    if (usbScanStarted && uint32_t(millis()-usbScanRequestedAt)>30000 && WiFi.scanComplete()!=WIFI_SCAN_RUNNING) {
        WiFi.scanDelete(); usbScanStarted=false; usbScanRunning=false;
    }
}
void usbWifiScanResult() {
    if (!usbScanStarted) { Serial.println("WIFI_SCAN_IDLE"); return; }
    const int count=WiFi.scanComplete();
    if (count==WIFI_SCAN_RUNNING) { Serial.println("WIFI_SCAN_BUSY"); return; }
    if (count<0) {
        usbScanRunning=false; usbScanStarted=false;
        WiFi.scanDelete();
        Serial.println("WIFI_SCAN_ERROR");
        return;
    }
    Serial.println("WIFI_SCAN_BEGIN");
    String seen[20];
    unsigned used=0;
    for (int i=0; i<count && used<20; ++i) {
        const String name=WiFi.SSID(i);
        if (!name.length() || name.indexOf('\n')>=0 || name.indexOf('\r')>=0 ||
            name.indexOf('\t')>=0) continue;
        bool duplicate=false;
        for (unsigned j=0; j<used; ++j) if (seen[j]==name) duplicate=true;
        if (duplicate) continue;
        seen[used++]=name;
        Serial.print("WIFI_SSID_HEX ");
        for (size_t j=0; j<name.length(); ++j) Serial.printf("%02X",uint8_t(name[j]));
        Serial.println();
    }
    Serial.println("WIFI_SCAN_END");
    WiFi.scanDelete();
    usbScanRunning=false; usbScanStarted=false;
}
// USB remains an emergency provisioning route. Never print secrets.
bool handleWifiCommand(const char* line) {
    if (strcmp(line,"wifi scan")==0) {
        if (wifiProvisioning) { Serial.println("WIFI_SCAN_ERROR"); return true; }
        if (usbScanStarted) { usbWifiScanResult(); return true; }
        WiFi.mode(portalActive ? WIFI_AP_STA : WIFI_STA);
        usbScanRequestedAt=millis();
        const int result=WiFi.scanNetworks(true,true);
        if (result==WIFI_SCAN_RUNNING) {
            usbScanStarted=true; usbScanRunning=true;
            Serial.println("WIFI_SCAN_BUSY");
        } else if (result>=0) {
            usbScanStarted=true; usbWifiScanResult();
        } else Serial.println("WIFI_SCAN_ERROR");
        return true;
    }
    if (strcmp(line,"wifi scan result")==0) { usbWifiScanResult(); return true; }
    const char* value=nullptr;
    const char* key=nullptr;
    if (strncmp(line,"web pass ",9)==0) {
        const char* pass=line+9;
        const size_t n=strlen(pass);
        if (n<8 || n>64) { Serial.println("Web password must be 8-64 bytes"); return true; }
        if (saveWebPassword(pass)) Serial.println("Web password saved");
        else Serial.println("NVS write failed");
        return true;
    }
    if (strncmp(line,"wifi ssid ",10)==0) { key="ssid"; value=line+10; }
    else if (strncmp(line,"wifi pass ",10)==0) { key="wifi-pass"; value=line+10; }
    else if (strncmp(line,"ota pass ",9)==0) {
        Serial.println("ArduinoOTA disabled; use web firmware update"); return true;
    }
    if (key) {
        const size_t n=strlen(value);
        if ((strcmp(key,"ssid")==0 && (n<1 || n>32)) ||
            (strcmp(key,"wifi-pass")==0 && (n<8 || n>63)) ||
            (strcmp(key,"ota-pass")==0 && (n<12 || n>64))) {
            Serial.println("Invalid length: SSID 1-32, WiFi password 8-63, OTA password 12-64");
            return true;
        }
        // Changes take effect after wifi off / wifi on.
        Preferences prefs;
        if (!prefs.begin("daum-ota",false)) { Serial.println("NVS unavailable"); return true; }
        const bool ok=prefs.putString(key,value)>0;
        prefs.end();
        if (!ok) { Serial.println("NVS write failed"); return true; }
        if (strcmp(key,"ssid")==0) otaSsid=value;
        else if (strcmp(key,"wifi-pass")==0) otaWifiPassword=value;
        else {
            otaPassword=value;
            if (otaReady) { ArduinoOTA.end(); otaReady=false; }
        }
        Serial.println("Saved locally; WiFi credentials take effect after reconnect");
        return true;
    }
    if (strcmp(line,"wifi on")==0) {
        if (!wifiConfigured()) { Serial.println("Set wifi ssid and wifi pass first"); return true; }
        Preferences prefs;
        if (!prefs.begin("daum-ota",false)) { Serial.println("NVS unavailable"); return true; }
        const bool ok=prefs.putBool("enabled",true)>0;
        prefs.end();
        if (!ok) { Serial.println("NVS write failed"); return true; }
        if (otaReady) { ArduinoOTA.end(); otaReady=false; }
        WiFi.disconnect();
        wifiEnabled=true;
        connectWifi();
        Serial.println("WiFi connecting");
        return true;
    }
    if (strcmp(line,"wifi off")==0) {
        wifiEnabled=false;
        if (otaReady) { ArduinoOTA.end(); otaReady=false; }
        WiFi.disconnect(true);
        Preferences prefs;
        if (prefs.begin("daum-ota",false)) { prefs.putBool("enabled",false); prefs.end(); }
        Serial.println("WiFi and OTA disabled");
        return true;
    }
    if (strcmp(line,"wifi status")==0) {
        Serial.printf("wifi enabled=%u connected=%u ota=%u configured=%u\n",
            wifiEnabled, WiFi.status()==WL_CONNECTED, otaReady, wifiConfigured());
        Serial.printf("wifi status=%d\n", int(WiFi.status()));
        if (WiFi.status()==WL_CONNECTED) {
            Serial.print("IP "); Serial.println(WiFi.localIP());
            Serial.printf("RSSI %d dBm, powersave=%u\n", int(WiFi.RSSI()), unsigned(WiFi.getSleep()));
        }
        return true;
    }
    return false;
}
}  // namespace

