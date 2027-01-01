#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "daum_limits.h"

namespace ftms {
constexpr int minPower = daum::minPowerW;
constexpr int maxPower = daum::maxPowerW;
inline void powerRange(uint8_t* buf) {
    buf[0]=uint8_t(minPower); buf[1]=uint8_t(minPower>>8);
    buf[2]=uint8_t(maxPower); buf[3]=uint8_t(maxPower>>8);
    buf[4]=uint8_t(daum::powerStepW); buf[5]=0;
}
enum Result : uint8_t { Success=1, Unsupported=2, Invalid=3, Failed=4, NotPermitted=5 };
inline uint16_t u16(const uint8_t* p) { return p[0] | (uint16_t(p[1]) << 8); }
inline int16_t s16(const uint8_t* p) { return static_cast<int16_t>(u16(p)); }
inline void put16(uint8_t*& p, uint16_t n) { *p++=n; *p++=n>>8; }
struct Simulation { int16_t wind, grade; uint8_t crr, cw; };
// Bounded technical event log. Never store target heart rate or peer identity.
struct Trace {
    struct Event { uint32_t seconds; int16_t watts; uint8_t stage, op, result; };
    static constexpr unsigned capacity=8;
    Event events[capacity]{};
    unsigned next=0,count=0;
    uint32_t replies=0,rejected=0,sent=0,acked=0;
    int op=-1,result=-1,requestedW=-1,sentW=-1,ackW=-1;
    const char* release="—";
    void add(uint32_t seconds,uint8_t stage,uint8_t opcode,int watts=-1,uint8_t res=0) {
        events[next]={seconds,int16_t(watts),stage,opcode,res};
        next=(next+1)%capacity;
        if (count<capacity) ++count;
    }
    const Event& newest(unsigned i) const { return events[(next+capacity-1-i)%capacity]; }
};

struct Command { uint8_t opcode; int power; Simulation sim; uint8_t pulse; };
inline bool controlProgram(unsigned program) { return program==0 || program==47; }
inline Result parse(const uint8_t* p, size_t n, Command& out, int maximum=maxPower) {
    if (!p || !n) return Invalid;
    out = {};
    out.opcode = p[0];
    switch (p[0]) {
    case 0x00: case 0x01: case 0x07:
        return n == 1 ? Success : Invalid;
    case 0x08:
        return n == 2 && (p[1] == 1 || p[1] == 2) ? Success : Invalid;
    case 0x05: {
        if (n != 3) return Invalid;
        const int w = s16(p+1);
        // Accept whole-Watt targets from FTMS clients, even if they ignore
        // the advertised 5 W increment. Never round an out-of-range request
        // into the allowed range or round above the active training limit.
        if (w<minPower || w>maxPower || w>maximum) return Invalid;
        const int step=daum::powerStepW;
        int rounded=(w+step/2)/step*step;
        if (rounded>maximum) rounded=maximum-maximum%step;
        if (!daum::validPowerTarget(rounded,maximum) || rounded>maxPower) return Invalid;
        out.power = rounded;
        return Success;
    }
    case 0x06:
        if (n!=2 || p[1]<daum::minPulseLimit || p[1]>daum::maxPulseBpm) return Invalid;
        out.pulse=p[1]; return Success;
    case 0x11:
        if (n != 7) return Invalid;
        out.sim = {s16(p+1), s16(p+3), p[5], p[6]};
        // These are FTMS signed 16-bit simulation inputs, not native Daum
        // slope commands. Bound the calculated output by the power range.
        return Success;
    default: return Unsupported;
    }
}
// Virtual road load with rider + virtual bike mass. The Daum reports
// integer km/h, so this is an approximation.
inline int simulatedPower(const Simulation& s, unsigned speedKmh,
                          double systemMassKg=daum::fallbackSystemKg, int maximum=maxPower) {
    const double v = speedKmh / 3.6;
    if (v <= 0) return minPower;
    const double angle = std::atan(s.grade / 10000.0);
    const double air = v + s.wind / 1000.0;
    const double force = systemMassKg * 9.80665 * (std::sin(angle) + s.crr / 10000.0 * std::cos(angle))
                       + (s.cw / 100.0) * air * std::abs(air);
    double watts = force * v;
    if (watts < minPower) watts = minPower;
    if (maximum>maxPower) maximum=maxPower;
    if (maximum<minPower) maximum=minPower;
    maximum-=maximum%daum::powerStepW;
    if (watts > maximum) watts = maximum;
    return int(watts / daum::powerStepW + 0.5) * daum::powerStepW;
}
// Averages cover a fully observed cockpit session, not a partial attachment.
struct BikeExtras { int speed=-1, cadence=-1, power=-1, kcal=-1; };
struct BikeAverages {
    bool observed=false, complete=false;
    unsigned person=0, program=0, elapsed=0, seconds=0;
    uint32_t speed=0, cadence=0, power=0;
    void reset() { *this={}; }
    BikeExtras update(unsigned who,unsigned prog,unsigned time,unsigned kmh,unsigned rpm,unsigned watts,bool valid) {
        if (!observed || person!=who || program!=prog || time<elapsed) {
            reset(); observed=true; complete=time==0; person=who; program=prog; elapsed=time;
        }
        const unsigned delta=time-elapsed;
        elapsed=time;
        if (!valid || delta>3) complete=false;
        if (complete && delta) {
            seconds+=delta; speed+=kmh*delta; cadence+=rpm*delta; power+=watts*delta;
        }
        BikeExtras e;
        if (complete && seconds) {
            e.speed=int((uint64_t(speed)*100+seconds/2)/seconds);
            e.cadence=int((cadence*2+seconds/2)/seconds);
            e.power=int((power+seconds/2)/seconds);
        }
        return e;
    }
};
inline int realEnergyKcal(bool present,unsigned person,unsigned elapsed,uint16_t real100J) {
    if (!present || person==0 || person>daum::maxPerson || (!real100J && elapsed)) return -1;
    return int((uint32_t(real100J)*100+2092)/4184);
}
// Indoor Bike Data: speed (0.01 km/h), cadence (0.5 rpm), power (W), optional HR.
inline size_t bikeData(uint8_t* buf, unsigned speedKmh, unsigned rpm, int watts, unsigned pulse,
                       uint16_t distance100m, uint16_t elapsedSeconds, bool rpmValid=true, bool powerValid=true, BikeExtras extras={}, bool more=false) {
    uint8_t* p=buf;
    const uint16_t extraFlags=(extras.speed>=0 ? 2 : 0) | (extras.cadence>=0 ? 8 : 0) |
        (extras.power>=0 ? 128 : 0) | (extras.kcal>=0 ? 256 : 0);
    put16(p, extraFlags | (more ? 1 : (0x0810 | (rpmValid ? 0x0004 : 0) |
        (powerValid ? 0x0040 : 0) | (pulse ? 0x0200 : 0))));
    if (!more) put16(p, speedKmh * 100);
    if (extras.speed>=0) put16(p,extras.speed);
    if (!more && rpmValid) put16(p, rpm * 2);
    if (extras.cadence>=0) put16(p,extras.cadence);
    const uint32_t meters=uint32_t(distance100m)*100;
    if (!more) { *p++=meters; *p++=meters>>8; *p++=meters>>16; }
    if (!more && powerValid) put16(p, static_cast<uint16_t>(watts));
    if (extras.power>=0) put16(p,extras.power);
    if (extras.kcal>=0) { put16(p,extras.kcal); put16(p,0xffff); *p++=0xff; }
    if (!more && pulse) *p++ = pulse;
    if (!more) put16(p, elapsedSeconds);
    return p-buf;
}
}
