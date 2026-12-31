#include "daum_commands.h"
#include <cassert>
int main() {
    const uint8_t start[]={0x21,0}, started[]={0x21,0,0}, moving[]={0x21,0,1};
    const uint8_t stop[]={0x22,1}, stopped[]={0x22,1,0};
    const uint8_t watt[]={0x51,0,24}, wrong[]={0x51,0,25};
    assert(daum::controlAck(start,2,started,3));
    assert(!daum::controlAck(start,2,moving,3));
    assert(!daum::controlAck(start,2,started,2));
    assert(daum::controlAck(stop,2,stopped,3));
    assert(daum::controlAck(watt,3,watt,3));
    assert(!daum::controlAck(watt,3,wrong,3));
    assert(daum::validDate(2028,2,29) && !daum::validDate(2027,2,29));
    assert(!daum::validDate(2026,4,31) && !daum::validTime(24,0,0));
    daum::Profile profile{{56,0,175,75,0,1,3,0,150,0,0,0}};
    uint8_t frame[15]{}, ack[16]{};
    assert(daum::personCommand(frame,0,2,profile)==15);
    for (unsigned i=0;i<15;++i) ack[i]=frame[i];
    assert(daum::personAck(frame,15,ack,16));
    ack[2]=1; assert(!daum::personAck(frame,15,ack,16));
    ack[2]=2; ack[3]++; assert(!daum::personAck(frame,15,ack,16));
    ack[3]--; ack[15]=1; assert(!daum::personAck(frame,15,ack,16));
    assert(!daum::personCommand(frame,0,5,profile));
    profile.values[2]=0; assert(!daum::validProfile(profile));
    daum::Profile sample{{42,1,180,101,35,2,4,40,150,0,0,0}};
    assert(daum::personCommand(frame,0,1,sample)==15);
    assert(frame[0]==0x24 && frame[2]==1 && frame[6]==101 && frame[7]==35 && frame[10]==40);
    sample.values[4]=111; assert(!daum::validProfile(sample));
    sample.values[4]=35; sample.values[7]=161; assert(!daum::validProfile(sample));
    const uint8_t resetReply[]={0x12,2};
    assert(daum::resetAck(2,resetReply,2));
    assert(!daum::resetAck(1,resetReply,2) && !daum::resetAck(2,resetReply,1));
    // A plausible full profile with a high but supported pulse/power
    // limit must not block an otherwise valid age-only change.
    daum::Profile full{{45,0,180,90,40,1,3,68,160,0,0,0}};
    assert(daum::validProfile(full));
    full.values[0]=46;
    assert(daum::personCommand(frame,0,1,full)==15);
    assert(frame[3]==46 && frame[10]==68 && frame[11]==160);
    const uint8_t dateReply[]={0x62,0};
    assert(daum::settingAck(0x64,0,dateReply,2));
}
