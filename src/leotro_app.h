#pragma once

#include <Arduino.h>
#include "daum_classic.h"
#include "daum_commands.h"
#include "daum_programs.h"
#include "c3_ble.h"
#include "wifi_ota.h"
#include "wifi_portal.h"

// LEOTRO V1.1: MCU_RX -> SP3232 R1OUT, MCU_TX -> T1IN.
// UART1 is separate from the USB serial console.
namespace {
constexpr int kRxPin = 4;
constexpr int kTxPin = 10;
constexpr uint32_t kPacketGapMs = 50;
constexpr uint32_t kFrameIdleMs = 30;
constexpr uint32_t kResponseTimeoutMs = 1500;
constexpr uint32_t kPollMs = 1000;

enum class Request { None, Address, Run, Control, Program, Diagnostic, Setting };
constexpr uint8_t diagnosticOps[]={0x10,0x73,0x32,0x61,0x63,0x65};
constexpr size_t diagnosticCount=sizeof(diagnosticOps);
DiagnosticResult diagnostics[diagnosticCount]{}, personBlock{};
int diagnosticStep=-1;
uint8_t diagnosticOp=0, diagnosticBlock=0, personBlockOp=0, personBlockNumber=0, personBlockId=255;
bool diagnosticBusy=false, personRequested=false;
constexpr size_t personDataSize=96;
uint8_t personData[personDataSize]{};
uint8_t personDataMask=0, personDataId=255, personBatchStep=0;
bool personBatch=false;

float chipTemperature=NAN;
bool controlEnabled=false, ftmsAllowed=true;
int owner=-1;
uint32_t lastData=0;
bool hasRunHistory=false, hasLinkError=false;
uint32_t lastRunReceivedAt=0, lastLinkErrorAt=0, linkErrorCount=0;
const char* lastLinkError="Kein Fehler erfasst";
char lastBadFrame[3*32+1]="";
unsigned lastSpeed=0;
DaumRunData latest{};
bool simulation=false;
ftms::Simulation simParams{};
int lastSimPower=-1;
struct ControlJob {
    uint8_t op=0, wire[3]{};
    size_t size=0;
    uint16_t handle=0;
    bool internal=false;
    ftms::Command cmd{};
} job;

bool active = false;
bool enabled = true;
uint32_t retrySince = 0;
constexpr uint32_t kRetryMs = 5000;
bool discovered = false;
Request pending = Request::None;
uint8_t address = 0;
uint8_t rx[32];
size_t rxLength = 0;
bool overflow = false;
uint8_t failures = 0;
uint32_t lastWire = 0;
uint32_t requestAt = 0;
uint32_t lastPoll = 0;
char command[160];
size_t commandLength = 0;
bool commandOverflow = false;
int queuedProgram=-1, requestedProgram=-1;
uint32_t programConfirmSince=0;
const char* programState="Noch kein Wechsel angefordert";
uint8_t settingFrames[2][15]{}, settingSizes[2]{};
unsigned settingCount=0, settingIndex=0;
const char* settingState="Noch keine Einstellung gesendet";

bool freshRunData() {
    return active && lastData && uint32_t(millis()-lastData)<3000;
}
bool webPeerControls(uint16_t handle) { return owner>=0 && owner==handle; }
WebSerialStatus webSerialStatus() {
    const uint32_t now=millis();
    return {enabled,active,discovered,freshRunData(),hasRunHistory,hasLinkError,
            uint32_t(now-lastRunReceivedAt),uint32_t(now-lastLinkErrorAt),
            linkErrorCount,lastLinkError,lastBadFrame};
}
const char* diagnosticBlockReason() {
    if (!enabled) return "RS232-Abfrage wurde gestoppt.";
    if (!freshRunData()) return "Keine aktuellen RS232-Daten vom Cockpit. RS232-Status prüfen.";
    if (latest.pedalling) return "Bitte zuerst das Treten beenden.";
    if (queuedProgram>=0 || requestedProgram>=0 || settingCount)
        return "Eine Cockpit-Einstellung läuft bereits.";
    if (diagnosticBusy) return "Eine Cockpit-Diagnose läuft bereits.";
    return "";
}
bool setControlEnabled(bool enable) {
    if (enable) {
        if (!freshRunData() || latest.pedalling || latest.program!=0 ||
            queuedProgram>=0 || requestedProgram>=0 || diagnosticBusy)
            return false;
        ftmsAllowed=true;
        controlEnabled=true;
    } else {
        ftmsAllowed=false;
        controlEnabled=false; owner=-1; simulation=false; lastSimPower=-1;
        ftStatus(0xff);
    }
    return true;
}
WebControlStatus webControlStatus() {
    return {controlEnabled, freshRunData(), latest.pedalling,
            queuedProgram>=0 || requestedProgram>=0 || pending==Request::Program ||
            pending==Request::Control || diagnosticBusy || settingCount>0,
            owner>=0, latest.program, programState};
}
bool queueProgram(unsigned program) {
    const bool busy=pending==Request::Control || pending==Request::Program ||
                    queuedProgram>=0 || requestedProgram>=0 || diagnosticBusy || settingCount>0;
    if (!selectableDaumProgram(program) ||
        !maySelectDaumProgram(freshRunData(),latest.pedalling,false,false,busy)) return false;
    queuedProgram=static_cast<int>(program);
    // An explicit program change takes priority over an idle FTMS owner.
    // The client must request control again after returning to manual mode.
    if (owner>=0 || simulation) {
        owner=-1; simulation=false; lastSimPower=-1;
        ftStatus(0xff);
    }
    programState="In Warteschlange";
    return true;
}

// Writes require a fresh stopped cockpit and no active FTMS owner.
bool canWriteSettings() {
    return freshRunData() && !latest.pedalling && owner<0 && !diagnosticBusy &&
        queuedProgram<0 && requestedProgram<0 && !settingCount &&
        pending!=Request::Control && pending!=Request::Program && pending!=Request::Setting;
}
bool queueClock(unsigned year, unsigned month, unsigned day,
                unsigned hour, unsigned minute, unsigned second) {
    if (!canWriteSettings() || !daum::validDate(year,month,day) ||
        !daum::validTime(hour,minute,second)) return false;
    const uint8_t date[]={0x64,address,uint8_t(day),uint8_t(month),uint8_t(year-2000)};
    const uint8_t clock[]={0x62,address,uint8_t(second),uint8_t(minute),uint8_t(hour)};
    memcpy(settingFrames[0],date,5); settingSizes[0]=5;
    memcpy(settingFrames[1],clock,5); settingSizes[1]=5;
    settingIndex=0; settingCount=2; settingState="Datum und Uhrzeit vorgemerkt";
    return true;
}
bool queuePerson(unsigned slot, const daum::Profile& profile) {
    if (!canWriteSettings()) return false;
    const size_t size=daum::personCommand(settingFrames[0],address,slot,profile);
    if (!size) return false;
    settingSizes[0]=size; settingIndex=0; settingCount=1;
    personDataMask=0;  // Require a fresh read before another profile write.
    settingState="Person vorgemerkt";
    return true;
}
const DiagnosticResult* webDiagnostics() { return diagnostics; }
const DiagnosticResult& webPersonBlock() { return personBlock; }
bool webDiagnosticsBusy() { return diagnosticBusy; }
uint8_t webPersonBlockOp() { return personBlockOp; }
uint8_t webPersonBlockNumber() { return personBlockNumber; }
uint8_t webPersonBlockId() { return personBlockId; }

#include "daum_diagnostics_service.h"

void printHex(const uint8_t* bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (i) Serial.print(' ');
        if (bytes[i] < 16) Serial.print('0');
        Serial.print(bytes[i], HEX);
    }
    Serial.println();
}

void stopSession() {
    if (queuedProgram>=0 || requestedProgram>=0 || pending==Request::Program)
        programState="Abgebrochen, Cockpit pruefen";
    queuedProgram=-1; requestedProgram=-1;
    if (settingCount) settingState="Abgebrochen, Cockpit prüfen";
    settingCount=0; settingIndex=0;
    memset(settingFrames,0,sizeof(settingFrames));
    if (pending == Request::Control && !job.internal)
        ftReply(job.handle, job.op, ftms::Failed);
    job = {};
    lastData=0;
    simulation=false;
    lastSimPower=-1;
    owner=-1;
    controlEnabled=false;
    active = false;
    invalidatePower();
    discovered = false;
    diagnosticStep=-1;
    diagnosticBusy=false;
    personRequested=false; personBatch=false; personDataMask=0; personDataId=255;
    for (auto& d: diagnostics) d={};
    personBlock={}; personBlockId=255;
    pending = Request::None;
    rxLength = 0;
    overflow = false;
    address = 0;
    failures = 0;
}

bool retryWebSerial() {
    // Reconnect only when there is no current data or FTMS owner.
    if (freshRunData() || owner>=0 || diagnosticBusy || settingCount ||
        queuedProgram>=0 || requestedProgram>=0 || pending==Request::Control) return false;
    stopSession();
    enabled=true; active=true; lastPoll=millis()-kPollMs;
    return true;
}

// Browser updates stop polling and never restore FTMS write access.
bool resumePollingAfterWebUpdate=false;
void stopForWebUpdate() {
    resumePollingAfterWebUpdate=enabled;
    enabled=false;
    stopSession();
}
void resumeAfterWebUpdate() {
    if (resumePollingAfterWebUpdate) {
        enabled=true;
        active=true;
        lastPoll=millis()-kPollMs;
    }
    resumePollingAfterWebUpdate=false;
}
WebLiveStatus webLiveStatus() {
    const bool fresh=freshRunData();
    const unsigned rpm=fresh && latest.pedalling ? latest.rpm : 0;
    return {fresh, rpm ? unsigned(latest.watts) : 0, rpm,
            fresh ? unsigned(latest.pulse) : 0,
            fresh && latest.pedalling ? lastSpeed : 0,
            fresh ? uint32_t(millis()-lastData) : 0,
            latest};
}
void handleCommand() {
    command[commandLength] = '\0';
    if (commandOverflow) {
        Serial.println("Command too long");
    } else if (handlePortalCommand(command)) {
        // Setup portal commands are handled locally.
    } else if (handleWifiCommand(command)) {
        // Provisioning values are deliberately never logged.
    } else if (strcmp(command, "start") == 0) {
        stopSession();
        enabled = true;
        active = true;
        lastPoll = millis() - kPollMs;
        Serial.println("Read-only polling enabled");
    } else if (strcmp(command, "stop") == 0) {
        enabled = false;
        stopSession();
        Serial.println("Polling stopped");
    } else if (strcmp(command, "control on") == 0) {
        if (setControlEnabled(true)) Serial.println("FTMS control enabled (program 0, max 200 W)");
        else Serial.println("Control requires fresh Daum data, program 0 and no program change");
    } else if (strcmp(command, "control off") == 0) {
        setControlEnabled(false);
        Serial.println("FTMS control disabled; existing Daum load is unchanged");
    } else if (strcmp(command, "ble") == 0) {
        Serial.printf("advertising=%u connected=%u control=%u\n",
            NimBLEDevice::getAdvertising()->isAdvertising(),
            NimBLEDevice::getServer()->getConnectedCount(), controlEnabled);
        printBleAdvertisement();
    } else if (strcmp(command, "advertise") == 0) {
        if (NimBLEDevice::getServer()->getConnectedCount() >= kMaxBlePeers)
            Serial.println("BLE connection limit reached");
        else Serial.printf("advertising start=%u\n", NimBLEDevice::getAdvertising()->start());
    } else if (strcmp(command, "status") == 0) {
        Serial.printf("active=%u address=%u pending=%u failures=%u\n",
                      active, address, static_cast<unsigned>(pending), failures);
    } else if (commandLength) {
        Serial.println("Commands: start, stop, status, ble, advertise, control on, control off");
    }
    memset(command,0,sizeof(command));
    commandLength = 0;
    commandOverflow = false;
}

void readConsole() {
    while (Serial.available()) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\n' || c == '\r') {
            if (commandLength || commandOverflow) handleCommand();
        } else if (commandLength < sizeof(command) - 1) {
            command[commandLength++] = c;
        } else {
            commandOverflow = true;
        }
    }
}

#include "daum_transport.h"

#include "ftms_service.h"

#include "daum_scheduler.h"

}  // namespace

void setup() {
    Serial.begin(115200);
    // LEOTRO V1.1 RTS passes through the inverting SP3232 driver.
    // LOW on GPIO0 produces positive RS232 voltage at DB9 pin 7.
    digitalWrite(0, LOW);
    pinMode(0, OUTPUT);
    beginPowerBle();
    Serial1.begin(9600, SERIAL_8N1, kRxPin, kTxPin);
    lastWire = millis();
    active = true;
    lastPoll = millis() - kPollMs;
    beginWifiOta([]() {
        enabled=false;
        stopSession();
    });
    if (!wifiConfigured() || webPassword.length()<12) startPortal();
    Serial.println("LEOTRO C3 Daum BLE bridge. Commands: start, stop, status, ble, advertise, control on, control off");
}

void loop() {
    readConsole();
    if (enabled && !active && uint32_t(millis() - retrySince) >= kRetryMs) {
        active = true;
        lastPoll = millis() - kPollMs;
        Serial.println("Retrying Daum connection");
    }
    static uint32_t lastTemperatureRead=0;
    if (!lastTemperatureRead || uint32_t(millis()-lastTemperatureRead)>=10000) {
        lastTemperatureRead=millis();
        const float value=temperatureRead();
        chipTemperature=isfinite(value) && value>=-40 && value<=125 ? value : NAN;
    }
    serviceBleHistory();
    servicePeerDisconnects();
    serviceBleAdvertising();
    serviceDaum();
    serviceFtms();
    serviceWifiOta();
    servicePortal();
    delay(2);
}


