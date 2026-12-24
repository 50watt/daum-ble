#pragma once

#include <cstddef>
#include <cstdint>

struct DaumRunData {
    uint16_t watts;
    uint8_t rpm;
    uint8_t pulse;
    uint8_t gear;
    uint8_t program;
    uint8_t person;
    bool pedalling;
    bool programSet;
    uint8_t speed, pulseState;
    uint16_t distanceDeciKm, elapsedSeconds, energy100J, realEnergy100J;
    bool hasRealEnergy;
};

// Decode a complete Classic Run_Daten response, excluding transport framing.
// Accept the 17-byte older example and the 19-byte 2003 specification.
// The caller must assemble a complete response before calling this function.
inline bool decodeDaumRunData(const uint8_t* data, std::size_t length,
                               uint8_t address, DaumRunData& result) {
    if (!data || (length != 17 && length != 19)) return false;
    if ((data[0] != 0x40 && data[0] != 0x41) || data[1] != address) return false;
    // The 8008 TRS has also been observed sending 0x02/0x03.
    // Bit 0 tracks pedalling in the captured frames. Bit 1 is undocumented.
    // The user's 8008 TRS also returned 0xC1. Bit 6 is observed but
    // its meaning is unverified. Preserve the existing interpretation of bits 0 and 7.
    if (data[2]>79 || data[3]>4 || data[7]>99 ||
        (data[4] & 0x3c) != 0 || data[5] > 160 ||
        (data[5] > 0 && data[5] < 5) || (data[5]==0 && (data[4]&1)) ||
        data[6] > 199 || data[14] > 199 || data[16]>28)
        return false;

    const DaumRunData decoded = {
        static_cast<uint16_t>(data[5] * 5),
        data[6], data[14], data[16], data[2], data[3],
        (data[4] & 1) != 0, (data[4] & 0x80) != 0,
        data[7], data[15],
        static_cast<uint16_t>(data[8] | (data[9]<<8)),
        static_cast<uint16_t>(data[10] | (data[11]<<8)),
        static_cast<uint16_t>(data[12] | (data[13]<<8)),
        static_cast<uint16_t>(length == 19 ? data[17] | (data[18]<<8) : 0),
        length == 19
    };
    result = decoded;
    return true;
}


// Set_Prog is only sent when no other controller owns the ergometer.
inline bool validDaumProgram(unsigned program) { return program <= 79; }
inline bool maySelectDaumProgram(bool fresh, bool pedalling, bool owned,
                                 bool simulation, bool busy) {
    return fresh && !pedalling && !owned && !simulation && !busy;
}
inline bool validDaumProgramAck(const uint8_t* data, std::size_t length,
                                uint8_t address, uint8_t program) {
    return data && length==4 && data[0]==0x23 && data[1]==address &&
           data[2]==program && data[3]==0;
}

