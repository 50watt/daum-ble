#pragma once
#include <array>
#include <cstdint>

// Heart Rate Measurement (0x2A37): flags 0 = 8-bit BPM, no optional fields.
inline std::array<uint8_t, 2> encodeHeartRate(uint8_t bpm) {
    return {{0x00, bpm}};
}
