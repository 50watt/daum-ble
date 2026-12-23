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
