#pragma once

#include <Arduino.h>
#include "daum_classic.h"
#include "daum_commands.h"
#include "daum_session.h"
#include "daum_person_test.h"
#include "daum_experimental.h"
#include "daum_training.h"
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
constexpr uint32_t kRecoveryMs = 1100;
constexpr uint32_t kResponseTimeoutMs = 1500;
constexpr uint32_t kPollMs = 1000;

enum class Request { None, Address, Identify, Run, Control, Program, Diagnostic, Setting, ProfileRead, TrainingProfile };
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
uint32_t personDataAt=0;
daum::ProfileTransaction profileTx{};
enum class PersonTestPhase : uint8_t { Idle, CaptureRead, CaptureVerify, Preflight, Write, Ack, Verify, Readback, ReadbackVerify };
PersonTestPhase personTestPhase=PersonTestPhase::Idle;
struct PersonTestSnapshot { daum::Profile profile{}; uint32_t at=0; bool valid=false; };
PersonTestSnapshot personTestProfiles[daum::maxPerson+1]{};
uint8_t personTestFrom=255, personTestTo=255, personTestProgram=255;
uint32_t personTestAt=0;
daum::PersonTestLink personTestLink{};
daum::PersonProbe personProbe{};
bool personProbeBackupPending=false;
daum::PersonProbeMode personProbeMode=daum::PersonProbeMode::Normal;
uint8_t currentCockpitIdentity[11]{};
const char* personTestMessage="Personenprofile werden im Stillstand eingelesen.";
bool personTestBusy() { return personTestPhase!=PersonTestPhase::Idle; }
bool personTestSerialBusy() { return personTestBusy() && personTestPhase!=PersonTestPhase::Readback && personTestPhase!=PersonTestPhase::CaptureRead; }
void cancelPersonTest(const char* message, bool invalidate=false) {
    if (personTestBusy() || invalidate) { personTestMessage=message; personTestPhase=PersonTestPhase::Idle; personProbeMode=daum::PersonProbeMode::Normal; personProbeBackupPending=false; }
    if (invalidate) {
        for (auto& snapshot:personTestProfiles) snapshot={};
        personTestLink.clear();
    }
}
enum class FitnessStartPhase : uint8_t { Idle, Program, Profile };
FitnessStartPhase fitnessStartPhase=FitnessStartPhase::Idle;
uint8_t fitnessStartPerson=255;
unsigned fitnessStartWatts=0, fitnessStartPulse=0;
bool fitnessStartAcked=false, fitnessStartVerified=false;
uint32_t fitnessStartAt=0;
const char* fitnessStartState="";
bool fitnessStartBusy() { return fitnessStartPhase!=FitnessStartPhase::Idle; }
int temporaryPowerLimit=-1; // RAM only, -1 = no acknowledged temporary limit
int temporaryPulseLimit=-1;
uint8_t temporaryLimitPerson=255, temporaryLimitProgram=255;
void clearTemporaryLimits() {
    temporaryPowerLimit=temporaryPulseLimit=-1; temporaryLimitPerson=temporaryLimitProgram=255;
}

daum::TrainingProfile trainingProfile{}, trainingProfileCandidate{};
daum::ProfileReferences profileReferences{}, profileReferenceCandidate{};
bool trainingProfileAttempted=false, trainingProfileAwaitRun=false;
uint8_t trainingProfileReadSlot=255;
uint32_t trainingProfileAttemptAt=0;
void clearTrainingProfile() {
    trainingProfile={}; trainingProfileCandidate={};
    profileReferences={}; profileReferenceCandidate={};
    trainingProfileAttempted=false; trainingProfileAwaitRun=false;
    trainingProfileReadSlot=255;
}

int webTemporaryLimitW() { return temporaryPowerLimit; }
int webTemporaryLimitPulse() { return temporaryPulseLimit; }
int effectiveTrainingMaxPower() {
    return temporaryPowerLimit>=0 ? (temporaryPowerLimit ? temporaryPowerLimit : daum::maxPowerW) :
        trainingProfile.effectiveMaxPower();
}
float chipTemperature=NAN;
bool controlEnabled=false, ftmsAllowed=true;
int owner=-1;
int fitnessPerson=-1, fitnessProgram=-1, fitnessQueued=-1, fitnessConfirmed=-1, fitnessQueuedBase=-1;
uint8_t fitnessMismatchSamples=0;
const char* fitnessMessage="Intensität wählen.";
void clearFitness(const char* reason) {
    fitnessPerson=fitnessProgram=-1; fitnessQueued=-1; fitnessConfirmed=-1;
    fitnessQueuedBase=-1; fitnessMismatchSamples=0;
    fitnessMessage=reason;
}
uint32_t lastData=0;
bool hasRunHistory=false, hasLinkError=false;
uint32_t lastRunReceivedAt=0, lastLinkErrorAt=0, linkErrorCount=0;
const char* lastLinkError="Kein Fehler erfasst";
char lastBadFrame[3*32+1]="";
unsigned lastSpeed=0;
DaumRunData latest{};
void observeFitnessPower(const DaumRunData& data);
void recordFitnessPowerAck(unsigned person,unsigned program,int watts);
bool simulation=false;
ftms::Simulation simParams{};
int lastSimPower=-1;
struct ControlJob {
    uint8_t op=0, wire[3]{};
    size_t size=0;
    uint16_t handle=0;
    bool internal=false, fitnessWeb=false;
    ftms::Command cmd{};
} job;

bool active = false;
bool enabled = true;
uint32_t retrySince = 0;
constexpr uint32_t kRetryMs = 5000;
bool discovered = false;
bool identityAttempted=false, identityValid=false;
constexpr uint8_t kIdentifyAttempts=3;
uint8_t identifyFailures=0;
uint8_t cockpitType=0;
uint8_t learnedRunBytes=0;
uint32_t recoveryAt=0;
bool recovering=false;
bool profileReadbackPending=false;
uint8_t profileReadbackSlot=255;
daum::TrainingPhase trainingPhase=daum::TrainingPhase::Idle;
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
daum::StartupClockPhase startupClockPhase=daum::StartupClockPhase::Waiting;
const char* clockStartupMessage="";
bool clockBatterySuspect=false, clockRunRequested=false;
uint32_t clockReadStarted=0;
bool startupClockWriting() { return startupClockPhase==daum::StartupClockPhase::Writing; }
const char* startupClockState() { return clockStartupMessage; }
bool cockpitBatteryHint() { return clockBatterySuspect; }
void finishStartupClock(const char* message) {
    startupClockPhase=daum::StartupClockPhase::Done;
    clockStartupMessage=message;
}
bool clockSettingQueued() { return settingCount && settingFrames[0][0]==0x64; }

const char* profileWriteState="";
// Local, bounded trace of the last authenticated write attempt. No NVS,
// no background collection and no connection credentials are recorded.
char profileTrace[1800]{};
size_t profileTraceUsed=0;
uint32_t profileTraceAt=0, profileAttempt=0;
bool webProfileBusy() { return profileTx.busy(); }
const char* webProfileTrace() { return profileTrace; }
uint32_t webProfileAttempt() { return profileAttempt; }
void profileTraceStart() {
    ++profileAttempt; profileTraceUsed=0; profileTrace[0]='\0'; profileTraceAt=millis();
}
void profileTraceEvent(const char* event,const uint8_t* bytes,size_t count) {
    if (profileTraceUsed>=sizeof(profileTrace)-1) return;
    auto append=[&](const char* value) {
        const size_t available=sizeof(profileTrace)-1-profileTraceUsed;
        const size_t n=strlen(value)<available ? strlen(value) : available;
        memcpy(profileTrace+profileTraceUsed,value,n);
        profileTraceUsed+=n; profileTrace[profileTraceUsed]='\0';
    };
    char prefix[24]; snprintf(prefix,sizeof(prefix),"%lu ms ",static_cast<unsigned long>(millis()-profileTraceAt));
    append(prefix); append(event);
    if (bytes) {
        for (size_t i=0;i<count && i<32;++i) {
            char hex[4]; snprintf(hex,sizeof(hex)," %02X",unsigned(bytes[i])); append(hex);
        }
    }
    append("\n");
}
// Persist the slope interlock before transmission so a dongle reboot cannot
// silently re-enable bridge-driven Watt control after an ambiguous native write.
bool nativeSlopeBlocked=false;
bool nativeRunRequested=false, cockpitResetRunRequested=false;
bool cockpitResetReconnect=false, cockpitResetConfirmed=false;
const char* cockpitResetState="";
bool dongleRestartPending=false;
uint32_t dongleRestartAt=0;
bool nativeZeroAnswered=false;
const char* nativeState="Noch kein nativer Befehl gesendet";
char nativeReply[3*6+1]="";
bool saveNativeSlopeBlock(bool blocked) {
    Preferences prefs;
    if (!prefs.begin("daum-native",false)) return false;
    const bool ok=prefs.putBool("slope-lock",blocked)==1;
    prefs.end();
    if (ok) nativeSlopeBlocked=blocked;
    return ok;
}
void loadNativeSlopeBlock() {
    Preferences prefs;
    if (!prefs.begin("daum-native",false)) {
        nativeSlopeBlocked=true;
        nativeState="NVS nicht verfügbar, FTMS-Steuerung gesperrt";
        return;
    }
    nativeSlopeBlocked=prefs.isKey("slope-lock") && prefs.getBool("slope-lock",true);
    prefs.end();
    if (nativeSlopeBlocked)
        nativeState="Native Steigung möglicherweise aktiv, zuerst 0 % übertragen";
}
bool cockpitResetQueued() {
    return settingCount && settingFrames[settingIndex][0]==0x12;
}
bool nativeSettingQueued() {
    return settingCount && daum::nativeSetting(settingFrames[settingIndex][0]);
}
void captureNativeReply() {
    nativeReply[0]=0;
    const size_t count=rxLength<6 ? rxLength : 6;
    for (size_t i=0;i<count;++i)
        snprintf(nativeReply+i*3,sizeof(nativeReply)-i*3,i+1<count ? "%02X " : "%02X",unsigned(rx[i]));
}
bool webNativeSlopeBlocked() { return nativeSlopeBlocked; }
bool webNativeZeroAnswered() { return nativeZeroAnswered; }
const char* webNativeState() { return nativeState; }
const char* webNativeReply() { return nativeReply; }
int expectedGear=-1;
uint8_t gearProgram=0, pulsePerson=0, pulseProgram=0;
bool pulseRunRequested=false;
int lastPulseAck=-1; // read-only UI reference, cleared on context changes
const char* personControlState="";
uint32_t gearConfirmAt=0;

bool freshRunData() {
    return active && lastData && uint32_t(millis()-lastData)<3000;
}
const char* webTrainingPulseState() {
    return freshRunData() && latest.program==pulseProgram && latest.person==pulsePerson ? personControlState : "";
}
int webLastPulseAck() {
    return freshRunData() && latest.program==pulseProgram && latest.person==pulsePerson ? lastPulseAck : -1;
}
int webConfirmedTrainingWatts() {
    return freshRunData() && latest.program==0 && fitnessProgram==0 && latest.person==fitnessPerson ? fitnessConfirmed : -1;
}
bool writeCapable() {
    return identityValid && daum::cockpit(cockpitType).modernTrs &&
           learnedRunBytes==19 && latest.controlMeasurementsValid();
}
bool serialReady() {
    return !recovering && pending==Request::None && uint32_t(millis()-lastWire)>=kPacketGapMs;
}
const char* webCockpitName() {
    return identityValid ? daum::cockpit(cockpitType).name : "Noch nicht erkannt";
}
int webCockpitType() { return identityValid ? int(cockpitType) : -1; }
unsigned webRunLength() { return learnedRunBytes; }
bool webWritesSupported() { return writeCapable(); }
daum::TrainingProfile webTrainingProfile() { return trainingProfile; }
unsigned webEstimatedSpeed() {
    if (!freshRunData() || !writeCapable() || !daum::distanceProgram(latest.program) || latest.gear<daum::minGear || latest.gear>daum::maxGear) return 0;
    return latest.pedalling ? daum::estimatedSpeedDeciKmh(latest.rpm,latest.gear) : 0;
}
void releaseControl() {
    // Drop queued requests from the lost ownership epoch. Never send these
    // after a fresh control request or after RS232 recovery.
    if (ftQueue) {
        FtEvent event{};
        const UBaseType_t count=uxQueueMessagesWaiting(ftQueue);
        for (UBaseType_t i=0;i<count && xQueueReceive(ftQueue,&event,0)==pdTRUE;++i)
            ftReply(event.handle,event.length ? event.bytes[0] : 0,ftms::NotPermitted);
    }
    controlEnabled=false; owner=-1; simulation=false; lastSimPower=-1;
    trainingPhase=daum::TrainingPhase::Idle;
    ftStatus(0xff); ftTraining(1);
}
bool settingBusy() { return settingCount || profileTx.busy() || expectedGear>=0 || personTestSerialBusy(); }
void cancelProfile(const char* reason) {
    profileTraceEvent(reason);
    profileTx.clear(); settingCount=0; settingIndex=0;
    memset(settingFrames,0,sizeof(settingFrames)); personDataMask=0; personDataAt=0;
    profileWriteState=settingState=reason;
}
bool webPeerControls(uint16_t handle) { return owner>=0 && owner==handle; }
WebSerialStatus webSerialStatus() {
    const uint32_t now=millis();
    return {enabled,active,discovered,freshRunData(),hasRunHistory,hasLinkError,
            uint32_t(now-lastRunReceivedAt),uint32_t(now-lastLinkErrorAt),
            linkErrorCount,lastLinkError,lastBadFrame};
}
const char* diagnosticBlockReason() {
    if (fitnessStartBusy()) return "Fitness+-Trainingsstart läuft.";
    if (!enabled) return "RS232-Abfrage wurde gestoppt.";
    if (!freshRunData()) return "Keine aktuellen RS232-Daten vom Cockpit. RS232-Status prüfen.";
    if (!daum::stationary(latest)) return "Bitte zuerst das Treten beenden.";
    if (queuedProgram>=0 || requestedProgram>=0 || settingBusy())
        return "Eine Cockpit-Einstellung läuft bereits.";
    if (diagnosticBusy) return "Eine Cockpit-Diagnose läuft bereits.";
    if (fitnessQueued>=0 || pending==Request::Control) return "Cockpit-Schreibvorgang läuft.";
    return "";
}
bool setControlEnabled(bool enable) {
    if (enable) {
        if (nativeSlopeBlocked || !writeCapable() || !freshRunData() || !daum::stationary(latest) || latest.program!=0 ||
            queuedProgram>=0 || requestedProgram>=0 || diagnosticBusy || settingBusy())
            return false;
        ftmsAllowed=true;
        controlEnabled=true;
    } else {
        ftmsAllowed=false;
        releaseControl();
    }
    return true;
}
WebControlStatus webControlStatus() {
    return {controlEnabled, freshRunData(), !daum::stationary(latest),
            fitnessStartBusy() || queuedProgram>=0 || requestedProgram>=0 || pending==Request::Program ||
            pending==Request::Control || diagnosticBusy || settingBusy() || fitnessQueued>=0,
            owner>=0, latest.program, programState};
}
bool queueProgram(unsigned program) {
    const bool busy=fitnessStartBusy() || pending==Request::Control || fitnessQueued>=0 || pending==Request::Program ||
                    queuedProgram>=0 || requestedProgram>=0 || diagnosticBusy || settingBusy();
    if (!writeCapable() || !selectableDaumProgram(program) ||
        !maySelectDaumProgram(freshRunData(),!daum::stationary(latest),false,false,busy)) return false;
    queuedProgram=static_cast<int>(program);
    // An explicit program change takes priority over an idle FTMS owner.
    // The client must request control again after returning to manual mode.
    if (owner>=0 || simulation) {
        releaseControl();
    }
    programState="In Warteschlange";
    return true;
}

// Writes require a fresh stopped cockpit and a free serial write path.
bool canWriteSettings() {
    return !fitnessStartBusy() && writeCapable() && freshRunData() && daum::stationary(latest) && fitnessQueued<0 && !diagnosticBusy &&
        queuedProgram<0 && requestedProgram<0 && !settingBusy() &&
        pending!=Request::Control && pending!=Request::Program && pending!=Request::Setting;
}
bool personTestSafe() {
    return !otaUpdating && !webUpdatePrepared() && !dongleRestartPending &&
        !recovering && !personTestLink.waiting && cockpitType==0x2a && writeCapable() && freshRunData() &&
        daum::stationary(latest) && latest.person>=1 && latest.person<=daum::maxPerson &&
        enabled && !nativeSlopeBlocked && owner<0 && !simulation &&
        trainingPhase!=daum::TrainingPhase::Running && trainingPhase!=daum::TrainingPhase::Paused &&
        (!ftQueue || !uxQueueMessagesWaiting(ftQueue));
}
bool personTestSnapshotValid(unsigned slot) {
    return slot>=1 && slot<=daum::maxPerson && !personProbe.excludes(slot) && personTestProfiles[slot].valid &&
        uint32_t(millis()-personTestProfiles[slot].at)<=daum::personTestProfileMs;
}
unsigned webPersonTestMask() {
    unsigned mask=0;
    for (unsigned slot=1;slot<=daum::maxPerson;++slot)
        if (personTestSnapshotValid(slot)) mask|=1u<<slot;
    return mask;
}
const char* webPersonTestState() { return personTestMessage; }
bool personTestCaptureAvailable() {
    return personTestSafe() && canWriteSettings() && !personTestBusy() && !personProbe.excludes(latest.person) && temporaryPowerLimit<0 && temporaryPulseLimit<0;
}
bool capturePersonTest(unsigned slot) {
    if (!personTestCaptureAvailable() || slot!=latest.person || !requestDaumPersonData()) return false;
    personTestProfiles[slot]={}; // do not reuse a profile whose refresh failed
    personTestFrom=uint8_t(slot); personTestAt=millis();
    personTestPhase=PersonTestPhase::CaptureRead;
    personTestMessage="Profil wird neu gelesen und geprüft …";
    return true;
}
void finishPersonTestCapture() {
    daum::Profile snapshot{};
    memcpy(snapshot.values,personData+8,daum::profileFields);
    const unsigned slot=personTestFrom;
    if (slot!=latest.person || personDataId!=slot || personDataMask!=63 ||
        uint32_t(millis()-personDataAt)>30000 || !daum::validProfile(snapshot)) {
        cancelPersonTest("Profil nicht vollständig oder plausibel. Erneut lesen.",false);
        return;
    }
    if (personTestLink.identified && !personTestLink.matches(currentCockpitIdentity)) {
        cancelPersonTest("Cockpit-Identität geändert. Profile erneut vormerken.",true);
        return;
    }
    personTestLink.bind(currentCockpitIdentity);
    if (personProbeBackupPending) {
        const bool ok=personProbe.prepare(slot,currentCockpitIdentity,snapshot);
        if (ok) personTestProfiles[slot]={};
        cancelPersonTest(ok ? "Testprofil gelesen und Original gesichert." : "Testprofil konnte nicht gesichert werden.",false);
        return;
    }
    personTestProfiles[slot].profile=snapshot;
    personTestProfiles[slot].at=millis();
    personTestProfiles[slot].valid=true;
    cancelPersonTest("Personenprofil eingelesen.",false);
}
bool personTestSwitchAvailable() {
    return personTestSafe() && canWriteSettings() && !personTestBusy() &&
        personTestLink.matches(currentCockpitIdentity);
}
bool webPersonSwitchBusy() { return personTestBusy(); }
const char* webPersonSwitchReason() {
    if (personTestBusy()) return "Cockpit-Vorgang läuft. Bitte warten.";
    if (!freshRunData() || personTestLink.waiting) return "Cockpit-Verbindung abwarten. Programmeinstellungen am Cockpit abschließen.";
    if (!writeCapable() || cockpitType!=0x2a) return "Personenwechsel nur am unterstützten 8008 TRS.";
    if (latest.person<1 || latest.person>daum::maxPerson) return "Zuerst Person 1–4 am Cockpit auswählen.";
    if (!daum::stationary(latest)) return "Zum Personenwechsel zuerst aufhören zu treten.";
    if (owner>=0 || simulation || trainingPhase==daum::TrainingPhase::Running || trainingPhase==daum::TrainingPhase::Paused)
        return "FTMS-Training zuerst beenden.";
    if (!personTestSafe() || !canWriteSettings()) return "Cockpit-Vorgang läuft oder Schreibzugriff nicht verfügbar.";
    if (!personTestLink.matches(currentCockpitIdentity)) return "Personenprofil wird eingelesen.";
    return "";
}
bool queuePersonTest(unsigned from,unsigned target) {
    if (!personTestSwitchAvailable() || latest.person!=from || from==target ||
        !personTestSnapshotValid(target)) return false;
    personTestFrom=uint8_t(from); personTestTo=uint8_t(target); personTestProgram=latest.program;
    personTestAt=millis(); personTestPhase=PersonTestPhase::Preflight;
    personTestMessage="Personenwechsel wird vorbereitet …";
    return true;
}
// Diagnostic only. Require a newly verified inactive-test backup, and the same cockpit.
bool personProbeReady() {
    return personTestSafe() && canWriteSettings() && !personTestBusy() &&
        temporaryPowerLimit<0 && temporaryPulseLimit<0 && identityValid;
}
const daum::PersonProbe& webPersonProbe() { return personProbe; }
bool webPersonProbeCurrent() {
    return personProbe.slot && identityValid && personProbe.matches(currentCockpitIdentity) &&
        freshRunData() && latest.person==personProbe.slot && personDataId==personProbe.slot &&
        personDataMask==63 && uint32_t(millis()-personDataAt)<=30000;
}
bool personProbeCanBackup() {
    return personProbeReady() && !personProbe.armed && latest.person>=3 && personTestCaptureAvailable();
}
bool personProbeCanSend() {
    return personProbeReady() && personProbe.canProbe(latest.person,currentCockpitIdentity);
}
bool personProbeCanRestore() {
    return personProbeReady() && personProbe.canRestore(latest.person,currentCockpitIdentity);
}
bool discardPersonProbe() {
    if (personTestBusy() || !personProbe.armed || personProbe.sent) return false;
    personProbe={}; return true;
}
bool backupPersonProbe(unsigned slot) {
    if (!personProbeCanBackup() || latest.person!=slot) return false;
    if (!capturePersonTest(slot)) return false;
    personProbeBackupPending=true;
    return true;
}
bool queuePersonProbe(unsigned from,unsigned target,bool restore,unsigned height) {
    if (latest.person!=from || target!=personProbe.slot ||
        !(restore ? personProbeCanRestore() : personProbeCanSend())) return false;
    if (!restore && !personProbe.setHeight(height)) return false;
    if (restore && webPersonProbeCurrent()) {
        daum::Profile current{}; memcpy(current.values,personData+8,daum::profileFields);
        if (daum::profileSame(current,personProbe.original)) {
            personProbe.record(current,daum::PersonProbeMode::Restore);
            personTestMessage="Originalprofil bereits vorhanden. Kein Schreibbefehl gesendet.";
            return true;
        }
    }
    personTestLink.bind(currentCockpitIdentity);
    personProbeMode=restore ? daum::PersonProbeMode::Restore : daum::PersonProbeMode::Probe;
    personTestFrom=uint8_t(from); personTestTo=uint8_t(target); personTestProgram=latest.program;
    personTestAt=millis(); personTestPhase=PersonTestPhase::Preflight;
    personTestMessage=restore ? "Originalprofil wird wiederhergestellt." : "Testprofil wird vorbereitet.";
    return true;
}
bool personTestTargetValid() {
    if (personProbeMode==daum::PersonProbeMode::Normal) return personTestSnapshotValid(personTestTo);
    return personProbe.armed && personProbe.slot==personTestTo && personProbe.matches(currentCockpitIdentity) &&
        temporaryPowerLimit<0 && temporaryPulseLimit<0 &&
        (personProbeMode==daum::PersonProbeMode::Restore ? personTestFrom==personTestTo :
            (!personProbe.sent));
}
const daum::Profile& personTestPayload() {
    if (personProbeMode==daum::PersonProbeMode::Probe) return personProbe.modified;
    if (personProbeMode==daum::PersonProbeMode::Restore) return personProbe.original;
    return personTestProfiles[personTestTo].profile;
}
void finishPersonTestReadback(const DaumRunData& data) {
    daum::Profile observed{};
    memcpy(observed.values,personData+8,daum::profileFields);
    const bool complete=data.person==personTestTo && personDataId==personTestTo && personDataMask==63;
    const bool ok=complete && daum::profileSame(observed,personTestPayload());
    if (personProbeMode!=daum::PersonProbeMode::Normal) {
        const auto mode=personProbeMode;
        if (complete) personProbe.record(observed,mode);
        if (mode==daum::PersonProbeMode::Probe) {
            cancelPersonTest(complete ? "Testprofil zurückgelesen. Originalwerte und Testwerte vergleichen." :
                "Testprofil nicht vollständig gelesen. Am Cockpit prüfen.",false);
        } else {
            cancelPersonTest(ok ? "Originalprofil vollständig zurückgelesen. Dauerhafte Werte am Cockpit prüfen." :
                "Wiederherstellung nicht bestätigt. Originaldaten sichern und Cockpit prüfen.",!ok);
        }
        return;
    }
    if (ok) personTestProfiles[personTestTo].at=millis();
    cancelPersonTest(ok ? "Person bestätigt. Alle 12 Profilfelder unverändert zurückgelesen." :
        "Profil oder Person weicht ab. Bitte Personendaten am Cockpit prüfen.",!ok);
}
bool canSetWattLimit() {
    return !otaUpdating && !webUpdatePrepared() && !dongleRestartPending && !fitnessStartBusy() &&
        writeCapable() && freshRunData() && !recovering && latest.person>=1 && latest.person<=daum::maxPerson &&
        (daum::stationary(latest) || (latest.pedalling && latest.rpm>0 && latest.controlMeasurementsValid())) &&
        fitnessQueued<0 && !diagnosticBusy && queuedProgram<0 && requestedProgram<0 && !settingBusy() &&
        pending!=Request::Control && pending!=Request::Program && pending!=Request::Setting;
}
bool canSetPersonControl() {
    return !otaUpdating && !webUpdatePrepared() && !dongleRestartPending && canWriteSettings() &&
           latest.person>=1 && latest.person<=daum::maxPerson;
}
bool queuePersonPulse(unsigned slot,unsigned pulse) {
    if (!canSetPersonControl() || slot!=latest.person || pulse<daum::minPulseLimit || pulse>daum::maxPulseBpm) return false;
    pulsePerson=latest.person; pulseProgram=latest.program; pulseRunRequested=false; lastPulseAck=-1;
    settingFrames[0][0]=0x52; settingFrames[0][1]=address; settingFrames[0][2]=uint8_t(pulse);
    settingSizes[0]=3; settingIndex=0; settingCount=1;
    personControlState=settingState="Pulswert vorgemerkt";
    return true;
}
const char* cockpitResetReason() {
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending) return "Firmware-Update oder Neustart läuft.";
    if (!freshRunData()) return "Keine aktuellen RS232-Daten vom Cockpit.";
    if (!writeCapable()) return "Cockpit ist nicht schreibbereit.";
    if (!daum::stationary(latest)) return "Bitte zuerst das Treten beenden.";
    if (!canWriteSettings()) return "Cockpit-Vorgang läuft. Bitte kurz warten.";
    return "";
}
bool canResetCockpit() { return !*cockpitResetReason(); }
bool queueCockpitReset() {
    if (!canResetCockpit()) return false;
    settingFrames[0][0]=0x12; settingFrames[0][1]=address;
    settingSizes[0]=2; settingIndex=0; settingCount=1;
    cockpitResetRunRequested=false; cockpitResetReconnect=false; cockpitResetConfirmed=false;
    cockpitResetState="Cockpit-Neustart vorgemerkt";
    return true;
}
const char* dongleRestartReason() {
    if (dongleRestartPending) return "Neustart bereits angefordert.";
    if (otaUpdating || webUpdatePrepared()) return "Firmware-Update läuft.";
    const auto st=webControlStatus();
    if (!st.fresh && st.owner) return "Aktuellen Cockpit-Zustand prüfen.";
    if (fitnessQueued>=0) return "Cockpit-Schreibvorgang läuft. Bitte kurz warten.";
    if (st.fresh && st.pedalling) return "Bitte zuerst das Treten beenden.";
    // An explicit reboot may interrupt a read-only diagnostic, including
    // one awaiting a lost reply. Never interrupt a write or restart during detected movement.
    if (fitnessStartBusy() || settingBusy() || queuedProgram>=0 || requestedProgram>=0 ||
        pending==Request::Program || pending==Request::Control || pending==Request::Setting)
        return "Cockpit-Schreibvorgang läuft. Bitte kurz warten.";
    return "";
}
bool canRestartDongle() { return !*dongleRestartReason(); }
bool requestDongleRestart() {
    if (dongleRestartPending || !canRestartDongle()) return false;
    dongleRestartPending=true; dongleRestartAt=millis();
    return true;
}
bool canWriteNativeSettings() {
    return canWriteSettings() && latest.program==0;
}
bool queueNativeSlope(float grade) {
    if (!canWriteNativeSettings()) return false;
    const size_t n=daum::experimentalSlope(settingFrames[0],address,grade);
    if (!n) return false;
    settingSizes[0]=uint8_t(n); settingIndex=0; settingCount=1;
    nativeRunRequested=false; nativeReply[0]=0;
    nativeState="Steigung vorgemerkt";
    settingState=nativeState;
    return true;
}
bool queueNativeBikeType(unsigned type) {
    if (!canWriteNativeSettings()) return false;
    const size_t n=daum::experimentalBikeType(settingFrames[0],address,type);
    if (!n) return false;
    settingSizes[0]=uint8_t(n); settingIndex=0; settingCount=1;
    nativeRunRequested=false; nativeReply[0]=0;
    nativeState="Fahrradtyp vorgemerkt";
    settingState=nativeState;
    return true;
}
// A response is not a readback. The operator must verify the physical
// cockpit before releasing the persistent interlock. A physical restart
// is the recovery route for a cockpit that does not understand 0x55.
bool acknowledgeNativeReset(bool restarted) {
    if (!nativeSlopeBlocked || (!restarted && !nativeZeroAnswered) ||
        !canWriteNativeSettings() || !saveNativeSlopeBlock(false)) return false;
    nativeState=settingState=!restarted ?
        "Cockpitprüfung durch Bediener bestätigt. FTMS-Sperre aufgehoben." :
        "Cockpit-Neustart durch Bediener bestätigt. FTMS-Sperre aufgehoben.";
    nativeZeroAnswered=false;
    return true;
}
bool queueClock(unsigned year, unsigned month, unsigned day,
                unsigned hour, unsigned minute, unsigned second, bool automatic) {
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending || !canWriteSettings() || !daum::validDate(year,month,day) ||
        !daum::validTime(hour,minute,second)) return false;
    const uint8_t date[]={0x64,address,uint8_t(day),uint8_t(month),uint8_t(year-2000)};
    const uint8_t clock[]={0x62,address,uint8_t(second),uint8_t(minute),uint8_t(hour)};
    memcpy(settingFrames[0],date,5); settingSizes[0]=5;
    memcpy(settingFrames[1],clock,5); settingSizes[1]=5;
    settingIndex=0; settingCount=2; clockRunRequested=false;
    settingState="Datum und Uhrzeit vorgemerkt";
    if (automatic) {
        startupClockPhase=daum::StartupClockPhase::Writing;
        clockStartupMessage="Cockpit-Uhr wird synchronisiert …";
    } else if (startupClockPhase!=daum::StartupClockPhase::Done) {
        finishStartupClock("Manuelles Uhrstellen angefordert. Automatischer Abgleich für diesen Start beendet.");
    }
    return true;
}
const char* profileWriteBlockReason() {
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending) return "Update oder Neustart läuft.";
    if (!freshRunData()) return "Keine aktuellen Cockpit-Daten.";
    if (!writeCapable()) return "Cockpit ist nicht schreibbereit.";
    if (!daum::stationary(latest)) return "Bitte aufhören zu treten.";
    if (!canWriteSettings()) return "Eine andere Cockpit-Abfrage oder Einstellung läuft.";
    return "";
}
bool queueTrainingWattLimit(unsigned slot,unsigned watts) {
    if (!canSetWattLimit() || slot!=latest.person ||
        !profileTx.beginWattLimit(slot,latest.program,watts,webTemporaryLimitPulse())) return false;
    settingCount=1; settingIndex=0;
    profileTraceEvent("Warteschlange: Wattgrenze mit frischem Profil");
    profileWriteState=settingState="Cockpit-Daten werden vor der Limitübertragung geprüft";
    return true;
}
bool queueTrainingLimits(unsigned slot,unsigned watts,unsigned pulse) {
    if (*profileWriteBlockReason() || slot!=latest.person ||
        !profileTx.beginLimits(slot,latest.program,watts,pulse)) return false;
    settingCount=1; settingIndex=0;
    profileTraceEvent("Warteschlange: temporäre Limits mit frischem Profil");
    profileWriteState=settingState="Cockpit-Daten werden vor der Limitübertragung geprüft";
    return true;
}
bool queueGear(unsigned gear) {
    if (!canWriteSettings() || !daum::distanceProgram(latest.program) || gear<daum::minGear || gear>daum::maxGear) return false;
    gearProgram=latest.program;
    settingFrames[0][0]=0x53; settingFrames[0][1]=address; settingFrames[0][2]=uint8_t(gear);
    settingSizes[0]=3; settingIndex=0; settingCount=1;
    settingState="Gang vorgemerkt"; return true;
}
const DiagnosticResult* webDiagnostics() { return diagnostics; }
const DiagnosticResult& webPersonBlock() { return personBlock; }
bool webDiagnosticsBusy() { return diagnosticBusy || settingBusy(); }
uint8_t webPersonBlockOp() { return personBlockOp; }
uint8_t webPersonBlockNumber() { return personBlockNumber; }
uint8_t webPersonBlockId() { return personBlockId; }

#include "daum_diagnostics_service.h"

// At most one startup attempt. No writing when the user has started training,
// no changes to person or program, no retries after a possibly lost ACK.
void serviceStartupClock() {
    using Phase=daum::StartupClockPhase;
    if (startupClockPhase==Phase::Done || startupClockWriting()) return;
    daum::CivilClock reference{};
    const auto gate=daum::startupClockGate(millis(),autoClockEnabled(),clockSettingsChanged,
        freshRunData() && !daum::stationary(latest),internetClock(reference));
    switch (gate) {
        case daum::StartupClockGate::Disabled:
            finishStartupClock(clockSettingsChanged ? "Uhr-Einstellungen gespeichert. Automatik gilt ab dem nächsten Start." :
                "Automatischer Uhrabgleich aus."); return;
        case daum::StartupClockGate::Moving:
            finishStartupClock("Uhrabgleich ausgelassen: Training bereits aktiv."); return;
        case daum::StartupClockGate::Expired:
            finishStartupClock("Kein automatischer Uhrabgleich beim Start. Uhr bei Bedarf manuell stellen."); return;
        case daum::StartupClockGate::NoTime:
            clockStartupMessage="Warte auf Internetzeit …"; return;
        case daum::StartupClockGate::Ready: break;
    }
    // Date and time arrive in separate frames. Avoid crossing midnight.
    if ((reference.hour==23 && reference.minute>=58) ||
        (reference.hour==0 && reference.minute<2)) return;
    if (!freshRunData() || !writeCapable()) {
        clockStartupMessage="Warte auf Cockpit-Verbindung …"; return;
    }
    if (recovering || owner>=0 ||
        simulation || otaUpdating || webUpdatePrepared() || dongleRestartPending ||
        trainingPhase==daum::TrainingPhase::Running || trainingPhase==daum::TrainingPhase::Paused ||
        (ftQueue && uxQueueMessagesWaiting(ftQueue))) return;
    if (startupClockPhase==Phase::Waiting) {
        if (!canWriteSettings() || pending!=Request::None || !requestDaumDiagnostics()) return;
        clockReadStarted=millis();
        startupClockPhase=Phase::Reading;
        clockStartupMessage="Cockpit-Uhr wird geprüft …";
        return;
    }
    if (diagnosticBusy || pending!=Request::None || !canWriteSettings()) return;
    const auto& t=diagnostics[4];
    const auto& d=diagnostics[5];
    const uint32_t now=millis();
    if (t.size!=5 || d.size!=5 || uint32_t(t.at-clockReadStarted)>10000 ||
        uint32_t(d.at-clockReadStarted)>10000 || uint32_t(now-t.at)>10000 ||
        uint32_t(now-d.at)>10000) {
        finishStartupClock("Cockpit-Uhr konnte nicht gelesen werden. Uhr bei Bedarf manuell stellen.");
        return;
    }
    // Compare the freshly sampled local clock before overwriting it.
    const time_t sampled=time(nullptr)-time_t(uint32_t(now-t.at)/1000);
    struct tm local{};
    if (!localtime_r(&sampled,&local)) {
        finishStartupClock("Internetzeit konnte nicht bestimmt werden.");
        return;
    }
    const daum::CivilClock sampledReference{unsigned(local.tm_year+1900),unsigned(local.tm_mon+1),
        unsigned(local.tm_mday),unsigned(local.tm_hour),unsigned(local.tm_min),unsigned(local.tm_sec)};
    const daum::CivilClock original{2000u+d.bytes[4],d.bytes[3],d.bytes[2],t.bytes[4],t.bytes[3],t.bytes[2]};
    const auto check=daum::assessClock(original,sampledReference);
    clockBatterySuspect=check.batteryHint;
    if (!check.correct) {
        finishStartupClock("Cockpit-Uhr ist aktuell.");
        return;
    }
    if (!queueClock(reference.year,reference.month,reference.day,reference.hour,reference.minute,reference.second,true))
        finishStartupClock("Uhrabgleich nicht möglich. Uhr bei Bedarf manuell stellen.");
}


void printHex(const uint8_t* bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (i) Serial.print(' ');
        if (bytes[i] < 16) Serial.print('0');
        Serial.print(bytes[i], HEX);
    }
    Serial.println();
}

void stopSession(bool automaticRetry=false) {
    if (startupClockWriting() || startupClockPhase==daum::StartupClockPhase::Reading)
        finishStartupClock("Automatischer Uhrabgleich abgebrochen. Cockpit-Uhr prüfen.");
    lastPulseAck=-1; personControlState="";
    recovering=true; recoveryAt=millis();
    if (fitnessStartBusy()) {
        fitnessStartPhase=FitnessStartPhase::Idle;
        fitnessStartState="Trainingsstart abgebrochen, Cockpit prüfen.";
    }
    clearTemporaryLimits();
    if (queuedProgram>=0 || requestedProgram>=0 || pending==Request::Program)
        programState="Abgebrochen, Cockpit pruefen";
    queuedProgram=-1; requestedProgram=-1;
    if (cockpitResetQueued()) cockpitResetState="Cockpit-Neustart abgebrochen";
    if (nativeSettingQueued()) nativeState="Abgebrochen, Cockpit prüfen";
    nativeZeroAnswered=false;
    clearTrainingProfile();
    if (profileTx.busy()) {
        profileWriteState="Profilvorgang abgebrochen, Cockpit prüfen";
        profileTraceEvent(profileWriteState);
    }
    if (settingBusy()) settingState="Abgebrochen, Cockpit prüfen";
    if (!(automaticRetry && personTestLink.waiting &&
          (personTestPhase==PersonTestPhase::Idle || personTestPhase==PersonTestPhase::Verify)))
        cancelPersonTest("Vormerkungen durch RS232-Neustart verworfen.",true);
    profileTx.clear(); expectedGear=-1; personDataAt=0; profileReadbackPending=false;
    settingCount=0; settingIndex=0;
    memset(settingFrames,0,sizeof(settingFrames));
    if (pending == Request::Control && !job.internal && !job.fitnessWeb)
        ftReply(job.handle, job.op, ftms::Failed);
    job = {};
    lastData=0;
    simulation=false;
    lastSimPower=-1;
    clearFitness("RS232 beendet. Last am Cockpit prüfen.");
    owner=-1;
    controlEnabled=false;
    active = false;
    invalidatePower();
    discovered = false;
    identityAttempted=false; identityValid=false; identifyFailures=0; cockpitType=0; learnedRunBytes=0;
    trainingPhase=daum::TrainingPhase::Idle;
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
    if (freshRunData() || owner>=0 || diagnosticBusy || settingBusy() ||
        queuedProgram>=0 || requestedProgram>=0 || pending==Request::Control) return false;
    stopSession(); recovering=true; recoveryAt=millis();
    enabled=true; active=true; lastPoll=millis()-kPollMs;
    return true;
}

// Explicit, temporary update preparation. Keep polling the cockpit so
// movement is detected. No native start, stop or Watt command is sent.
bool updatePrepActive=false, updatePrepHadFresh=false;
uint32_t updatePrepStarted=0, updatePrepDisconnectAt=0;
bool webUpdatePrepared() { return updatePrepActive; }
bool prepareWebUpdate() {
    const auto gate=webUpdateGate();
    if (!daum::canPrepareUpdate(gate)) return false;
    if (updatePrepActive) return true;
    bleUpdateLock.store(true);
    NimBLEDevice::getAdvertising()->stop();
    updatePrepActive=true; updatePrepHadFresh=gate.fresh; updatePrepStarted=updatePrepDisconnectAt=millis();
    if (gate.owner) releaseControl();
    clearFitness("Firmware-Update vorbereitet.");
    if (ftQueue) xQueueReset(ftQueue);
    auto* server=NimBLEDevice::getServer();
    for (const auto peer:server->getPeerDevices()) server->disconnect(peer);
    return true;
}
void cancelWebUpdatePreparation() {
    if (!updatePrepActive || otaUpdating) return;
    updatePrepActive=false;
    if (ftQueue) xQueueReset(ftQueue);
    bleUpdateLock.store(false);
}
void serviceWebUpdatePreparation() {
    if (!updatePrepActive || otaUpdating) return;
    const auto gate=webUpdateGate();
    if (daum::updatePrepExpired(millis(),updatePrepStarted) ||
        (gate.fresh && gate.pedalling) || (updatePrepHadFresh && !gate.fresh)) {
        cancelWebUpdatePreparation();
        return;
    }
    // Handle a connection which raced with stopping advertising.
    if ((gate.peers || NimBLEDevice::getAdvertising()->isAdvertising()) &&
        uint32_t(millis()-updatePrepDisconnectAt)>=1000) {
        updatePrepDisconnectAt=millis();
        NimBLEDevice::getAdvertising()->stop();
        auto* server=NimBLEDevice::getServer();
        for (const auto peer:server->getPeerDevices()) server->disconnect(peer);
    }
}
// Browser updates stop polling and never restore FTMS write access.
bool resumePollingAfterWebUpdate=false;
void stopForWebUpdate() {
    updatePrepActive=false;
    bleUpdateLock.store(true);
    NimBLEDevice::getAdvertising()->stop();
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
    // Discard any request that raced with the callback lock.
    if (ftQueue) xQueueReset(ftQueue);
    bleUpdateLock.store(false);
    resumePollingAfterWebUpdate=false;
}
WebLiveStatus webLiveStatus() {
    const bool fresh=freshRunData();
    return {fresh, fresh ? latest.measuredWatts() : 0, fresh ? latest.measuredRpm() : 0,
            fresh ? unsigned(latest.pulse) : 0,
            fresh ? latest.measuredSpeed() : 0,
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
        stopSession(); recovering=true; recoveryAt=millis();
        enabled = true;
        active = true;
        lastPoll = millis() - kPollMs;
        Serial.println("Read-only polling enabled");
    } else if (strcmp(command, "stop") == 0) {
        enabled = false;
        stopSession();
        Serial.println("Polling stopped");
    } else if (strcmp(command, "control on") == 0) {
        if (setControlEnabled(true)) Serial.printf("FTMS control enabled (program 0, max %d W)\n",effectiveTrainingMaxPower());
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

#include "fitness_control.h"

#include "ftms_service.h"

#include "daum_scheduler.h"

}  // namespace

void setup() {
    Serial.begin(115200);
    loadNativeSlopeBlock();
    loadClockSettings();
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
    if (!wifiConfigured() || webPassword.length()<8) startPortal();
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
    serviceTrainingHistory();
    serviceWebUpdatePreparation();
    serviceFitness();
    serviceFtms();
    serviceUsbWifiScan();
    serviceWifiOta();
    servicePortal();
    serviceStartupClock();
    // Allow the authenticated HTTP acknowledgement to reach the browser.
    // Recheck because a training owner or a firmware upload may have raced.
    if (dongleRestartPending && uint32_t(millis()-dongleRestartAt)>=750) {
        dongleRestartPending=false;
        if (canRestartDongle()) ESP.restart();
    }
    delay(2);
}


