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
    uint8_t b[25]{};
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
    const uint8_t hr[]={6,135}, low[]={6,79}, highHr[]={6,200};
    assert(ftms::parse(hr,2,c)==ftms::Success && c.pulse==135);
    assert(ftms::parse(low,2,c)==ftms::Invalid && ftms::parse(highHr,2,c)==ftms::Invalid);
    assert(ftms::parse(hr,1,c)==ftms::Invalid);
    ftms::BikeAverages averages;
    assert(averages.update(1,0,0,0,0,0,true).power==-1);
    assert(averages.update(1,0,1,20,60,100,true).speed==2000);
    auto e=averages.update(1,0,3,23,90,160,true);
    assert(e.speed==2200 && e.cadence==160 && e.power==140);
    assert(averages.update(1,0,7,23,90,160,true).power==-1);
    assert(averages.update(2,0,7,23,90,160,true).power==-1);
    assert(averages.update(2,0,0,0,0,0,true).power==-1);
    assert(averages.update(2,0,1,20,60,100,true).power==100);
    assert(averages.update(2,0,2,20,60,100,false).power==-1);
    assert(ftms::realEnergyKcal(true,1,60,4184)==100);
    assert(ftms::realEnergyKcal(false,1,60,4184)==-1);
    assert(ftms::realEnergyKcal(true,0,60,4184)==-1);
    assert(ftms::realEnergyKcal(true,1,60,0)==-1);
    e.kcal=100;
    assert(ftms::bikeData(b,20,75,120,130,12,32,true,true,e)==25);
    assert(ftms::u16(b)==0x0bde && ftms::u16(b+4)==2200);
    assert(ftms::bikeData(b,20,75,120,130,12,32,true,true,e,true)==13);
    assert(ftms::u16(b)==0x018b && ftms::u16(b+2)==2200 &&
           ftms::u16(b+4)==160 && ftms::u16(b+6)==140 &&
           ftms::u16(b+8)==100 && ftms::u16(b+10)==0xffff && b[12]==0xff);
    ftms::Trace trace;
    for (unsigned i=0;i<10;++i) trace.add(i,1,0x51,135);
    assert(trace.count==8 && trace.newest(0).seconds==9 && trace.newest(7).seconds==2);
}
