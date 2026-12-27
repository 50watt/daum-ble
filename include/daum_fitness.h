#pragma once
#include "daum_limits.h"

namespace daum {
// Stored separately from the cockpit's native profile. FTP 0 = not entered.
struct FitnessProfile {
    uint16_t ftp=0;
    uint16_t watts[4]{};
};
constexpr unsigned fitnessPercent[4]={55,75,95,115};
inline bool validFitnessProfile(const FitnessProfile& p) {
    if (p.ftp>maxPowerW) return false;
    for (auto w:p.watts) if (!validPowerTarget(w)) return false;
    return true;
}
inline FitnessProfile fitnessFromFtp(unsigned ftp, int maximum=maxPowerW) {
    FitnessProfile p{};
    if (!ftp || ftp>maxPowerW || maximum<minPowerW) return p;
    if (maximum>maxPowerW) maximum=maxPowerW;
    maximum=maximum/powerStepW*powerStepW;
    p.ftp=uint16_t(ftp);
    for (unsigned i=0;i<4;++i) {
        const int rounded=int((ftp*fitnessPercent[i]+250)/500)*powerStepW;
        p.watts[i]=uint16_t(rounded<minPowerW ? minPowerW : rounded>maximum ? maximum : rounded);
    }
    return p;
}
// iPadOS may suspend browser polling while Fitness+ is foregrounded.
// This is only ownership retention, never permission to use stale cockpit data.
constexpr uint32_t fitnessLeaseMs=30UL*60UL*1000UL;
inline bool fitnessLeaseExpired(uint32_t now,uint32_t seen) {
    return uint32_t(now-seen)>=fitnessLeaseMs;
}
}
