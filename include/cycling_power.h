#pragma once

#include <array>
#include <cstdint>

struct CyclingPowerSample {
    int16_t watts;
    uint16_t crankRevolutions;
    uint16_t lastCrankEventTime;
};

// Cycling Power Measurement with crank revolution data, in little endian.
inline std::array<uint8_t, 8> encodeCyclingPower(const CyclingPowerSample& sample) {
    const uint16_t power = static_cast<uint16_t>(sample.watts);
    return {{
        0x20, 0x00,
        static_cast<uint8_t>(power),
        static_cast<uint8_t>(power >> 8),
        static_cast<uint8_t>(sample.crankRevolutions),
        static_cast<uint8_t>(sample.crankRevolutions >> 8),
        static_cast<uint8_t>(sample.lastCrankEventTime),
        static_cast<uint8_t>(sample.lastCrankEventTime >> 8)
    }};
}

// CSC crank-only measurement: cumulative revolutions and last event in 1/1024 s.
inline std::array<uint8_t,5> encodeCsc(uint16_t rev,uint16_t time) {
    return {{2,uint8_t(rev),uint8_t(rev>>8),uint8_t(time),uint8_t(time>>8)}};
}
