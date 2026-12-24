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
constexpr unsigned minWeightKg=10, maxWeightKg=250;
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
inline bool validWeight(unsigned kg) { return kg>=minWeightKg && kg<=maxWeightKg; }
inline bool validProfilePowerUnits(unsigned units) {
    return units==0 || validPowerTarget(int(units)*powerStepW);
}
constexpr unsigned profileInputMin[profileFields]={0,0,minHeightCm,minWeightKg,0,0,minCoachingDays,0,0,0,0,0};
constexpr unsigned profileInputMax[profileFields]={maxAge,2,maxHeightCm,maxWeightKg,maxFatHalfPercent/2,3,maxCoachingDays,maxPowerW,maxPulseBpm,99,99,199};

// Block 0 of Get_Person_Data contains weight at data offset 11 and
// power limit (5 W units) at offset 15. Individual fields are independent.
struct TrainingProfile {
    uint8_t person=255;
    unsigned weightKg=0;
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
    unsigned systemMassKg() const { return validWeight(weightKg) ? weightKg+virtualBikeKg : fallbackSystemKg; }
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
    if (validWeight(weight)) p.weightKg=weight;
    if (validProfilePowerUnits(limit)) {
        p.personalLimitW=int(limit)*powerStepW;
        p.limitKnown=true;
    }
    out=p;
    return true;
}
}
