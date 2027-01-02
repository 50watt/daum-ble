#include "daum_session.h"
#include "daum_experimental.h"
#include "daum_training.h"
#include <cassert>
#include <cstring>
#include <initializer_list>

int main() {
    // Invalid ranges, while retaining real 0xC1 and 0x81 pulse-state captures.
    uint8_t run[19]={0x40,0,0,1,0xc1,24,75,25,0,0,0,0,0,0,120,0x81,1,0,0};
    DaumRunData data{};
    assert(decodeDaumRunData(run,19,0,data));
    for (const unsigned pos : {2u,3u}) {
        const uint8_t old=run[pos]; run[pos]=255;
        assert(!decodeDaumRunData(run,19,0,data)); run[pos]=old;
    }
    run[5]=1; assert(decodeDaumRunData(run,19,0,data) && !data.valid(InvalidPower)); run[5]=24;
    run[4]=0; run[6]=200; assert(decodeDaumRunData(run,19,0,data) && !daum::stationary(data));
    run[6]=0; assert(decodeDaumRunData(run,19,0,data) && daum::stationary(data));
    run[4]=0xc1; run[6]=75;
    assert(daum::cockpit(0x2a).modernTrs && daum::cockpit(0x2a).runBytes==19);
    assert(daum::cockpit(0x64).modernTrs && !daum::cockpit(0xff).modernTrs);
    const uint8_t identity[]={0x73,0,1,2,3,4,5,6,7,8,0x2a};
    assert(daum::identityReply(identity,11,0) && !daum::identityReply(identity,10,0));
    assert(!daum::packetReady(17,19,100,false));
    assert(daum::packetReady(19,19,30,false));
    assert(!daum::packetReady(17,0,30,false));
    assert(daum::packetReady(17,0,100,false));
    assert(!daum::packetReady(1,2,50,false));

    daum::Profile old{{56,0,175,75,0,1,3,40,150,0,0,0}}, next=old;
    next.values[7]=41;
    uint8_t b0[19]={0x74,0,0},b1[19]={0x74,0,1};
    auto blocks=[&](const daum::Profile& v){
        std::memcpy(b0+11,v.values,8);
        std::memcpy(b1+3,v.values+8,4);
    };
    daum::ProfileTransaction tx; data.person=1; data.pedalling=false; data.rpm=0;
    for (unsigned i=0;i<7;++i) { auto changed=old; ++changed.values[i]; assert(!tx.begin(1,data.program,old,changed)); }
    assert(tx.begin(1,data.program,old,next));
    assert(tx.onRun(data)); blocks(old);
    assert(tx.onBlock(b0,19,0)); b1[3]=0; // physically changed HR limit
    assert(!tx.onBlock(b1,19,0));
    tx.clear(); assert(tx.begin(1,data.program,old,next));
    assert(tx.onRun(data)); blocks(old);
    assert(tx.onBlock(b0,19,0) && tx.onBlock(b1,19,0));
    data.person=2; assert(!tx.onRun(data)); data.person=1;
    assert(tx.onRun(data));
    uint8_t sent[15]{}, ack[16]{};
    assert(daum::personCommand(sent,0,1,next)==15);
    std::memcpy(ack,sent,15);
    ack[10]=80; assert(!tx.onAck(sent,15,ack,16)); ack[10]=sent[10];
    assert(tx.onAck(sent,15,ack,16)); assert(!tx.busy());
    // An echo confirms reception only. Stored 0x74 data need not change.
    assert(!tx.onAck(sent,15,ack,16));
    assert(tx.begin(1,data.program,old,next));
    const auto previousProgram=data.program;
    data.program=previousProgram+1; assert(!tx.onRun(data)); data.program=previousProgram;
    tx.clear();

    // Temporary limit transaction: only fields 7 and 8 change.
    old.values[9]=42; old.values[10]=12; old.values[11]=33;
    assert(!tx.beginLimits(0,0,120,140));
    assert(!tx.beginLimits(1,0,121,140));
    assert(!tx.beginLimits(1,0,120,79));
    data.program=0;
    assert(tx.beginLimits(1,0,120,140) && tx.onRun(data));
    blocks(old);
    assert(tx.onBlock(b0,19,0) && tx.onBlock(b1,19,0));
    for(unsigned i=0;i<daum::profileFields;++i)
        assert(tx.desired.values[i]==(i==7?24:i==8?140:old.values[i]));
    data.pedalling=true; assert(!tx.onRun(data)); data.pedalling=false;
    assert(tx.onRun(data));
    assert(daum::personCommand(sent,0,1,tx.desired)==15);
    std::memcpy(ack,sent,15);
    assert(tx.onAck(sent,15,ack,16) && !tx.busy());
    assert(tx.beginLimits(1,0,0,0)); tx.clear();
    data.program=9;
    assert(tx.beginLimits(1,9,180,135) && tx.onRun(data));
    blocks(old);
    assert(tx.onBlock(b0,19,0) && tx.onBlock(b1,19,0));
    for(unsigned i=0;i<daum::profileFields;++i)
        assert(tx.desired.values[i]==(i==7?36:i==8?135:old.values[i]));
    data.program=10; assert(!tx.onRun(data)); data.program=9;
    data.person=2; assert(!tx.onRun(data)); data.person=1;
    assert(tx.onRun(data));
    assert(daum::personCommand(sent,0,1,tx.desired)==15);
    std::memcpy(ack,sent,15);
    assert(tx.onAck(sent,15,ack,16) && !tx.busy());

    // A Watt-only transaction explicitly allows moving, keeps the known
    // temporary pulse limit and rejects wrong person/program or invalid RPM.
    data.program=9; data.person=1; data.pedalling=true; data.rpm=75;
    assert(tx.beginWattLimit(1,9,180,145));
    assert(tx.onRun(data)); blocks(old);
    assert(tx.onBlock(b0,19,0) && tx.onBlock(b1,19,0));
    for(unsigned i=0;i<daum::profileFields;++i)
        assert(tx.desired.values[i]==(i==7?36:i==8?145:old.values[i]));
    data.rpm=0; assert(!tx.checkRun(data)); data.rpm=75;
    data.program=10; assert(!tx.checkRun(data)); data.program=9;
    data.person=2; assert(!tx.checkRun(data)); data.person=1;
    assert(tx.onRun(data));
    assert(daum::personCommand(sent,0,1,tx.desired)==15);
    std::memcpy(ack,sent,15);
    ack[15]=2; assert(!tx.onAck(sent,15,ack,16));
    ack[15]=1; assert(!daum::personAck(sent,15,ack,16));
    ack[11]=144; assert(!tx.onAck(sent,15,ack,16)); ack[11]=sent[11];
    assert(tx.onAck(sent,15,ack,16) && !tx.busy());
    assert(tx.beginWattLimit(1,9,160,-1) && tx.onRun(data));
    blocks(old); assert(tx.onBlock(b0,19,0) && tx.onBlock(b1,19,0));
    assert(tx.desired.values[8]==old.values[8]); tx.clear();
    assert(!tx.beginWattLimit(1,9,161,145));
    assert(!tx.beginWattLimit(1,9,160,79));
    assert(std::strcmp(daumPulseStateLabel(130,1),"Zu niedrig")==0);
    assert(std::strcmp(daumPulseStateLabel(130,2),"Im Bereich")==0);
    assert(std::strcmp(daumPulseStateLabel(136,0x32),"Im Bereich")==0);
    assert(std::strcmp(daumPulseStateLabel(130,0x31),"Cockpit-Status unbekannt")==0);
    assert(std::strcmp(daumPulseStateLabel(130,0x33),"Cockpit-Status unbekannt")==0);
    assert(!*daumPulseStateLabel(0,0x32));
    assert(std::strcmp(daumPulseStateLabel(130,3),"Zu hoch")==0);
    assert(std::strcmp(daumPulseStateLabel(130,0x81),"Cockpit-Status unbekannt")==0);
    assert(!*daumPulseStateLabel(0,3));
    using daum::TrainingAction; using daum::TrainingPhase;
    assert(daum::trainingAction(7,0,TrainingPhase::Idle,true,false)==TrainingAction::StartWire);
    assert(daum::trainingAction(7,0,TrainingPhase::Idle,true,true)==TrainingAction::LocalStart);
    assert(daum::trainingAction(7,0,TrainingPhase::Paused,true,true)==TrainingAction::LocalStart);
    assert(daum::trainingAction(8,2,TrainingPhase::Running,true,true)==TrainingAction::LocalPause);
    assert(daum::trainingAction(8,1,TrainingPhase::Running,false,true)==TrainingAction::Reject);
    assert(daum::trainingAction(1,0,TrainingPhase::Paused,true,true)==TrainingAction::Reject);
    assert(daum::trainingAction(8,1,TrainingPhase::Running,true,true)==TrainingAction::StopWire);

    assert(daum::distanceProgram(39) && daum::distanceProgram(72) && !daum::distanceProgram(0));
    assert(daum::estimatedSpeedDeciKmh(75,1)==165);
    assert(daum::estimatedSpeedDeciKmh(75,28)==417);
    assert(daum::estimatedSpeedDeciKmh(75,29)==0);
    uint8_t f[6]{};
    assert(daum::experimentalSlope(f,0,5.0f)==6);
    const uint8_t expected[]={0x55,0,0,0,0xa0,0x40};
    assert(std::memcmp(f,expected,6)==0);
    assert(!daum::experimentalSlope(f,0,99.f));
    assert(daum::experimentalBikeType(f,0,1)==5 && f[4]==1);
    assert(!daum::experimentalBikeType(f,0,2));
    const uint8_t gear[]={0x53,0,12};
    assert(daum::controlAck(gear,3,gear,3));
    assert(!daum::controlAck(gear,3,gear,0));
    const uint8_t pulse[]={0x52,0,130}, wrong[]={0x52,0,131};
    assert(daum::controlAck(pulse,3,pulse,3));
    assert(!daum::controlAck(pulse,3,wrong,3));
}
