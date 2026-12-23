#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <Preferences.h>

namespace {
constexpr char kOtaHostname[]="daum-ble";
String otaSsid, otaWifiPassword, otaPassword, webPassword;
bool wifiEnabled=false, otaReady=false, otaUpdating=false, portalActive=false, wifiProvisioning=false;

bool wifiConfigured() {
    return otaSsid.length()>0 && otaWifiPassword.length()>=8;
}
bool otaConfigured() {
    return wifiConfigured() && otaPassword.length()>=12;
}
void connectWifi() {
    if (!wifiConfigured()) return;
    WiFi.persistent(false);
    WiFi.mode(portalActive ? WIFI_AP_STA : WIFI_STA);
    WiFi.setHostname(kOtaHostname);
    WiFi.setAutoReconnect(true);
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
    ArduinoOTA.setHostname(kOtaHostname);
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
    if (pass.length()<12 || pass.length()>64) return false;
    Preferences prefs;
    if (!prefs.begin("daum-ota",false)) return false;
    const bool ok=prefs.putString("web-pass",pass)>0;
    prefs.end();
    if (ok) webPassword=pass;
    return ok;
}
// USB remains an emergency provisioning route. Never print secrets.
bool handleWifiCommand(const char* line) {
    const char* value=nullptr;
    const char* key=nullptr;
    if (strncmp(line,"web pass ",9)==0) {
        const char* pass=line+9;
        const size_t n=strlen(pass);
        if (n<12 || n>64) { Serial.println("Web password must be 12-64 bytes"); return true; }
        if (saveWebPassword(pass)) Serial.println("Web password saved");
        else Serial.println("NVS write failed");
        return true;
    }
    if (strncmp(line,"wifi ssid ",10)==0) { key="ssid"; value=line+10; }
    else if (strncmp(line,"wifi pass ",10)==0) { key="wifi-pass"; value=line+10; }
    else if (strncmp(line,"ota pass ",9)==0) { key="ota-pass"; value=line+9; }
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
            wifiEnabled, WiFi.status()==WL_CONNECTED, otaReady, otaConfigured());
        if (WiFi.status()==WL_CONNECTED) { Serial.print("IP "); Serial.println(WiFi.localIP()); }
        return true;
    }
    return false;
}
}  // namespace

