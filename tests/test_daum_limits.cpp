#include "daum_limits.h"
#include <cassert>
int main() {
    using namespace daum;
    assert(validPowerTarget(25) && validPowerTarget(800));
    assert(!validPowerTarget(20) && !validPowerTarget(805) && !validPowerTarget(801));
    assert(validProfilePowerUnits(0) && validProfilePowerUnits(160));
    assert(!validProfilePowerUnits(1) && !validProfilePowerUnits(161));
    TrainingProfile p{};
    assert(p.systemMassKg()==80 && p.effectiveMaxPower()==800 && !p.limitKnown);
    uint8_t reply[19]={0x74,3,0};
    reply[14]=100; reply[18]=50; // weight 75 kg, limit 250 W
    assert(decodeTrainingProfile(reply,19,3,2,p));
    assert(p.person==2 && p.weightKg==75 && p.systemMassKg()==85);
    assert(p.limitKnown && p.personalLimitW==250 && p.effectiveMaxPower()==250);
    assert(!decodeTrainingProfile(reply,18,3,2,p));
    assert(!decodeTrainingProfile(reply,19,4,2,p));
    assert(!decodeTrainingProfile(reply,19,3,0,p));
    assert(p.effectiveMaxPower()==250);
    reply[14]=255; reply[18]=60;
    assert(decodeTrainingProfile(reply,19,3,2,p));
    assert(p.systemMassKg()==80 && p.effectiveMaxPower()==300);
    reply[14]=101; reply[18]=0;
    assert(decodeTrainingProfile(reply,19,3,2,p) && p.weightKg==75.5 && p.systemMassKg()==85.5);
    reply[14]=110;
    assert(decodeTrainingProfile(reply,19,3,2,p) && p.weightKg==80 && p.systemMassKg()==90);
    unsigned raw=0, halves=0;
    assert(parseHalfUnits("75.5",halves) && encodeWeightHalfKg(halves,raw) && raw==101);
    assert(parseHalfUnits("80",halves) && encodeWeightHalfKg(halves,raw) && raw==110);
    assert(parseHalfUnits("30.0",halves) && encodeWeightHalfKg(halves,raw) && raw==10);
    assert(parseHalfUnits("150",halves) && encodeWeightHalfKg(halves,raw) && raw==250);
    assert(!encodeWeightHalfKg(59,raw) && !encodeWeightHalfKg(301,raw));
    assert(!parseHalfUnits("75.1",halves) && !parseHalfUnits("75.5x",halves) && !parseHalfUnits("-75",halves));
    assert(decodeWeightKg(9)==0 && decodeWeightKg(251)==0);
    reply[14]=70;
    assert(decodeTrainingProfile(reply,19,3,2,p) && p.limitKnown && p.personalLimitW==0 && p.effectiveMaxPower()==800);
    TrainingProfile previous{}; previous.person=2; previous.limitKnown=true; previous.personalLimitW=250;
    TrainingProfile unread{}; unread.person=2; unread.retainLimitFrom(previous);
    assert(!unread.limitKnown && unread.retainedLimit && unread.effectiveMaxPower()==250);
    TrainingProfile other{}; other.person=3; other.retainLimitFrom(previous);
    assert(!other.retainedLimit && other.effectiveMaxPower()==800);
    TrainingProfile disabled{}; disabled.person=2; disabled.limitKnown=true; disabled.retainLimitFrom(previous);
    assert(!disabled.retainedLimit && disabled.effectiveMaxPower()==800);
    reply[14]=0; reply[18]=2;
    assert(decodeTrainingProfile(reply,19,3,2,p) && !p.limitKnown && p.systemMassKg()==80 && p.effectiveMaxPower()==800);

    ProfileReferences refs{};
    uint8_t block[16]{}; block[6]=135; block[15]=40;
    assert(refs.read(1,block,16));
    refs.readPulseLimit(1,160);
    assert(refs.cardio(1)==135 && refs.watts(1)==200 && refs.pulse(1)==160);
    assert(refs.cardio(2)==-1 && refs.watts(2)==-1 && refs.pulse(2)==-1);
    block[6]=0; block[15]=0;
    assert(refs.read(1,block,16) && refs.cardio(1)==-1 && refs.watts(1)==0);
    refs={}; assert(refs.cardio(1)==-1 && refs.watts(1)==-1);
}
