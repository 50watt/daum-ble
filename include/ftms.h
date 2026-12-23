#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>

namespace ftms {
constexpr int minPower = 25;
constexpr int maxPower = 200; // Conservative local ceiling, watts.
enum Result : uint8_t { Success=1, Unsupported=2, Invalid=3, Failed=4, NotPermitted=5 };
inline uint16_t u16(const uint8_t* p) { return p[0] | (uint16_t(p[1]) << 8); }
inline int16_t s16(const uint8_t* p) { return static_cast<int16_t>(u16(p)); }
inline void put16(uint8_t*& p, uint16_t n) { *p++=n; *p++=n>>8; }
struct Simulation { int16_t wind, grade; uint8_t crr, cw; };
struct Command { uint8_t opcode; int power; Simulation sim; };
inline Result parse(const uint8_t* p, size_t n, Command& out) {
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
        int w = s16(p+1);
        if (w < minPower || w > maxPower || w % 5) return Invalid;
        out.power = w;
        return Success;
    }
    case 0x11:
        if (n != 7) return Invalid;
        out.sim = {s16(p+1), s16(p+3), p[5], p[6]};
        // Limit extreme grades and wind to the range supported by this bridge.
        if (out.sim.wind < -10000 || out.sim.wind > 10000 ||
            out.sim.grade < -1500 || out.sim.grade > 1500) return Invalid;
        return Success;
    default: return Unsupported;
    }
}
// Virtual road load, using a fixed 80 kg system mass and a wind coefficient
// in N/(m/s)^2. The Daum reports integer km/h, so this is an approximation.
inline int simulatedPower(const Simulation& s, unsigned speedKmh) {
    const double v = speedKmh / 3.6;
    if (v <= 0) return minPower;
    const double angle = std::atan(s.grade / 10000.0);
    const double air = v + s.wind / 1000.0;
    const double force = 80 * 9.80665 * (std::sin(angle) + s.crr / 10000.0 * std::cos(angle))
                       + (s.cw / 100.0) * air * std::abs(air);
    double watts = force * v;
    if (watts < minPower) watts = minPower;
    if (watts > maxPower) watts = maxPower;
    return int(watts / 5 + 0.5) * 5;
}
// Indoor Bike Data: speed (0.01 km/h), cadence (0.5 rpm), power (W), optional HR.
inline size_t bikeData(uint8_t* buf, unsigned speedKmh, unsigned rpm, int watts, unsigned pulse,
                       uint16_t distance100m, uint16_t elapsedSeconds) {
    uint8_t* p=buf;
    put16(p, 0x0854 | (pulse ? 0x0200 : 0));
    put16(p, speedKmh * 100);
    put16(p, rpm * 2);
    const uint32_t meters=uint32_t(distance100m)*100;
    *p++=meters; *p++=meters>>8; *p++=meters>>16;
    put16(p, static_cast<uint16_t>(watts));
    if (pulse) *p++ = pulse;
    put16(p, elapsedSeconds);
    return p-buf;
}
}
