#include "ftms.h"
#include <cassert>
int main() {
    ftms::Command c{};
    const uint8_t power[] = {5, 120, 0}, nonStep[] = {5, 121, 0};
    assert(ftms::parse(power, 3, c) == ftms::Success && c.power == 120);
    assert(ftms::parse(nonStep, 3, c) == ftms::Success && c.power == 120);
    const uint8_t high[]={5,0x20,0x03}, tooHigh[]={5,0x25,0x03};
    const uint8_t p250[]={5,250,0}, p255[]={5,255,0}, p20[]={5,20,0};
    assert(ftms::parse(high,3,c)==ftms::Success && c.power==800);
    assert(ftms::parse(tooHigh,3,c)==ftms::Invalid);
    assert(ftms::parse(p20,3,c)==ftms::Invalid);
    assert(ftms::parse(p250,3,c,250)==ftms::Success);
    assert(ftms::parse(p255,3,c,250)==ftms::Invalid);
    // Exhaustively check supported whole-Watt targets and all 5 W limits.
    for (int limit=25; limit<=800; limit+=5) {
        for (int w=24; w<=801; ++w) {
            const uint8_t packet[]={5,uint8_t(w),uint8_t(w>>8)};
            const auto result=ftms::parse(packet,3,c,limit);
            if (w<25 || w>limit) assert(result==ftms::Invalid);
            else {
                assert(result==ftms::Success);
                assert(c.power==(w+2)/5*5);
                assert(c.power<=limit && daum::validPowerTarget(c.power,limit));
                assert(std::abs(c.power-w)<=2);
            }
        }
    }
    const uint8_t p134[]={5,134,0}, p137[]={5,137,0}, p24[]={5,24,0};
    const uint8_t negative[]={5,0xff,0xff}, p801[]={5,0x21,0x03};
    assert(ftms::parse(p134,3,c)==ftms::Success && c.power==135);
    assert(ftms::parse(p137,3,c)==ftms::Success && c.power==135);
    assert(ftms::parse(p134,3,c,134)==ftms::Success && c.power==130);
    assert(ftms::parse(p134,3,c,130)==ftms::Invalid);
    assert(ftms::parse(p24,3,c)==ftms::Invalid);
    assert(ftms::parse(negative,3,c)==ftms::Invalid);
    assert(ftms::parse(p801,3,c)==ftms::Invalid);
    assert(ftms::parse(p134,2,c)==ftms::Invalid);
    uint8_t range[6]{}; ftms::powerRange(range);
    assert(ftms::u16(range)==25 && ftms::u16(range+2)==800 && ftms::u16(range+4)==5);
    const uint8_t sim[] = {0x11, 0, 0, 0xf4, 1, 40, 50};
    assert(ftms::parse(sim, 7, c) == ftms::Success && c.sim.grade == 500);
    assert(ftms::simulatedPower(c.sim,20)>=25);
    const ftms::Simulation slope{0,500,40,0};
    assert(ftms::simulatedPower(slope,20,100)>ftms::simulatedPower(slope,20,60));
    // Half-kilogram resolution must reach the resistance calculation.
    const ftms::Simulation halfMass{0,550,0,0};
    assert(ftms::simulatedPower(halfMass,10,85)==125);
    assert(ftms::simulatedPower(halfMass,10,85.5)==130);
    const uint8_t extreme[]={0x11,0xff,0x7f,0xff,0x7f,255,255};
    assert(ftms::parse(extreme,7,c)==ftms::Success);
    assert(ftms::simulatedPower(c.sim,99,260)==800);
    assert(ftms::simulatedPower(c.sim,99,260,250)==250);
    assert(ftms::simulatedPower(c.sim,0,260,250)==25);
    const ftms::Simulation downhill{0,-1200,0,0};
    assert(ftms::simulatedPower(downhill,20,80)==25);
    uint8_t b[16]{};
    assert(ftms::bikeData(b, 20, 75, 120, 130, 12, 32) == 14);
    assert(b[0] == 0x54 && b[1] == 0x0a && b[4] == 150);
    assert(b[6] == 0xb0 && b[7] == 4 && b[9] == 120 && b[11] == 130);
    assert(b[12] == 32 && b[13] == 0);
    assert(ftms::bikeData(b,20,255,805,0,12,32,false,false)==9);
    assert(ftms::u16(b)==0x0810);
    assert(ftms::bikeData(b,20,75,805,130,12,32,true,false)==12);
    assert(ftms::u16(b)==0x0a14);
    assert(ftms::bikeData(b,20,255,120,0,12,32,false,true)==11);
    assert(ftms::u16(b)==0x0850);
}
