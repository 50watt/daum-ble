#pragma once
// Encoders for commands used by Incyclist and ergoFACE, not documented by
// Daum v1.4.4. Protocol evidence (independent implementations):
// https://github.com/incyclist/devices/blob/main/src/serial/daum/classic/comms.ts
// https://github.com/sta-hems/daumUSB2BLE/blob/master/USB/daumUSB.js
// A matching response header is not a readback of the requested setting.
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <limits>
#include "daum_limits.h"
namespace daum {
inline bool nativeSetting(uint8_t op) { return op==0x55 || op==0x69; }
inline size_t nativeReplyLength(uint8_t op) {
    return op==0x55 ? 6 : op==0x69 ? 3 : 0;
}
inline bool nativeSettingAck(uint8_t op, uint8_t address, const uint8_t* reply, size_t length) {
    const size_t expected=nativeReplyLength(op);
    return expected && reply && length==expected && reply[0]==op && reply[1]==address;
}
// Strict decimal percent (one fractional digit). Invalid text must never mean 0%.
inline bool parseNativeGrade(const char* input, float& grade) {
    if (!input || !*input) return false;
    bool negative=*input=='-';
    if (negative) ++input;
    if (*input<'0' || *input>'9') return false;
    unsigned whole=0, digits=0;
    while (*input>='0' && *input<='9') {
        if (++digits>2) return false;
        whole=whole*10+unsigned(*input++-'0');
    }
    unsigned tenths=0;
    if (*input=='.') {
        ++input;
        if (*input<'0' || *input>'9') return false;
        tenths=unsigned(*input++-'0');
    }
    if (*input || whole*10+tenths>experimentalSlopeLimitPercent*10) return false;
    grade=(whole*10+tenths)/10.0f;
    if (negative) grade=-grade;
    return true;
}
inline bool nativeSlopeZero(const uint8_t* frame, size_t length) {
    // Includes IEEE-754 negative zero.
    return frame && length==6 && frame[0]==0x55 && !frame[2] && !frame[3] &&
           !frame[4] && !(frame[5]&0x7f);
}

inline size_t experimentalSlope(uint8_t* out, uint8_t address,float slope) {
    static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,"IEEE-754 float required");
    if (!out || !std::isfinite(slope) || slope<-experimentalSlopeLimitPercent || slope>experimentalSlopeLimitPercent) return 0;
    uint32_t bits; std::memcpy(&bits,&slope,4);
    out[0]=0x55; out[1]=address;
    for (unsigned i=0;i<4;++i) out[i+2]=uint8_t(bits>>(8*i));
    return 6;
}
inline size_t experimentalBikeType(uint8_t* out,uint8_t address,unsigned type) {
    if (!out || type>1) return 0;
    out[0]=0x69; out[1]=address; out[2]=0; out[3]=0; out[4]=uint8_t(type);
    return 5;
}
}
