#include <cassert>
#include <string>
#include "daum_fitness.h"
#include "daum_classic.h"
#include "daum_session.h"
#include "training_history.h"

// Compile the production fitness scheduler against a small deterministic
// transport stub. The shared serial bus and BLE callbacks remain hardware/CI tests.
using String=std::string;
constexpr int kFitnessOwner=65536, WL_CONNECTED=3;
int owner=-1, fitnessPerson=-1, fitnessQueued=-1, fitnessConfirmed=-1, fitnessQueuedBase=-1;
uint8_t fitnessMismatchSamples=0;
String fitnessTab, fitnessResumeKey, controlToken="configured";
uint32_t fitnessSeen=0, now=100;
const char* fitnessMessage="";
bool wifiEnabled=true, ftmsAllowed=true, fresh=true, capable=true, nativeSlopeBlocked=false;
bool diagnosticBusy=false, recovering=false, simulation=false, settings=false, otaUpdating=false, updatePrepared=false;
bool webUpdatePrepared() { return updatePrepared; }
int lastSimPower=-1, queuedProgram=-1, requestedProgram=-1;
struct Wifi { int connection=WL_CONNECTED; int status() const { return connection; } } WiFi;
DaumRunData latest{};
daum::TrainingProfile trainingProfile{};
daum::FitnessProfile fitnessProfiles[daum::maxPerson+1]{};
enum class Request { None, Program, Control };
enum class FitnessStartPhase : uint8_t { Idle, Program, Profile };
FitnessStartPhase fitnessStartPhase=FitnessStartPhase::Idle;
String fitnessStartTab, fitnessStartResumeKey;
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
uint8_t webPersonDataId(){return latest.person;}
uint8_t webPersonDataMask(){return 63;}
const uint8_t* webPersonData(){return profileBytes;}
bool requestDaumPersonData(){return false;}
void profileTraceStart(){}
void profileTraceEvent(const char*){}
Request pending=Request::None;
struct Job { bool fitnessWeb=false; uint8_t op=0, wire[3]{}; size_t size=0; struct {int power=0;} cmd; } job;
uint8_t address=0;
struct WebFitnessStatus {
    bool available, owns, occupied, busy, canSave;
    int person, actual, rpm, pulse, confirmed, requested, maximum, adjustmentBase;
    const char* message;
};
void loadFitnessProfiles() {}
bool freshRunData() { return fresh; }
bool writeCapable() { return capable; }
bool settingBusy() { return settings || settingCount || profileTx.busy(); }
bool serialReady() { return pending==Request::None; }
bool canWriteSettings() { return fresh && owner<0; }
bool webFitnessActive() { return owner==kFitnessOwner; }
uint32_t millis() { return now; }
void releaseControl(const char* reason="released") {
    owner=-1; fitnessTab=""; fitnessResumeKey=""; fitnessQueued=fitnessConfirmed=fitnessPerson=fitnessQueuedBase=-1; fitnessMismatchSamples=0; fitnessMessage=reason;
}
unsigned programRequests=0;
bool queueProgram(unsigned program) {
    assert(program==0); ++programRequests; queuedProgram=int(program); return true;
}
unsigned sends=0;
void sendControlJob() { ++sends; pending=Request::Control; }
#include "../src/fitness_control.h"

int main() {
    latest.person=1; latest.program=47;
    assert(fitnessCanSelectManualProgram());
    updatePrepared=true; assert(!fitnessSelectManualProgram()); updatePrepared=false;
    latest.pedalling=true; assert(!fitnessSelectManualProgram()); latest.pedalling=false;
    latest.rpm=15; assert(!fitnessSelectManualProgram()); latest.rpm=0;
    latest.invalidFields=InvalidRpm; assert(!fitnessSelectManualProgram()); latest.invalidFields=0;
    fresh=false; assert(!fitnessSelectManualProgram()); fresh=true;
    capable=false; assert(!fitnessSelectManualProgram()); capable=true;
    owner=42; assert(!fitnessSelectManualProgram()); owner=-1;
    pending=Request::Control; assert(!fitnessSelectManualProgram()); pending=Request::None;
    diagnosticBusy=true; assert(!fitnessSelectManualProgram()); diagnosticBusy=false;
    settings=true; assert(!fitnessSelectManualProgram()); settings=false;
    recovering=true; assert(!fitnessSelectManualProgram()); recovering=false;
    simulation=true; assert(!fitnessSelectManualProgram()); simulation=false;
    otaUpdating=true; assert(!fitnessSelectManualProgram()); otaUpdating=false;
    assert(programRequests==0);
    assert(fitnessSelectManualProgram() && queuedProgram==0 && programRequests==1 && sends==0);
    assert(!fitnessSelectManualProgram()); queuedProgram=-1; requestedProgram=0;
    assert(!fitnessSelectManualProgram()); requestedProgram=-1;
    latest.program=0; assert(!fitnessSelectManualProgram() && programRequests==1);
    fitnessProfiles[1]=daum::fitnessFromFtp(140);
    assert(webFitnessStatus("a").available);
    updatePrepared=true; assert(!fitnessAcquire("a","key-a") && !webFitnessStatus("a").available); updatePrepared=false;
    owner=42; assert(!fitnessAcquire("a","key-a")); owner=-1;
    assert(fitnessAcquire("a","key-a") && sends==0 && !fitnessAcquire("b","key-b"));
    assert(!fitnessTarget("b",0,0) && !fitnessTarget("a",-1,5));
    assert(fitnessTarget("a",1,0) && !fitnessTarget("a",2,0));
    assert(webFitnessStatus("a").requested==105 && webFitnessStatus("a").confirmed==-1);
    assert(webFitnessStatus("b").requested==-1);
    serviceFitness();
    assert(sends==1 && job.fitnessWeb && job.wire[0]==0x51 && job.wire[2]==21);
    assert(!fitnessTarget("a",2,0));
    assert(webFitnessStatus("a").requested==105);
    pending=Request::None; fitnessConfirmed=105;
    assert(webFitnessStatus("a").requested==-1 && webFitnessStatus("a").confirmed==105);
    // Reload transfers only the page identity: no new acquisition, no replay,
    // no reset of the already acknowledged target or training history.
    const auto historyBeforeReload=trainingHistory.generation();
    assert(!fitnessResume("c","wrong-key"));
    assert(fitnessResume("b","key-a") && fitnessOwns("b") && !fitnessOwns("a"));
    assert(webFitnessStatus("b").confirmed==105 && sends==1 &&
           trainingHistory.generation()==historyBeforeReload);
    assert(!fitnessTarget("a",0,0) && !fitnessRelease("a"));
    assert(fitnessResume("a","key-a") && fitnessOwns("a"));
    assert(!fitnessResume("c","") && !fitnessOwns("c"));
    // Relative actions are based on current valid moving Watt data, never a stale ack.
    assert(!fitnessTarget("a",-1,5));
    latest.pedalling=true; latest.rpm=90; latest.watts=105; latest.pulse=130;
    assert(webFitnessStatus("a").pulse==130 && webFitnessStatus("a").adjustmentBase==105);
    assert(!fitnessTarget("a",-1,25));
    assert(fitnessTarget("a",-1,15) && fitnessQueued==120 && fitnessQueuedBase==105);
    latest.watts=100; serviceFitness(); // changed during the queue: do not send
    assert(fitnessQueued<0 && sends==1);
    observeFitnessPower(latest); observeFitnessPower(latest);
    assert(fitnessConfirmed==105 && !fitnessTarget("a",-1,-15));
    latest.watts=105; observeFitnessPower(latest);
    latest.watts=100; observeFitnessPower(latest); observeFitnessPower(latest);
    assert(fitnessConfirmed==105);
    observeFitnessPower(latest);
    assert(fitnessConfirmed==-1 && sends==1 && webFitnessStatus("a").adjustmentBase==100);
    assert(fitnessTarget("a",-1,-15) && fitnessQueued==85);
    fitnessQueued=fitnessQueuedBase=-1;
    trainingProfile.personalLimitW=110; trainingProfile.limitKnown=true;
    assert(!fitnessTarget("a",3,0) && !fitnessTarget("a",-1,15) && fitnessTarget("a",-1,5));
    latest.pedalling=false; latest.rpm=0;
    latest.person=2; serviceFitness();
    assert(owner<0 && sends==1 && fitnessQueued<0);
    latest.person=1;
    assert(fitnessAcquire("a","key-a") && fitnessTarget("a",0,0));
    WiFi.connection=0; serviceFitness(); assert(owner<0 && sends==1);
    WiFi.connection=WL_CONNECTED; assert(fitnessAcquire("a","key-a"));
    now+=5*60000; serviceFitness(); assert(fitnessOwns("a") && sends==1);
    // Returning after a Safari focus loss renews only ownership, not the last Watt command.
    fitnessHeartbeat("a"); assert(fitnessSeen==now); serviceFitness(); assert(sends==1);
    now+=daum::fitnessLeaseMs-1; fitnessHeartbeat("b"); assert(fitnessSeen!=now);
    serviceFitness(); assert(fitnessOwns("a") && sends==1);
    now+=1; fitnessHeartbeat("a"); assert(!fitnessResume("b","key-a"));
    serviceFitness(); assert(owner<0 && sends==1);
    assert(!fitnessResume("b","key-a")); owner=42;
    assert(!fitnessResume("b","key-a") && owner==42); owner=-1;
    assert(std::string(fitnessMessage).find("30 Minuten")!=std::string::npos);
    assert(fitnessAcquire("a","key-a"));
    now+=10000; fitnessHeartbeat("a"); assert(fitnessSeen==now);
    assert(!fitnessRelease("b") && fitnessRelease("a"));
    assert(fitnessAcquire("a","key-a")); controlToken.clear();
    serviceFitness(); assert(owner<0);
    // New start: never acquire or clear history before program + limits are acknowledged.
    controlToken="configured"; latest.person=1; latest.program=47;
    profileBytes[15]=40; profileBytes[16]=150;
    assert(fitnessDefaultWatts()==200 && fitnessDefaultPulse()==150);
    assert(!fitnessStartTraining("a","key-a",2,120,140));
    assert(!fitnessStartTraining("a","key-a",1,123,140));
    assert(!fitnessStartTraining("a","key-a",1,120,79));
    trainingHistory.capture(1,true,1,1,true,100,120,80);
    const auto generation=trainingHistory.generation();
    assert(fitnessStartTraining("a","key-a",1,120,140));
    assert(queuedProgram==0 && owner<0 && trainingHistory.size()==1);
    assert(!fitnessResume("b","key-b"));
    assert(fitnessResume("b","key-a") && fitnessStartTab=="b");
    assert(fitnessResume("a","key-a") && fitnessStartTab=="a");
    serviceFitness(); assert(!profileTx.busy());
    queuedProgram=-1; requestedProgram=0; serviceFitness(); assert(!profileTx.busy());
    requestedProgram=-1; latest.program=0; serviceFitness();
    assert(profileTx.busy() && profileTx.freshLimits && owner<0);
    assert(trainingHistory.generation()==generation);
    profileTx.clear(); settingCount=0; fitnessStartAcked=false;
    serviceFitness(); assert(owner<0 && !fitnessStartBusy() && trainingHistory.size()==1);
    assert(fitnessStartTraining("a","key-a",1,120,140)); serviceFitness();
    assert(profileTx.busy());
    profileTx.clear(); settingCount=0; fitnessStartAcked=true; temporaryPowerLimit=120;
    serviceFitness(); assert(fitnessStartBusy() && owner<0 && trainingHistory.size()==1);
    fitnessStartVerified=true; serviceFitness(); assert(fitnessOwns("a") && !fitnessStartBusy());
    assert(trainingHistory.size()==0 && trainingHistory.generation()!=generation);
    assert(!fitnessTarget("a",3,0)); assert(fitnessRelease("a"));
    latest.program=47; assert(fitnessStartTraining("a","key-a",1,100,130));
    latest.person=2; serviceFitness(); assert(!fitnessStartBusy() && queuedProgram==-1 && owner<0);
}
