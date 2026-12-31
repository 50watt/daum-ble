#pragma once
#include <cstdint>
#include <cstddef>
namespace daum {
// Manufacturer 8008 TRS/TRS Pro/TRS3 manuals: 25–800 W, 5 W increments.
// Classic RS232 v1.4.4 pp. 7, 9–11: payload ranges and units.
// https://daum-electronic.de/wp-content/uploads/2022/02/ergo_bike_8008TRS_3.pdf
// https://daum-electronic.de/wp-content/uploads/2022/02/8008TRS-pro-bike.pdf
// https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf
constexpr int minPowerW=25, maxPowerW=800, powerStepW=5;
constexpr unsigned maxRpm=199, maxSpeedKmh=99, maxPulseBpm=199;
constexpr unsigned maxProgram=79, maxPerson=4, minGear=1, maxGear=28;
// 8008 TRS: cockpit 30–150 kg maps to RS232 10–250, in 0.5 kg steps.
constexpr unsigned minWeightKg=30, maxWeightKg=150;
constexpr unsigned minWeightRaw=10, maxWeightRaw=250;
constexpr unsigned minHeightCm=100, maxHeightCm=220;
constexpr unsigned minAge=10, maxAge=99, maxFatHalfPercent=110;
constexpr unsigned minPulseLimit=80, maxCoachingDays=7, minCoachingDays=3;
constexpr unsigned profileFields=12;
constexpr uint32_t profileRefreshMs=300000;
constexpr unsigned virtualBikeKg=10, fallbackSystemKg=80;
// No verified hardware range for native 0x55; retain the explicit experimental
// guard independently of the mathematically bounded FTMS simulation.
constexpr int experimentalSlopeLimitPercent=15;
inline bool validPowerTarget(int watts,int maximum=maxPowerW) {
    return watts>=minPowerW && watts<=maximum && watts%powerStepW==0;
}
inline bool validWeightRaw(unsigned raw) { return raw>=minWeightRaw && raw<=maxWeightRaw; }
inline double decodeWeightKg(unsigned raw) { return validWeightRaw(raw) ? 25.0+raw/2.0 : 0.0; }
inline bool encodeWeightHalfKg(unsigned halfKg, unsigned& raw) {
    if (halfKg<2*minWeightKg || halfKg>2*maxWeightKg) return false;
    raw=halfKg-50;
    return true;
}
// Parse a decimal with exact half-unit precision; no float rounding or overflow.
inline bool parseHalfUnits(const char* text, unsigned& halfUnits) {
    if (!text || !*text) return false;
    unsigned whole=0, digits=0;
    while (*text>='0' && *text<='9') {
        if (++digits>3) return false;
        whole=whole*10+unsigned(*text++-'0');
    }
    if (!digits) return false;
    unsigned half=0;
    if (*text=='.') {
        ++text;
        if (*text!='0' && *text!='5') return false;
        half=*text++=='5' ? 1 : 0;
    }
    if (*text) return false;
    halfUnits=whole*2+half;
    return true;
}
inline bool validProfilePowerUnits(unsigned units) {
    return units==0 || validPowerTarget(int(units)*powerStepW);
}
constexpr unsigned profileInputMin[profileFields]={0,0,minHeightCm,minWeightKg,0,0,minCoachingDays,0,0,0,0,0};
constexpr unsigned profileInputMax[profileFields]={maxAge,2,maxHeightCm,maxWeightKg,maxFatHalfPercent/2,3,maxCoachingDays,maxPowerW,maxPulseBpm,99,99,199};

// Display-only snapshot from a valid profile block. It is not a fresh
// readback of an active target and must never authorize writes.
struct ProfileReferences {
    uint8_t person=255;
    int cardioBpm=-1, wattLimit=-1, pulseLimit=-1;
    bool read(unsigned slot,const uint8_t* block,size_t size) {
        if (!block || size!=16 || slot<1 || slot>maxPerson) return false;
        person=uint8_t(slot);
        cardioBpm=block[6]>=minPulseLimit && block[6]<=maxPulseBpm ? block[6] : -1;
        wattLimit=validProfilePowerUnits(block[15]) ? int(block[15])*powerStepW : -1;
        // Pulse limit is in block 1, not part of this snapshot.
        pulseLimit=-1;
        return true;
    }
    void readPulseLimit(unsigned slot,unsigned value) {
        if (person==slot) pulseLimit=value==0 || (value>=minPulseLimit && value<=maxPulseBpm) ? int(value) : -1;
    }
    int cardio(unsigned slot) const { return person==slot ? cardioBpm : -1; }
    int watts(unsigned slot) const { return person==slot ? wattLimit : -1; }
    int pulse(unsigned slot) const { return person==slot ? pulseLimit : -1; }
};
// Block 0 of Get_Person_Data contains weight at data offset 11 and
// power limit (5 W units) at offset 15. Individual fields are independent.
struct TrainingProfile {
    uint8_t person=255;
    double weightKg=0;
    int personalLimitW=0;
    bool limitKnown=false, retainedLimit=false;
    // A failed refresh must not silently raise a previously confirmed cap
    // for the same person. Treat this as a temporary bridge restriction, not
    // as a current profile value. Do not retain another person's limits.
    void retainLimitFrom(const TrainingProfile& previous) {
        if (!limitKnown && person==previous.person &&
            (previous.limitKnown || previous.retainedLimit) && previous.personalLimitW>0) {
            personalLimitW=previous.personalLimitW;
            retainedLimit=true;
        }
    }
    double systemMassKg() const { return weightKg>=minWeightKg && weightKg<=maxWeightKg ? weightKg+virtualBikeKg : fallbackSystemKg; }
    int effectiveMaxPower() const {
        return (limitKnown || retainedLimit) && personalLimitW>0 && personalLimitW<maxPowerW ? personalLimitW : maxPowerW;
    }
};
inline bool decodeTrainingProfile(const uint8_t* reply,size_t size,uint8_t address,uint8_t person,TrainingProfile& out) {
    if (!reply || size!=19 || reply[0]!=0x74 || reply[1]!=address || reply[2]!=0 ||
        person<1 || person>maxPerson) return false;
    const unsigned weight=reply[3+11], limit=reply[3+15];
    TrainingProfile p{};
    p.person=person;
    p.weightKg=decodeWeightKg(weight);
    if (validProfilePowerUnits(limit)) {
        p.personalLimitW=int(limit)*powerStepW;
        p.limitKnown=true;
    }
    out=p;
    return true;
}
}
