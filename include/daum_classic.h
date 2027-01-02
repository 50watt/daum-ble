#pragma once

#include <cstddef>
#include <cstdint>
#include "daum_limits.h"

// Invalid measurement fields remain raw for diagnosis. They must not be
// published as valid values or used as inputs to control.
enum DaumInvalidField : uint8_t {
    InvalidPower=1, InvalidRpm=2, InvalidSpeed=4, InvalidPulse=8, InvalidGear=16
};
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
    uint8_t invalidFields;
    bool valid(DaumInvalidField field) const { return !(invalidFields & field); }
    bool controlMeasurementsValid() const { return valid(InvalidPower) && valid(InvalidRpm); }
    unsigned measuredRpm() const { return pedalling ? rpm : 0; }
    unsigned measuredWatts() const {
        return pedalling && (!valid(InvalidRpm) || rpm) ? watts : 0;
    }
    unsigned measuredSpeed() const { return pedalling && (!valid(InvalidRpm) || rpm) ? speed : 0; }
};

// RS232 v1.4.4 p. 9, plus 8008 TRS observation: 0x32 when the
// cockpit displayed OK (2027-01-02). Do not infer the meaning of
// other high bits or ASCII-like codes; 0x81 remains unverified.
inline const char* daumPulseStateLabel(unsigned pulse,unsigned state) {
    if (!pulse || pulse>daum::maxPulseBpm) return "";
    switch (state) {
        case 1:return "Zu niedrig";
        case 2: case 0x32:return "Im Bereich";
        case 3:return "Zu hoch";
        case 4:return "Pulswarnung";
        case 5:return "Leistungsreduktion";
        default:return "Cockpit-Status unbekannt";
    }
}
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
    if (data[2]>daum::maxProgram || data[3]>daum::maxPerson || (data[4] & 0x3c)!=0)
        return false;
    uint8_t invalid=0;
    const int watts=int(data[5])*daum::powerStepW;
    if (!daum::validPowerTarget(watts) && (watts!=0 || (data[4]&1))) invalid|=InvalidPower;
    if (data[6]>daum::maxRpm) invalid|=InvalidRpm;
    if (data[7]>daum::maxSpeedKmh) invalid|=InvalidSpeed;
    if (data[14]>daum::maxPulseBpm) invalid|=InvalidPulse;
    if (data[16]>daum::maxGear) invalid|=InvalidGear;

    const DaumRunData decoded = {
        static_cast<uint16_t>(watts),
        data[6], data[14], data[16], data[2], data[3],
        (data[4] & 1) != 0, (data[4] & 0x80) != 0,
        data[7], data[15],
        static_cast<uint16_t>(data[8] | (data[9]<<8)),
        static_cast<uint16_t>(data[10] | (data[11]<<8)),
        static_cast<uint16_t>(data[12] | (data[13]<<8)),
        static_cast<uint16_t>(length == 19 ? data[17] | (data[18]<<8) : 0),
        length == 19, invalid
    };
    result = decoded;
    return true;
}


// Set_Prog is only sent when no other controller owns the ergometer.
inline bool validDaumProgram(unsigned program) { return program <= daum::maxProgram; }
inline bool maySelectDaumProgram(bool fresh, bool pedalling, bool owned,
                                 bool simulation, bool busy) {
    return fresh && !pedalling && !owned && !simulation && !busy;
}
inline bool validDaumProgramAck(const uint8_t* data, std::size_t length,
                                uint8_t address, uint8_t program) {
    return data && length==4 && data[0]==0x23 && data[1]==address &&
           data[2]==program && data[3]==0;
}

