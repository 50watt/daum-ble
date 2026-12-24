#pragma once
// Encoders for commands used by Incyclist and ergoFACE, not documented by
// Daum v1.4.4. Intentionally NOT connected to the transport or any user command.
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <limits>
namespace daum {
inline size_t experimentalSlope(uint8_t* out, uint8_t address,float slope) {
    static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,"IEEE-754 float required");
    if (!out || !std::isfinite(slope) || slope<-15 || slope>15) return 0;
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
