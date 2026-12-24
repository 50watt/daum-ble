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
    reply[14]=75; reply[18]=50; // weight 75 kg, limit 250 W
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
    reply[14]=70; reply[18]=0;
    assert(decodeTrainingProfile(reply,19,3,2,p) && p.limitKnown && p.personalLimitW==0 && p.effectiveMaxPower()==800);
    TrainingProfile previous{}; previous.person=2; previous.limitKnown=true; previous.personalLimitW=250;
    TrainingProfile unread{}; unread.person=2; unread.retainLimitFrom(previous);
    assert(!unread.limitKnown && unread.retainedLimit && unread.effectiveMaxPower()==250);
    TrainingProfile other{}; other.person=3; other.retainLimitFrom(previous);
    assert(!other.retainedLimit && other.effectiveMaxPower()==800);
    TrainingProfile disabled{}; disabled.person=2; disabled.limitKnown=true; disabled.retainLimitFrom(previous);
    assert(!disabled.retainedLimit && disabled.effectiveMaxPower()==800);
    reply[18]=2;
    assert(decodeTrainingProfile(reply,19,3,2,p) && !p.limitKnown && p.systemMassKg()==80 && p.effectiveMaxPower()==800);
}
