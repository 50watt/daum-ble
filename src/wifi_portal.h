#pragma once
#include <WebServer.h>
#include <DNSServer.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_sntp.h>
#include <atomic>
#include "cockpit_clock.h"
#include "web_session.h"
#include <Update.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <mbedtls/sha256.h>
#include "github_roots.h"
#include "update_check.h"
#include "update_gate.h"
#include "daum_classic.h"
#include "daum_commands.h"
#include "daum_person_test.h"
#include "daum_experimental.h"
#include "daum_diagnostics.h"
#include "daum_programs.h"
#include "firmware_version.h"
#include "daum_fitness.h"
#include "training_history.h"

namespace {
// Arduino-ESP32 2.0.17: a speculative TCP connection can block the
// single-client WebServer for HTTP_MAX_DATA_WAIT (5 s). Only yield to a
// waiting client when no request data has arrived. Never touch an active handler.
class PortalWebServer : public WebServer {
public:
    using WebServer::WebServer;
    uint32_t idleConnectionsDropped=0;
    void handleClient() override {
        if (_currentStatus==HC_WAIT_READ && !_currentClient.available() &&
            uint32_t(millis()-_statusChange)>=250 && _server.hasClient() &&
            !_currentClient.available()) {
            _currentClient.stop();
            _currentClient=WiFiClient();
            _currentStatus=HC_NONE;
            _currentUpload.reset();
            _currentRaw.reset();
            ++idleConnectionsDropped;
        }
        WebServer::handleClient();
    }
};
PortalWebServer portalWeb(80);
DNSServer portalDns;
String portalName, portalPassword, portalToken;
uint32_t portalStarted=0;
bool portalCloseRequested=false, webStarted=false;
bool lanWifiQueued=false;
constexpr uint32_t kPortalDurationMs=10UL*60*1000;
// Public setup password for easy entry. Portal is time-limited.

struct WebControlStatus {
    bool enabled, fresh, pedalling, busy, owner;
    uint8_t program;
    const char* state;
};
struct WebLiveStatus {
    bool fresh;
    unsigned watts, rpm, pulse, speed;
    uint32_t ageMs;
    DaumRunData run;
};
WebLiveStatus webLiveStatus();
daum::TrainingHistory trainingHistory;
void serviceTrainingHistory() {
    // Capture in the main loop, not in an HTTP handler or browser timer.
    static uint32_t lastSecond=UINT32_MAX;
    const uint32_t now=uint32_t(esp_timer_get_time()/1000000);
    if (now==lastSecond) return;
    lastSecond=now;
    const auto live=webLiveStatus();
    const auto& r=live.run;
    trainingHistory.capture(now,live.fresh,r.person,r.elapsedSeconds,
        live.fresh && r.pedalling && r.valid(InvalidRpm) && live.rpm>0,
        r.valid(InvalidPower) ? uint16_t(live.watts) : daum::TrainingHistory::missingWatts,
        r.valid(InvalidPulse) && live.pulse ? uint8_t(live.pulse) : daum::TrainingHistory::missingByte,
        r.valid(InvalidRpm) ? uint8_t(live.rpm) : daum::TrainingHistory::missingByte);
}
const char* webCockpitName();
int webCockpitType();
unsigned webRunLength();
bool webWritesSupported();
daum::TrainingProfile webTrainingProfile();
unsigned webEstimatedSpeed();
struct WebSerialStatus {
    bool enabled, active, discovered, fresh, hasRun, hasError;
    uint32_t runAgeMs, errorAgeMs, errorCount;
    const char* error;
    const char* frame;
};
WebSerialStatus webSerialStatus();
bool webPeerControls(uint16_t handle);
bool retryWebSerial();
const char* diagnosticBlockReason();
void stopForWebUpdate();
void resumeAfterWebUpdate();
bool webUpdatePrepared();
bool prepareWebUpdate();
void cancelWebUpdatePreparation();
WebControlStatus webControlStatus();
daum::UpdateGate webUpdateGate() {
    const auto st=webControlStatus();
    return {otaUpdating,st.busy||wifiProvisioning||lanWifiQueued,st.fresh,st.pedalling,st.owner,
            unsigned(NimBLEDevice::getServer()->getConnectedCount())};
}
const char* webUpdateBlockMessage(daum::UpdateBlock block) {
    switch (block) {
        case daum::UpdateBlock::Updating: return "Firmware-Update läuft bereits.";
        case daum::UpdateBlock::Busy: return "Cockpit-Vorgang läuft. Bitte kurz warten.";
        case daum::UpdateBlock::Moving: return "Bitte aufhören zu treten und Stillstand abwarten.";
        case daum::UpdateBlock::Unknown: return "Cockpit-Status unklar. Training beenden und Apps manuell trennen.";
        case daum::UpdateBlock::Owner: return "Die Trainingssteuerung wird bei der Installation freigegeben.";
        case daum::UpdateBlock::Peers: return "Bluetooth wird bei der Installation getrennt.";
        default: return "Bereit für die Installation.";
    }
}
bool setControlEnabled(bool enable);
bool queueProgram(unsigned program);
bool requestDaumDiagnostics();
bool requestDaumPersonBlock(uint8_t op, uint8_t block);
bool requestDaumPersonData();
bool personTestCaptureAvailable();
bool personTestSwitchAvailable();
bool webPersonSwitchBusy();
const char* webPersonSwitchReason();
unsigned webPersonTestMask();
const char* webPersonTestState();
bool capturePersonTest(unsigned slot);
bool queuePersonTest(unsigned from,unsigned target);
const daum::PersonProbe& webPersonProbe();
bool webPersonProbeCurrent();
bool personProbeCanBackup();
bool personProbeCanSend();
bool personProbeCanRestore();
bool backupPersonProbe(unsigned slot);
bool discardPersonProbe();
bool queuePersonProbe(unsigned from,unsigned target,bool restore,unsigned height);
const uint8_t* webPersonData();
uint8_t webPersonDataMask();
uint8_t webPersonDataId();
const DiagnosticResult* webDiagnostics();
const DiagnosticResult& webPersonBlock();
bool webDiagnosticsBusy();
uint8_t webPersonBlockOp();
uint8_t webPersonBlockNumber();
uint8_t webPersonBlockId();
String controlToken;
struct WebFitnessStatus {
    bool available, busy, canSave;
    int person, actual, rpm, pulse, confirmed, requested, maximum, adjustmentBase;
    const char* message;
};
WebFitnessStatus webFitnessStatus();
bool fitnessStartBusy();
bool fitnessStartTraining(unsigned person,unsigned watts,unsigned pulse);
void fitnessReadDefaults();
int fitnessDefaultWatts();
int fitnessDefaultPulse();
const char* fitnessStartReason();
const char* fitnessStartResult();
int effectiveTrainingMaxPower();
int webTemporaryLimitW();
int webTemporaryLimitPulse();
bool fitnessCanSelectManualProgram();
bool fitnessSelectManualProgram();
bool fitnessTarget(unsigned person,int stage,int adjustment);
bool queueWebPowerAdjustment(unsigned person,unsigned program,unsigned base,int adjustment);
int webLastCardioPowerAck();
int webPowerLimitReference();
int webDisplayWattLimit();
int webProfileReferenceWatts();
int webProfileReferencePulse();
int webProfileReferenceCardio();
int webDisplayCardioTarget();

bool queueClock(unsigned year,unsigned month,unsigned day,unsigned hour,unsigned minute,unsigned second,bool automatic=false);
void serviceStartupClock();
bool startupClockWriting();
const char* startupClockState();
bool cockpitBatteryHint();
uint8_t clockSettings=daum::defaultClockSettings;
bool clockSettingsChanged=false;
std::atomic<bool> clockNtpSynced{false};
bool clockNtpStarted=false;
void clockSynced(struct timeval*) { clockNtpSynced.store(true); }
bool autoClockEnabled() { return clockSettings&daum::autoClockEnabledBit; }
unsigned clockZone() { return clockSettings&0x7f; }
void loadClockSettings() {
    Preferences prefs;
    if (prefs.begin("daum-clock",true)) {
        const uint8_t value=prefs.getUChar("settings",daum::defaultClockSettings);
        if (daum::validClockSettings(value)) clockSettings=value;
        prefs.end();
    }
}
bool saveClockSettings(unsigned zone,bool enabled) {
    if (zone>=daum::clockZoneCount || startupClockWriting()) return false;
    const uint8_t value=uint8_t(zone|(enabled ? daum::autoClockEnabledBit : 0));
    if (value==clockSettings) return true;
    Preferences prefs;
    if (!prefs.begin("daum-clock",false)) return false;
    const bool saved=prefs.putUChar("settings",value)==1;
    prefs.end();
    if (!saved) return false;
    clockSettings=value;
    clockSettingsChanged=true; // automatic write only on next boot
    if (clockNtpStarted) {
        setenv("TZ",daum::clockZones[clockZone()].posix,1);
        tzset();
    }
    return true;
}
bool internetClock(daum::CivilClock& clock) {
    const time_t now=time(nullptr);
    struct tm local{};
    if (!clockNtpSynced.load() || now<1704067200 || !localtime_r(&now,&local)) return false;
    clock={unsigned(local.tm_year+1900),unsigned(local.tm_mon+1),unsigned(local.tm_mday),
           unsigned(local.tm_hour),unsigned(local.tm_min),unsigned(local.tm_sec)};
    return daum::validCivilClock(clock);
}
bool queueTrainingLimits(unsigned slot,unsigned watts,unsigned pulse);
bool queueTrainingWattLimit(unsigned slot,unsigned watts);
bool canSetWattLimit();
bool queueGear(unsigned gear);
bool canSetPersonControl();
bool queuePersonPulse(unsigned slot,unsigned pulse);
int webLastPulseAck();
const char* webTrainingPulseState();
int webConfirmedTrainingWatts();
extern const char* personControlState;
bool canWriteNativeSettings();
bool queueNativeSlope(float grade);
bool queueNativeBikeType(unsigned type);
bool acknowledgeNativeReset(bool restarted);
bool webNativeSlopeBlocked();
bool webNativeZeroAnswered();
const char* webNativeState();
const char* webNativeReply();
extern const char* settingState;
bool canWriteSettings();
bool canResetCockpit();
bool queueCockpitReset();
bool canRestartDongle();
const char* cockpitResetReason();
const char* dongleRestartReason();
bool requestDongleRestart();
extern const char* cockpitResetState;
extern const char* profileWriteState;
bool webProfileBusy();
const char* webProfileTrace();
uint32_t webProfileAttempt();
const char* profileWriteBlockReason();
void profileTraceStart();
void profileTraceEvent(const char* event,const uint8_t* bytes=nullptr,size_t count=0);
extern float chipTemperature;
#include "person_profiles.h"
#include "fitness_profiles.h"
void startPortal(bool fromWeb=false);
bool webInitializedInPortal=false;
uint32_t webInitCloseSince=0;


String randomHex(unsigned bytes) {
    String value;
    char pair[3];
    for (unsigned i=0; i<bytes; ++i) {
        snprintf(pair,sizeof(pair),"%02x",unsigned(esp_random() & 0xff));
        value+=pair;
    }
    return value;
}
void restoreWifiAfterAttempt();
void stopPortal() {
    if (!portalActive) return;
    portalDns.stop();
    if (webStarted) { portalWeb.stop(); webStarted=false; }
    WiFi.softAPdisconnect(false);
    if (wifiProvisioning) restoreWifiAfterAttempt();
    portalActive=false;
    WiFi.mode(wifiEnabled ? WIFI_STA : WIFI_OFF);
    portalPassword="";
    portalToken="";
    Serial.println("Setup portal closed");
}
bool portalLocal() {
    return portalWeb.client().localIP()==WiFi.softAPIP() &&
           portalWeb.hostHeader()=="192.168.4.1";
}
bool portalAuthorized() {
    return portalLocal() && portalWeb.hasArg("token") && portalWeb.arg("token")==portalToken;
}
String pendingSsid, pendingPass;
String setupState="idle";
uint32_t provisionStarted=0, connectedAt=0;
uint32_t lanWifiQueuedAt=0;
String scanResult;
bool scanRunning=false;
uint32_t scanFinished=0;

String jsonString(const String& value) {
    String out="\"";
    char escaped[7];
    for (size_t i=0; i<value.length(); ++i) {
        const unsigned char c=value[i];
        if (c=='"' || c=='\\') { out+='\\'; out+=char(c); }
        else if (c<32) {
            snprintf(escaped,sizeof(escaped),"\\u%04x",unsigned(c));
            out+=escaped;
        } else out+=char(c);
    }
    out+='"';
    return out;
}
// The scan is shared with the setup AP and completed in the main loop, even
// when a browser closes the dialog before the asynchronous scan completes.
void collectWifiScan() {
    if (!scanRunning) return;
    const int count=WiFi.scanComplete();
    if (count==WIFI_SCAN_RUNNING) return;
    scanRunning=false;
    scanResult="";
    if (count>=0) {
        String list="[";
        String seen[20];
        unsigned used=0;
        for (int i=0; i<count && used<20; ++i) {
            const String ssid=WiFi.SSID(i);
            if (!ssid.length() || ssid==portalName) continue;
            bool duplicate=false;
            for (unsigned j=0; j<used; ++j) if (seen[j]==ssid) duplicate=true;
            if (duplicate) continue;
            seen[used]=ssid;
            if (used++) list+=',';
            list+=jsonString(ssid);
        }
        list+=']';
        scanResult=list;
        scanFinished=millis();
    }
    WiFi.scanDelete();
}
void sendWifiScan() {
    portalWeb.sendHeader("Cache-Control","no-store");
    if (wifiProvisioning || lanWifiQueued || usbScanStarted) {
        portalWeb.send(409,"application/json","{\"state\":\"busy\"}"); return;
    }
    const bool refresh=portalWeb.hasArg("refresh");
    collectWifiScan();
    if (!scanRunning && (scanResult.length()==0 ||
        (refresh && uint32_t(millis()-scanFinished)>15000))) {
        const int result=WiFi.scanNetworks(true,true);
        scanRunning=(result==WIFI_SCAN_RUNNING || result>=0);
        if (!scanRunning) {
            portalWeb.send(503,"application/json","{\"state\":\"error\"}"); return;
        }
        collectWifiScan();
    }
    if (scanRunning) {
        portalWeb.send(200,"application/json","{\"state\":\"scanning\"}"); return;
    }
    if (!scanResult.length()) {
        portalWeb.send(503,"application/json","{\"state\":\"error\"}"); return;
    }
    portalWeb.send(200,"application/json","{\"state\":\"ready\",\"networks\":"+scanResult+"}");
}
void portalScan() {
    if (!portalLocal() || !portalActive) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    sendWifiScan();
}
void restoreWifiAfterAttempt() {
    wifiProvisioning=false;
    lanWifiQueued=false;
    WiFi.disconnect(false,false);
    WiFi.setAutoReconnect(true);
    if (wifiEnabled && wifiConfigured()) connectWifi();
    pendingSsid=""; pendingPass="";
}
void serviceProvisioning() {
    if (!wifiProvisioning) return;
    if (uint32_t(millis()-provisionStarted)>=1000 && WiFi.status()==WL_CONNECTED &&
        WiFi.SSID()==pendingSsid && WiFi.localIP()!=IPAddress(0,0,0,0)) {
        Preferences prefs;
        bool ok=prefs.begin("daum-ota",false);
        if (ok) {
            ok=prefs.putBool("enabled",false)>0;
            ok=(prefs.putString("ssid",pendingSsid)>0) && ok;
            ok=(prefs.putString("wifi-pass",pendingPass)>0) && ok;
            if (ok) ok=prefs.putBool("enabled",true)>0;
            if (!ok) {
                // Best-effort restore on a storage error. Runtime credentials
                // have not yet been replaced.
                prefs.putString("ssid",otaSsid);
                prefs.putString("wifi-pass",otaWifiPassword);
                prefs.putBool("enabled",wifiEnabled);
            }
            prefs.end();
        }
        if (!ok) {
            setupState="storage_error";
            restoreWifiAfterAttempt();
            return;
        }
        otaSsid=pendingSsid; otaWifiPassword=pendingPass;
        pendingSsid=""; pendingPass="";
        wifiEnabled=true; wifiProvisioning=false;
        WiFi.setAutoReconnect(true);
        setupState="connected";
        connectedAt=millis();
        Serial.print("WiFi connected: "); Serial.println(WiFi.localIP());
    } else if (uint32_t(millis()-provisionStarted)>40000) {
        setupState="failed";
        restoreWifiAfterAttempt();
    }
}
void portalSetupStatus() {
    if (!portalLocal() || !portalActive) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    portalWeb.sendHeader("Cache-Control","no-store");
    const String ip=WiFi.status()==WL_CONNECTED ? WiFi.localIP().toString() : String("");
    portalWeb.send(200,"application/json","{\"state\":"+jsonString(setupState)+",\"ip\":"+jsonString(ip)+"}");
}
bool matchingWebPassword() {
    const String pass=portalWeb.arg("password");
    return pass.length()>=8 && pass.length()<=64 &&
           pass==portalWeb.arg("confirmation");
}
void portalWebInit() {
    if (!portalActive || !portalAuthorized() || webPassword.length()>=8) {
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    if (!matchingWebPassword()) {
        portalWeb.send(400,"text/plain; charset=utf-8",
            "Passwörter müssen übereinstimmen und 8 bis 64 Bytes lang sein.");
        return;
    }
    if (!saveWebPassword(portalWeb.arg("password"))) {
        portalWeb.send(500,"text/plain","NVS write failed"); return;
    }
    webInitializedInPortal=true;
    webInitCloseSince=0;
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(200,"text/html; charset=utf-8",
        "<meta charset='utf-8'><p>Web-Passwort gespeichert.</p><p><a href='/'>Zur Einrichtung</a></p>");
}
#include "web_dashboard.h"

void controlPage();
void configPage();
#include "web_auth.h"
// LAN credentials are submitted only on the existing authenticated station
// connection. No setup AP or password is opened/exposed by this path.
bool lanWifiIdle() {
    const auto gate=webUpdateGate();
    const auto block=daum::updateBlock(gate);
    return !webUpdatePrepared() && (block==daum::UpdateBlock::None || block==daum::UpdateBlock::Peers);
}
bool lanWifiAuthorized() {
    if (!controlAuthorized()) return false;
    if (!controlToken.length() || portalWeb.arg("token")!=controlToken) {
        portalWeb.send(403,"text/plain","Forbidden"); return false;
    }
    return true;
}
void lanWifiScan() {
    if (!lanWifiAuthorized()) return;
    if (portalActive || !lanWifiIdle()) {
        portalWeb.send(409,"text/plain; charset=utf-8","Training und aktive FTMS-App beenden, einen offenen Setup-Hotspot schließen."); return;
    }
    sendWifiScan();
}
void lanWifiSave() {
    if (!lanWifiAuthorized()) return;
    if (portalActive || wifiProvisioning || lanWifiQueued || scanRunning || usbScanStarted || !lanWifiIdle()) {
        portalWeb.send(409,"text/plain; charset=utf-8","WLAN-Wechsel derzeit nicht möglich. Training beenden und laufende Vorgänge abwarten."); return;
    }
    const String ssid=portalWeb.arg("ssid"), pass=portalWeb.arg("wifi");
    if (ssid.length()<1 || ssid.length()>32 || pass.length()<8 || pass.length()>63) {
        portalWeb.send(400,"text/plain; charset=utf-8","WLAN-Name oder Passwort ungültig."); return;
    }
    pendingSsid=ssid; pendingPass=pass;
    lanWifiQueued=true; lanWifiQueuedAt=millis();
    setupState="queued";
    // Acknowledge over the OLD network before taking it down.
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(202,"text/plain; charset=utf-8","WLAN-Wechsel vorgemerkt.");
}
void serviceLanWifiChange() {
    if (!lanWifiQueued || uint32_t(millis()-lanWifiQueuedAt)<750) return;
    lanWifiQueued=false;
    if (!lanWifiIdle() || portalActive || !wifiEnabled || WiFi.status()!=WL_CONNECTED) {
        pendingSsid=""; pendingPass=""; setupState="cancelled"; return;
    }
    if (otaReady) { ArduinoOTA.end(); otaReady=false; }
    wifiProvisioning=true;
    setupState="connecting"; connectedAt=0; provisionStarted=millis();
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false,false);
    WiFi.begin(pendingSsid.c_str(),pendingPass.c_str());
}
#include "web_api.h"
#include "web_github_update.h"

#include "web_chart.h"
#include "web_training.h"
#include "web_fitness.h"

#include "web_config.h"

#include "web_actions.h"

void portalPage() {
    const IPAddress local=portalWeb.client().localIP();
    if (wifiEnabled && WiFi.status()==WL_CONNECTED && local==WiFi.localIP() &&
        portalWeb.hostHeader()==WiFi.localIP().toString()) {
        controlPage();
        return;
    }
    if (!portalActive || local!=WiFi.softAPIP()) {
        portalWeb.send(403,"text/plain","Forbidden");
        return;
    }
    if (!portalLocal()) {
        portalWeb.sendHeader("Location","http://192.168.4.1/",true);
        portalWeb.send(302,"text/plain","");
        return;
    }
    String page=F(R"HTML(<!doctype html><html lang="de"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Daum Einrichtung</title><style>
body{font:16px system-ui;max-width:34rem;margin:2rem auto;padding:0 1rem}
input,select,button{box-sizing:border-box;width:100%;padding:.7rem;margin:.4rem 0}
label{display:block;margin-top:1rem}[hidden]{display:none}
</style><h1>Daum Connect</h1><h2>WLAN einrichten</h2>
<form method="post" action="/save" id="setup">
<label>WLAN auswählen<select name="ssid" id="net"><option value="">Wird gesucht …</option></select></label>
<button type="button" id="rescan" tabindex="-1">WLANs erneut suchen</button>
<label id="manualLabel" hidden>WLAN-Name<input name="manual" maxlength="32" autocomplete="off" disabled></label>
<label>WLAN-Passwort<input type="password" name="wifi" minlength="8" maxlength="63" autocomplete="new-password" required></label>
)HTML");
    page+="<input type='hidden' name='token' value='"+portalToken+"'>";
    page+=F(R"HTML(<button>Speichern und verbinden</button></form>
<p id="progress" role="status"></p><script>
const net=document.getElementById('net'), progress=document.getElementById('progress');
const manualLabel=document.getElementById('manualLabel'), manual=manualLabel.querySelector('input');
function manualToggle(){
 const show=net.value==='__manual__';
 manualLabel.hidden=!show; manual.disabled=!show; manual.required=show;
}
net.onchange=manualToggle;
async function scan(refresh=false){
 try{
  const r=await fetch('/scan'+(refresh?'?refresh=1':''));
  if(!r.ok) throw Error();
  const data=await r.json();
  if(data.state==='scanning'){setTimeout(()=>scan(false),1200);return;}
  if(data.state!=='ready') throw Error();
  const previous=net.value; net.replaceChildren(new Option('WLAN auswählen',''));
  data.networks.forEach(n=>net.add(new Option(n,n)));
  net.add(new Option('Andere SSID …','__manual__'));
  if([...net.options].some(o=>o.value===previous)) net.value=previous;
  manualToggle();
 }catch(e){
  net.replaceChildren(new Option('Manuell eingeben','__manual__')); manualToggle();
 }
}
document.getElementById('rescan').onclick=()=>scan(true);
async function status(){
 try{
  const r=await fetch('/setup-status'); if(!r.ok)return;
  const data=await r.json(), s=data.state;
  const messages={connecting:'WLAN-Verbindung wird geprüft …',connected:'WLAN verbunden. IP: '+data.ip+'. Falls noch nötig, Web-Passwort einrichten.',failed:'Verbindung fehlgeschlagen. Passwort prüfen und erneut versuchen.',storage_error:'Speichern fehlgeschlagen.'};
  progress.textContent=messages[s]||'';
  setTimeout(status,2000);
 }catch(e){}
}
scan();status();
</script>)HTML");
    if (webPassword.length()<8) {
        page+=F(R"HTML(<hr><h2>Web-Steuerung einrichten</h2>
<p>Lege ein Passwort für die Anmeldung an der Weboberfläche fest.</p>
<form method="post" action="/web-init">
<label>Web-Passwort<input type="password" name="password" minlength="8" maxlength="64" autocomplete="new-password" required></label>
<label>Passwort wiederholen<input type="password" name="confirmation" minlength="8" maxlength="64" autocomplete="new-password" required></label>
)HTML");
        page+="<input type='hidden' name='token' value='"+portalToken+"'>";
        page+=F("<button>Web-Passwort speichern</button></form>");
    }
    page+=F("<hr><h2>Status</h2>");
    page+="BLE verbunden: "+String(NimBLEDevice::getServer()->getConnectedCount())+" / 2<br>";
    page+="BLE Advertising: "+String(NimBLEDevice::getAdvertising()->isAdvertising() ? "aktiv" : "aus")+"<br>";
    page+="WLAN: "+String(WiFi.status()==WL_CONNECTED ? "verbunden" : "getrennt")+"<br>";
    if (WiFi.status()==WL_CONNECTED) page+="IP: "+WiFi.localIP().toString()+"<br>";
    page+="<p><a href='/'>Status aktualisieren</a></p><form method='post' action='/close'>";
    page+="<input type='hidden' name='token' value='"+portalToken+"'>";
    page+=F("<button>Hotspot schließen</button></form></html>");
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(200,"text/html; charset=utf-8",page);
}
void portalSave() {
    if (!portalAuthorized() || !portalActive) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    if (wifiProvisioning || scanRunning || usbScanStarted) { portalWeb.send(409,"text/plain","Bitte kurz warten."); return; }
    const String manual=portalWeb.arg("manual");
    const String selected=portalWeb.arg("ssid");
    const String ssid=selected=="__manual__" ? manual : selected;
    const String pass=portalWeb.arg("wifi");
    if (ssid.length()<1 || ssid.length()>32 || pass.length()<8 || pass.length()>63) {
        portalWeb.send(400,"text/plain; charset=utf-8","Ungültige Eingabelänge. Zurück und erneut versuchen.");
        return;
    }
    pendingSsid=ssid; pendingPass=pass;
    if (otaReady) { ArduinoOTA.end(); otaReady=false; }
    wifiProvisioning=true;
    setupState="connecting"; connectedAt=0; provisionStarted=millis();
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false,false);
    WiFi.begin(pendingSsid.c_str(),pendingPass.c_str());
    portalWeb.sendHeader("Location","/",true);
    portalWeb.send(303,"text/plain","");
}
void ensureWebServer() {
    static bool routesReady=false;
    if (!routesReady) {
    portalWeb.on("/",HTTP_GET,portalPage);
    portalWeb.on("/control",HTTP_GET,controlPage);
    portalWeb.on("/login",HTTP_GET,[](){ loginPage(); });
    portalWeb.on("/login",HTTP_POST,loginSubmit);
    portalWeb.on("/logout",HTTP_POST,logoutSubmit);
    portalWeb.on("/fitness",HTTP_GET,fitnessPage);
    portalWeb.on("/fitness/action",HTTP_POST,fitnessAction);
    portalWeb.on("/config",HTTP_GET,configPage);
    portalWeb.on("/assets/dashboard.css",HTTP_GET,dashboardStyleAsset);
    portalWeb.on("/assets/config.js",HTTP_GET,configScriptAsset);
    portalWeb.on("/assets/training.js",HTTP_GET,trainingScriptAsset);
    portalWeb.on("/control/action",HTTP_POST,controlAction);
    portalWeb.on("/assets/chart.js",HTTP_GET,chartScriptAsset);
    portalWeb.on("/api/history",HTTP_GET,trainingHistoryApi);
    portalWeb.on("/api/status",HTTP_GET,liveStatusApi);
    portalWeb.on("/update-health",HTTP_GET,updateHealthApi);
    portalWeb.on("/api/diagnostics",HTTP_GET,diagnosticsApi);
    portalWeb.on("/control/firmware",HTTP_POST,webUploadFinish,webUpload);
    portalWeb.on("/control/update/prepare",HTTP_POST,webUpdatePrepare);
    portalWeb.on("/control/update/cancel",HTTP_POST,webUpdateCancel);
    // Online version lookup runs in the browser, not in the control loop.
    portalWeb.on("/control/update/install",HTTP_POST,githubUpdateInstall);
    portalWeb.on("/save",HTTP_POST,portalSave);
    portalWeb.on("/scan",HTTP_GET,portalScan);
    portalWeb.on("/setup-status",HTTP_GET,portalSetupStatus);
    portalWeb.on("/control/wifi/scan",HTTP_POST,lanWifiScan);
    portalWeb.on("/control/wifi/save",HTTP_POST,lanWifiSave);
    portalWeb.on("/web-init",HTTP_POST,portalWebInit);
    portalWeb.on("/control/password",HTTP_POST,controlPassword);
    portalWeb.on("/close",HTTP_POST,[]() {
        if (!portalAuthorized()) { portalWeb.send(403,"text/plain","Forbidden"); return; }
        portalWeb.send(200,"text/plain; charset=utf-8","Hotspot wird geschlossen.");
        portalCloseRequested=true;
    });
    portalWeb.onNotFound([]() {
        if (portalWeb.client().localIP()!=WiFi.softAPIP()) {
            portalWeb.send(404,"text/plain","Not found");
            return;
        }
        portalWeb.sendHeader("Location","http://192.168.4.1/",true);
        portalWeb.send(302,"text/plain","");
    });
    routesReady=true;
    }
    if (!webStarted) {
        const char* headers[]={"X-CSRF-Token","Cookie"};
        portalWeb.collectHeaders(headers,2);
        portalWeb.begin();
        webStarted=true;
    }
}
void startPortal(bool fromWeb) {
    if (portalActive || wifiProvisioning || lanWifiQueued || scanRunning || usbScanStarted) return;
    WiFi.persistent(false);
    if (!WiFi.mode(WIFI_AP_STA)) { Serial.println("Cannot enable setup AP"); return; }
    char name[24];
    snprintf(name,sizeof(name),"Daum-Setup-%06lx",static_cast<unsigned long>(ESP.getEfuseMac() & 0xffffff));
    portalName=name;
    // WiFi radio is enabled above, so esp_random() has hardware entropy.
    portalPassword=randomHex(6);
    portalToken=randomHex(16);
    if (!WiFi.softAP(portalName.c_str(),portalPassword.c_str(),1,false,1)) {
        Serial.println("Cannot start setup AP");
        WiFi.mode(wifiEnabled ? WIFI_STA : WIFI_OFF);
        portalPassword=""; portalToken="";
        return;
    }
    portalActive=true;
    portalStarted=millis();
    portalCloseRequested=false;
    setupState="idle"; scanResult=""; scanRunning=false;
    webInitializedInPortal=false; webInitCloseSince=0;
    portalDns.start(53,"*",WiFi.softAPIP());
    ensureWebServer();
    if (fromWeb) Serial.println("Setup AP opened from web control (10 min)");
    else Serial.println("Setup AP opened (10 min). Use portal info over USB.");
}
void servicePortal() {
    collectWifiScan();
    serviceLanWifiChange();
    serviceProvisioning();
    const bool lanAvailable=wifiEnabled && WiFi.status()==WL_CONNECTED;
    if (lanAvailable && !clockNtpStarted) {
        sntp_set_time_sync_notification_cb(clockSynced);
        configTzTime(daum::clockZones[clockZone()].posix,"at.pool.ntp.org","pool.ntp.org");
        clockNtpStarted=true;
    }
    if (!portalActive && !lanAvailable) {
        if (webStarted) { portalWeb.stop(); webStarted=false; }
        return;
    }
    ensureWebServer();
    if (portalActive) portalDns.processNextRequest();
    portalWeb.handleClient();
    if (portalActive && setupState=="connected") {
        if (WiFi.status()!=WL_CONNECTED) setupState="failed";
        else if (webPassword.length()>=8 && !webInitializedInPortal &&
                 uint32_t(millis()-connectedAt)>=15000)
            portalCloseRequested=true;
    }
    if (portalActive && webInitializedInPortal) {
        if (wifiEnabled && WiFi.status()==WL_CONNECTED) {
            if (!webInitCloseSince) webInitCloseSince=millis();
            else if (uint32_t(millis()-webInitCloseSince)>=15000) portalCloseRequested=true;
        } else webInitCloseSince=0;
    }
    if (portalActive && (portalCloseRequested || uint32_t(millis()-portalStarted)>=kPortalDurationMs))
        stopPortal();
}
bool handlePortalCommand(const char* line) {
    if (strcmp(line,"wifi scan")==0 && scanRunning) {
        Serial.println("WIFI_SCAN_ERROR"); return true;
    }
    if (strcmp(line,"web status")==0) {
        Serial.printf("firmware=%s web=%u portal=%u provisioning=%u heap=%u largest=%u\n",
            kFirmwareVersion,unsigned(webStarted),unsigned(portalActive),unsigned(wifiProvisioning),
            unsigned(ESP.getFreeHeap()),unsigned(ESP.getMaxAllocHeap()));
        return true;
    }
    if (strcmp(line,"portal on")==0) { startPortal(); return true; }
    if (strcmp(line,"portal off")==0) { stopPortal(); return true; }
    if (strcmp(line,"portal info")==0) {
        if (portalActive)
            Serial.printf("Setup AP: %s  Passwort: %s  URL: http://192.168.4.1/\n",
                          portalName.c_str(),portalPassword.c_str());
        else Serial.println("Setup portal inactive");
        return true;
    }
    if (strcmp(line,"wifi off")==0) stopPortal();
    return false;
}
}  // namespace



