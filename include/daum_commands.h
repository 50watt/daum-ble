#pragma once
#include <cstddef>
#include <cstdint>
#include "daum_limits.h"

namespace daum {
// The 2003 interface returns a status byte for Start/Stop, not an echo.
inline bool controlAck(const uint8_t* sent, size_t sentSize,
                       const uint8_t* reply, size_t size) {
    if (!sent || !reply || sentSize<2 || size<2 || reply[0]!=sent[0]) return false;
    if (sent[0]==0x21 || sent[0]==0x22)
        return sentSize==2 && size==3 && reply[1]==sent[1] && reply[2]==0;
    if (sent[0]==0x51 || sent[0]==0x52 || sent[0]==0x53)
        return sentSize==3 && size==3 && reply[1]==sent[1] && reply[2]==sent[2];
    return false;
}
inline bool validTime(unsigned h, unsigned m, unsigned s) {
    return h<24 && m<60 && s<60;
}
inline bool validDate(unsigned year, unsigned month, unsigned day) {
    if (year<2001 || year>2099 || month<1 || month>12 || day<1) return false;
    const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return day<=days[month-1]+(month==2 && year%4==0 ? 1 : 0);
}
// Age, sex, height, weight, fat, coaching level/frequency and limits.
struct Profile { uint8_t values[profileFields]{}; };
inline bool validProfile(const Profile& p) {
    const auto* v=p.values;
    return (v[0]==0 || (v[0]>=minAge && v[0]<=maxAge)) && v[1]<=2 &&
        v[2]>=minHeightCm && v[2]<=maxHeightCm && validWeightRaw(v[3]) &&
        v[4]<=maxFatHalfPercent && v[5]<=3 && v[6]>=minCoachingDays && v[6]<=maxCoachingDays &&
        validProfilePowerUnits(v[7]) &&
        (v[8]==0 || v[8]>=minPulseLimit) && v[8]<=maxPulseBpm &&
        v[9]<=profileInputMax[9] && v[10]<=profileInputMax[10] && v[11]<=profileInputMax[11];
}
inline size_t personCommand(uint8_t* out, uint8_t address, unsigned slot, const Profile& p) {
    if (!out || slot<1 || slot>maxPerson || !validProfile(p)) return 0;
    out[0]=0x24; out[1]=address; out[2]=slot;
    for (size_t i=0;i<profileFields;++i) out[i+3]=p.values[i];
    return 15;
}
inline bool personAck(const uint8_t* sent, size_t n, const uint8_t* reply, size_t size, bool allowMoving=false) {
    if (!sent || !reply || n!=15 || size!=16 || sent[0]!=0x24 || reply[0]!=0x24 ||
        reply[1]!=sent[1] || (reply[15]!=0 && !(allowMoving && reply[15]==1))) return false;
    // Do not silently accept adjusted limits or other changed parameters.
    for (size_t i=2;i<n;++i) if (reply[i]!=sent[i]) return false;
    return true;
}
// Classic v1.4.4, page 6: software reset, not a factory reset.
inline bool resetAck(uint8_t address,const uint8_t* reply,size_t size) {
    return reply && size==2 && reply[0]==0x12 && reply[1]==address;
}
inline bool settingAck(uint8_t op, uint8_t address, const uint8_t* reply, size_t size) {
    if (!reply || size!=2 || reply[1]!=address) return false;
    // The date chapter lists 0x62 for the reply, while the command table lists 0x64.
    return reply[0]==op || (op==0x64 && reply[0]==0x62);
}
}
