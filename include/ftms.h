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
struct Command { uint8_t opcode; int power; Simulation sim; };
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
// Indoor Bike Data: speed (0.01 km/h), cadence (0.5 rpm), power (W), optional HR.
inline size_t bikeData(uint8_t* buf, unsigned speedKmh, unsigned rpm, int watts, unsigned pulse,
                       uint16_t distance100m, uint16_t elapsedSeconds, bool rpmValid=true, bool powerValid=true) {
    uint8_t* p=buf;
    put16(p, 0x0810 | (rpmValid ? 0x0004 : 0) | (powerValid ? 0x0040 : 0) | (pulse ? 0x0200 : 0));
    put16(p, speedKmh * 100);
    if (rpmValid) put16(p, rpm * 2);
    const uint32_t meters=uint32_t(distance100m)*100;
    *p++=meters; *p++=meters>>8; *p++=meters>>16;
    if (powerValid) put16(p, static_cast<uint16_t>(watts));
    if (pulse) *p++ = pulse;
    put16(p, elapsedSeconds);
    return p-buf;
}
}
