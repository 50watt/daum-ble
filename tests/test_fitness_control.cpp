#include <cassert>
#include <string>
#include <deque>
#include <atomic>
#include "ftms.h"
#include "daum_training.h"
#include "daum_fitness.h"
#include "daum_classic.h"
#include "daum_session.h"
#include "training_history.h"

// Compile the production fitness scheduler against a small deterministic
// transport stub. The shared serial bus and BLE callbacks remain hardware/CI tests.
using String=std::string;
constexpr int WL_CONNECTED=3;
int owner=-1, fitnessPerson=-1, fitnessProgram=-1, fitnessQueued=-1, fitnessConfirmed=-1, fitnessQueuedBase=-1;
uint8_t fitnessMismatchSamples=0;
String controlToken="configured";
uint32_t now=100;
const char* fitnessMessage="";
bool wifiEnabled=true, ftmsAllowed=true, fresh=true, capable=true, nativeSlopeBlocked=false;
bool diagnosticBusy=false, recovering=false, simulation=false, settings=false, otaUpdating=false, updatePrepared=false;
bool webUpdatePrepared() { return updatePrepared; }
int lastSimPower=-1, queuedProgram=-1, requestedProgram=-1;
uint8_t programResult=0;
const char* programState="";
struct Wifi { int connection=WL_CONNECTED; int status() const { return connection; } } WiFi;
DaumRunData latest{};
daum::TrainingProfile trainingProfile{};
daum::ProfileReferences profileReferences{};
int webLastPulseAck(){return -1;}
daum::FitnessProfile fitnessProfiles[daum::maxPerson+1]{};
enum class Request { None, Program, Control };
enum class FitnessStartPhase : uint8_t { Idle, Program, Profile };
FitnessStartPhase fitnessStartPhase=FitnessStartPhase::Idle;
uint8_t fitnessStartPerson=255;
unsigned fitnessStartWatts=0, fitnessStartPulse=0;
bool fitnessStartAcked=false, fitnessStartVerified=false, dongleRestartPending=false;
uint32_t fitnessStartAt=0;
const char* fitnessStartState="", *profileWriteState="";
unsigned settingCount=0, settingIndex=0;
daum::ProfileTransaction profileTx{};
daum::TrainingHistory trainingHistory;
uint8_t profileBytes[96]{};
int temporaryPowerLimit=-1;
bool fitnessStartBusy(){return fitnessStartPhase!=FitnessStartPhase::Idle;}
int effectiveTrainingMaxPower(){return temporaryPowerLimit>=0 ? (temporaryPowerLimit?temporaryPowerLimit:daum::maxPowerW) : trainingProfile.effectiveMaxPower();}
int webTemporaryLimitW(){return temporaryPowerLimit;}
int webTemporaryLimitPulse(){return -1;}
int fitnessDefaultWatts();
uint8_t webPersonDataId(){return latest.person;}
uint8_t personMask=63;
uint8_t webPersonDataMask(){return personMask;}
const uint8_t* webPersonData(){return profileBytes;}
bool testCaptureBusy=false;
unsigned readCount=0;
bool personTestBusy(){return testCaptureBusy;}
bool requestDaumPersonData(){++readCount; return true;}
void profileTraceStart(){}
void profileTraceEvent(const char*){}
Request pending=Request::None;
struct Job { bool fitnessWeb=false, internal=false; uint8_t op=0, wire[3]{}; size_t size=0; uint16_t handle=0; ftms::Command cmd{}; } job;
uint8_t address=0;
struct WebFitnessStatus {
    bool available, busy, canSave;
    int person, actual, rpm, pulse, confirmed, requested, maximum, adjustmentBase;
    const char* message;
};
void loadFitnessProfiles() {}
bool freshRunData() { return fresh; }
bool writeCapable() { return capable; }
bool settingBusy() { return settings || settingCount || profileTx.busy(); }
bool serialReady() { return pending==Request::None; }
bool canWriteSettings() { return fresh && fitnessQueued<0 && !settingBusy(); }
uint32_t millis() { return now; }
void clearFitness(const char* reason) {
    fitnessQueued=fitnessConfirmed=fitnessPerson=fitnessProgram=fitnessQueuedBase=-1; fitnessMismatchSamples=0; fitnessMessage=reason;
}
unsigned programRequests=0;
bool queueProgram(unsigned program) {
    assert(program==0); ++programRequests; queuedProgram=int(program); return true;
}
unsigned sends=0;
void sendControlJob() { ++sends; pending=Request::Control; }
#include "../src/fitness_control.h"
std::atomic<bool> bleUpdateLock{false};
std::atomic<uint32_t> ftPersonEpoch{0};
ftms::Trace ftTrace;
bool controlEnabled=true;
unsigned lastSpeed=0;
ftms::Simulation simParams{};
daum::TrainingPhase trainingPhase=daum::TrainingPhase::Idle;
struct FtEvent { uint16_t handle; uint8_t length; uint8_t bytes[7]; uint32_t personEpoch=0; };
std::deque<FtEvent> ftQueue;
constexpr int pdTRUE=1;
int xQueueReceive(std::deque<FtEvent>& queue,FtEvent* event,int) {
    if(queue.empty()) return 0;
    *event=queue.front(); queue.pop_front(); return pdTRUE;
}
uint8_t lastReply=0;
void ftReply(uint16_t,uint8_t,uint8_t value) { lastReply=value; }
void ftStatus(uint8_t,const uint8_t* = nullptr,size_t = 0) {}
void ftTraining(uint8_t) {}
#include "../src/ftms_service.h"


int main() {
    latest.person=1; latest.program=47;
    assert(fitnessCanSelectManualProgram());
    updatePrepared=true; assert(!fitnessSelectManualProgram()); updatePrepared=false;
    latest.pedalling=true; assert(!fitnessSelectManualProgram()); latest.pedalling=false;
    latest.rpm=15; assert(!fitnessSelectManualProgram()); latest.rpm=0;
    latest.invalidFields=InvalidRpm; assert(!fitnessSelectManualProgram()); latest.invalidFields=0;
    fresh=false; assert(!fitnessSelectManualProgram()); fresh=true;
    capable=false; assert(!fitnessSelectManualProgram()); capable=true;
    owner=42; assert(fitnessCanSelectManualProgram()); owner=-1;
    pending=Request::Control; assert(!fitnessSelectManualProgram()); pending=Request::None;
    diagnosticBusy=true; assert(!fitnessSelectManualProgram()); diagnosticBusy=false;
    settings=true; assert(!fitnessSelectManualProgram()); settings=false;
    recovering=true; assert(!fitnessSelectManualProgram()); recovering=false;
    simulation=true; assert(fitnessCanSelectManualProgram()); simulation=false;
    otaUpdating=true; assert(!fitnessSelectManualProgram()); otaUpdating=false;
    assert(programRequests==0);
    assert(fitnessSelectManualProgram() && queuedProgram==0 && programRequests==1 && sends==0);
    assert(!fitnessSelectManualProgram()); queuedProgram=-1; requestedProgram=0;
    assert(!fitnessSelectManualProgram()); requestedProgram=-1;
    latest.program=0; assert(!fitnessSelectManualProgram() && programRequests==1);
    fitnessProfiles[1]=daum::fitnessFromFtp(140);
    assert(webFitnessStatus().available);
    updatePrepared=true; assert(!fitnessTarget(1,1,0) && !webFitnessStatus().available); updatePrepared=false;
    // FTMS ownership and its enable switch do not gate authenticated Web actions.
    owner=42; simulation=true; ftmsAllowed=false;
    assert(webFitnessStatus().available && sends==0);
    assert(!fitnessTarget(2,1,0) && !fitnessTarget(1,-1,5));
    assert(fitnessTarget(1,1,0) && !fitnessTarget(1,2,0));
    assert(webFitnessStatus().requested==105 && webFitnessStatus().confirmed==-1);
    serviceFitness();
    assert(sends==1 && job.fitnessWeb && job.wire[0]==0x51 && job.wire[2]==21);
    assert(!fitnessTarget(1,2,0));
    assert(webFitnessStatus().requested==105 && owner==42 && simulation);
    pending=Request::None; recordFitnessPowerAck(latest.person,latest.program,105);
    // Any browser sees the same ack and can send next; status queries never write.
    const auto historyBefore=trainingHistory.generation();
    assert(webFitnessStatus().confirmed==105 && webFitnessStatus().available);
    now+=3600000; serviceFitness();
    assert(sends==1 && webFitnessStatus().confirmed==105 && trainingHistory.generation()==historyBefore);
    assert(fitnessTarget(1,2,0)); serviceFitness(); assert(sends==2 && owner==42);
    pending=Request::None; recordFitnessPowerAck(latest.person,latest.program,135);
    // A subsequently acknowledged FTMS power is shared, not a Web-owned value.
    fitnessConfirmed=105;
    assert(webFitnessStatus().confirmed==105);
    assert(!fitnessTarget(1,-1,5));
    latest.pedalling=true; latest.rpm=90; latest.watts=105; latest.pulse=130;
    assert(webFitnessStatus().pulse==130 && webFitnessStatus().adjustmentBase==105);
    assert(!fitnessTarget(1,-1,25));
    assert(fitnessTarget(1,-1,15) && fitnessQueued==120 && fitnessQueuedBase==105);
    latest.watts=100; serviceFitness();
    assert(fitnessQueued<0 && sends==2);
    observeFitnessPower(latest); observeFitnessPower(latest);
    assert(fitnessConfirmed==105 && !fitnessTarget(1,-1,-15));
    latest.watts=105; observeFitnessPower(latest);
    latest.watts=100; observeFitnessPower(latest); observeFitnessPower(latest);
    assert(fitnessConfirmed==105);
    observeFitnessPower(latest);
    assert(fitnessConfirmed==-1 && sends==2 && webFitnessStatus().adjustmentBase==100);
    assert(fitnessTarget(1,-1,-15) && fitnessQueued==85);
    fitnessQueued=fitnessQueuedBase=-1;
    trainingProfile.personalLimitW=110; trainingProfile.limitKnown=true;
    assert(!fitnessTarget(1,3,0) && !fitnessTarget(1,-1,15) && fitnessTarget(1,-1,5));
    latest.pedalling=false; latest.rpm=0;
    latest.person=2; serviceFitness();
    assert(owner==42 && sends==2 && fitnessQueued<0 && fitnessConfirmed<0);
    latest.person=1;
    assert(fitnessTarget(1,0,0)); WiFi.connection=0; serviceFitness();
    assert(owner==42 && fitnessQueued<0 && sends==2 && simulation);
    WiFi.connection=WL_CONNECTED; assert(webFitnessStatus().available);
    assert(fitnessTarget(1,0,0)); controlToken.clear();
    serviceFitness(); assert(owner==42 && sends==2 && fitnessQueued<0);
    // New start: never clear history before program + limits are acknowledged.
    controlToken="configured"; latest.person=1; latest.program=47;
    profileBytes[15]=40; profileBytes[16]=150;
    assert(fitnessDefaultWatts()==200 && fitnessDefaultPulse()==150);
    assert(!fitnessStartTraining(2,120,140));
    assert(!fitnessStartTraining(1,123,140));
    assert(!fitnessStartTraining(1,120,79));
    trainingHistory.capture(1,true,1,1,true,100,120,80);
    const auto generation=trainingHistory.generation();
    assert(fitnessStartTraining(1,120,140));
    assert(queuedProgram==0 && trainingHistory.size()==1);
    assert(!fitnessStartTraining(1,120,140));
    serviceFitness(); assert(!profileTx.busy());
    queuedProgram=-1; requestedProgram=0; serviceFitness(); assert(!profileTx.busy());
    requestedProgram=-1; latest.program=0; serviceFitness();
    assert(profileTx.busy() && profileTx.freshLimits);
    assert(trainingHistory.generation()==generation);
    profileTx.clear(); settingCount=0; fitnessStartAcked=false;
    serviceFitness(); assert(!fitnessStartBusy() && trainingHistory.size()==1);
    assert(fitnessStartTraining(1,120,140)); serviceFitness();
    assert(profileTx.busy());
    profileTx.clear(); settingCount=0; fitnessStartAcked=true; temporaryPowerLimit=120;
    serviceFitness(); assert(fitnessStartBusy() && trainingHistory.size()==1);
    fitnessStartVerified=true; serviceFitness(); assert(webFitnessStatus().available && !fitnessStartBusy());
    assert(trainingHistory.size()==0 && trainingHistory.generation()!=generation);
    assert(!fitnessTarget(1,3,0));
    latest.program=47; assert(fitnessStartTraining(1,100,130));
    latest.person=2; serviceFitness(); assert(!fitnessStartBusy() && queuedProgram==-1 && programResult==3);
    // Execute the actual FTMS scheduler alongside Web. BLE ownership is per BLE
    // peer only; Web load commands are independent and the serial bus is shared.
    latest.person=1; latest.program=0; simulation=false; owner=-1;
    temporaryPowerLimit=200; clearFitness("ready");
    ftQueue.push_back({42,1,{0}});
    serviceFtms(); assert(owner==42 && lastReply==ftms::Success);
    ftQueue.push_back({43,1,{0}});
    serviceFtms(); assert(owner==42 && lastReply==ftms::NotPermitted);
    const auto sentBefore=sends;
    assert(fitnessTarget(1,1,0)); serviceFitness();
    assert(sends==sentBefore+1 && job.fitnessWeb && owner==42);
    ftQueue.push_back({42,3,{5,120,0}});
    serviceFtms(); assert(sends==sentBefore+1 && ftQueue.size()==1);
    // Stub the physical acknowledgement; actual UART decoding is a device test.
    pending=Request::None; recordFitnessPowerAck(latest.person,latest.program,105);
    serviceFtms(); assert(sends==sentBefore+2 && !job.fitnessWeb && job.cmd.power==120 && owner==42);
    assert(webFitnessStatus().requested==120 && !webFitnessStatus().available);
    assert(!fitnessTarget(1,0,0)); // rejects while actual frame in flight, not due to ownership
    pending=Request::None; recordFitnessPowerAck(latest.person,latest.program,120);
    assert(webFitnessStatus().confirmed==120 && fitnessTarget(1,0,0));
    serviceFitness(); assert(sends==sentBefore+3 && job.fitnessWeb && owner==42);
    pending=Request::None;
    settings=true; ftQueue.push_back({42,3,{5,125,0}});
    serviceFtms(); assert(lastReply==ftms::NotPermitted && owner==42 && sends==sentBefore+3);
    settings=false;
    assert(webFitnessStatus().available);

    // Cardio: explicit relative Web commands, no static target or FTMS preset.
    clearFitness("ready");
    latest.program=47; latest.pedalling=true; latest.rpm=90; latest.watts=100;
    temporaryPowerLimit=130;
    assert(webPowerLimitReference()==130 && webPowerMaximum()==130);
    assert(!webFitnessStatus().available && webFitnessStatus().adjustmentBase==100);
    assert(!fitnessTarget(1,1,0));
    assert(!queueWebPowerAdjustment(2,47,100,5));
    assert(!queueWebPowerAdjustment(1,0,100,5));
    assert(!queueWebPowerAdjustment(1,47,95,5));
    assert(queueWebPowerAdjustment(1,47,100,15));
    serviceFitness();
    assert(job.fitnessWeb && job.wire[0]==0x51 && job.wire[2]==23);
    pending=Request::None; recordFitnessPowerAck(1,47,115);
    assert(webLastCardioPowerAck()==115 && webFitnessStatus().confirmed==-1);
    latest.watts=120; observeFitnessPower(latest); observeFitnessPower(latest); observeFitnessPower(latest);
    assert(webLastCardioPowerAck()==115 && webFitnessStatus().adjustmentBase==120);
    assert(!queueWebPowerAdjustment(1,47,120,15));
    assert(queueWebPowerAdjustment(1,47,120,-5));
    latest.program=0; serviceFitness();
    assert(fitnessQueued<0 && fitnessConfirmed<0);
    latest.program=47; temporaryPowerLimit=0;
    assert(webPowerLimitReference()==0);
    temporaryPowerLimit=-1;
    assert(webPowerLimitReference()==200);

    // Profile display survives the 5-minute freshness window without giving
    // the stale display data authority over writes.
    profileBytes[6]=135;
    assert(profileReferences.read(1,profileBytes,16));
    personMask=0; now+=daum::profileRefreshMs+1;
    trainingProfile={};
    assert(fitnessDefaultWatts()==-1 && webPowerLimitReference()==-1);
    assert(webDisplayWattLimit()==200 && webDisplayCardioTarget()==135);
    assert(webPowerMaximum()==120);
    latest.person=2;
    assert(webDisplayWattLimit()==-1 && webDisplayCardioTarget()==-1);

    // Read only the active person's current data; no background cache.
    latest.pedalling=false; latest.rpm=0; latest.invalidFields=0;
    fitnessReadDefaults(); assert(readCount==1);
    fitnessReadDefaults(); assert(readCount==1);
    now+=5001;
    testCaptureBusy=true;
    fitnessReadDefaults(); assert(readCount==1);
    testCaptureBusy=false;
    fitnessReadDefaults(); assert(readCount==2);
    now+=60001; personMask=63;
    fitnessReadDefaults(); assert(readCount==2);
    // The production FTMS scheduler rejects every queued write throughout
    // person switching, even when the serial bus is occupied by readback.
    latest.program=0; latest.person=2; fresh=true; capable=true;
    owner=-1; simulation=false; controlEnabled=true;
    ftPersonEpoch.store(1); testCaptureBusy=true;
    const auto switchSends=sends;
    pending=Request::Control;
    ftQueue.push_back({42,1,{0},0});
    serviceFtms(); assert(lastReply==ftms::NotPermitted && ftQueue.empty() && owner<0 && sends==switchSends);
    pending=Request::None;
    ftQueue.push_back({42,3,{5,125,0},1});
    serviceFtms(); assert(lastReply==ftms::NotPermitted && owner<0 && sends==switchSends);
    ftPersonEpoch.store(2); testCaptureBusy=false;
    ftQueue.push_back({42,1,{0},0}); // delayed callback from the previous person
    serviceFtms(); assert(lastReply==ftms::NotPermitted && owner<0 && sends==switchSends);
    ftQueue.push_back({42,1,{0},2}); // fresh explicit control request
    serviceFtms(); assert(lastReply==ftms::Success && owner==42 && sends==switchSends);
    latest.program=47; owner=-1; latest.person=1; latest.pedalling=false; latest.rpm=0;
    ftQueue.push_back({42,1,{0},2});
    serviceFtms(); assert(lastReply==ftms::Success && owner==42);
    ftQueue.push_back({42,3,{5,125,0},2});
    serviceFtms(); assert(lastReply==ftms::NotPermitted && sends==switchSends);
    latest.pedalling=true; latest.rpm=60;
    ftQueue.push_back({42,2,{6,135},2});
    serviceFtms(); assert(lastReply==ftms::NotPermitted && sends==switchSends);
    latest.pedalling=false; latest.rpm=0;
    ftQueue.push_back({42,2,{6,135},2});
    serviceFtms(); assert(sends==switchSends+1 && job.wire[0]==0x52 && job.wire[2]==135);

}
