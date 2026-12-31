#pragma once
#include "daum_classic.h"
#include "daum_commands.h"
#include <cstring>

namespace daum {
// Observed model codes from independent Classic implementations. Do not infer
// write capabilities merely from an unknown or legacy response.
struct Cockpit {
    const char* name;
    uint8_t runBytes;
    bool modernTrs;
};
inline Cockpit cockpit(uint8_t type) {
    switch (type) {
        case 0x2a: return {"8008 TRS",19,true};
        case 0x64: return {"8008 TRS Pro",19,true};
        case 0xa0: return {"8008 TRS3",19,true};
        default: return {"Unbekannte Classic-Variante",0,false};
    }
}
inline bool identityReply(const uint8_t* p, size_t n, uint8_t address) {
    return p && n==11 && p[0]==0x73 && p[1]==address;
}
inline bool stationary(const DaumRunData& run) { return run.valid(InvalidRpm) && !run.pedalling && run.rpm==0; }
inline bool profileSame(const Profile& a,const Profile& b) {
    return std::memcmp(a.values,b.values,profileFields)==0;
}
// 0x74 blocks 0/1 contain the twelve profile fields at offsets 8..19.
// The caller verifies the block header and checks the active person around reads.
inline bool profileBlock(Profile& p,uint8_t block,const uint8_t* rx,size_t n,uint8_t address) {
    if (!rx || n!=19 || rx[0]!=0x74 || rx[1]!=address || rx[2]!=block) return false;
    if (block==0) std::memcpy(p.values,rx+3+8,8);
    else if (block==1) std::memcpy(p.values+8,rx+3,4);
    else return false;
    return true;
}
enum class ProfilePhase : uint8_t {
    Idle, BeforeRun, Before0, Before1, WriteRun, Write
};
struct ProfileTransaction {
    ProfilePhase phase=ProfilePhase::Idle;
    uint8_t slot=0, program=0;
    Profile expected{}, desired{}, observed{};
    bool freshLimits=false, wattOnly=false;
    int preservedPulse=-1;
    uint8_t powerUnits=0, pulseLimit=0;
    bool busy() const { return phase!=ProfilePhase::Idle; }
    void clear() { *this={}; }
    bool begin(uint8_t id,uint8_t prog,const Profile& old,const Profile& next) {
        if (busy() || id<1 || id>maxPerson || !validProfile(next) ||
            std::memcmp(old.values,next.values,7)!=0) return false;
        slot=id; program=prog; expected=old; desired=next; observed={}; phase=ProfilePhase::BeforeRun;
        return true;
    }
    // A one-shot request explicitly changes only the two limits. The
    // other fields come from the fresh wire snapshot, not from the browser.
    bool beginLimits(uint8_t id,uint8_t prog,unsigned watts,unsigned pulse) {
        if (busy() || id<1 || id>maxPerson ||
            (watts!=0 && !validPowerTarget(int(watts))) ||
            (pulse!=0 && (pulse<minPulseLimit || pulse>maxPulseBpm))) return false;
        slot=id; program=prog; freshLimits=true;
        powerUnits=uint8_t(watts/powerStepW); pulseLimit=uint8_t(pulse);
        observed={}; phase=ProfilePhase::BeforeRun; return true;
    }
    // Explicit Watt-only command can run during pedalling, preserving the
    // last acknowledged temporary pulse limit or the fresh profile field.
    bool beginWattLimit(uint8_t id,uint8_t prog,unsigned watts,int currentPulse) {
        if (currentPulse<-1 || currentPulse>int(maxPulseBpm) ||
            (currentPulse>0 && currentPulse<int(minPulseLimit))) return false;
        if (!beginLimits(id,prog,watts,0)) return false;
        wattOnly=true; preservedPulse=currentPulse; return true;
    }
    bool checkRun(const DaumRunData& r) const {
        return r.person==slot && r.program==program &&
            (stationary(r) || (wattOnly && r.pedalling && r.rpm>0 && r.controlMeasurementsValid()));
    }
    bool onRun(const DaumRunData& r) {
        if (!checkRun(r)) return false;
        switch (phase) {
            case ProfilePhase::BeforeRun: phase=ProfilePhase::Before0; return true;
            case ProfilePhase::WriteRun: phase=ProfilePhase::Write; return true;
            default: return false;
        }
    }
    bool onBlock(const uint8_t* rx,size_t n,uint8_t address) {
        switch (phase) {
            case ProfilePhase::Before0:
                if (!profileBlock(observed,0,rx,n,address)) return false;
                phase=ProfilePhase::Before1; return true;
            case ProfilePhase::Before1:
                if (!profileBlock(observed,1,rx,n,address)) return false;
                if (freshLimits) {
                    desired=observed; desired.values[7]=powerUnits;
                    if (!wattOnly) desired.values[8]=pulseLimit;
                    else if (preservedPulse>=0) desired.values[8]=uint8_t(preservedPulse);
                    if (!validProfile(desired)) return false;
                } else if (!profileSame(expected,observed)) return false;
                phase=ProfilePhase::WriteRun; return true;
            default: return false;
        }
    }
    bool onAck(const uint8_t* request,size_t requestSize,const uint8_t* rx,size_t n) {
        if (phase!=ProfilePhase::Write || !personAck(request,requestSize,rx,n,wattOnly)) return false;
        clear(); return true;
    }
};
inline bool distanceProgram(unsigned p) {
    return (p>=39 && p<=41) || (p>=52 && p<=72);
}
// Estimated display speed only: 42:24 to 53:12, 2.10 m wheel circumference.
// Never used to drive resistance until compared to the real cockpit.
inline unsigned estimatedSpeedDeciKmh(unsigned rpm,unsigned gear) {
    if (rpm>maxRpm || gear<minGear || gear>maxGear) return 0;
    const double ratio=1.75+(gear-1)*(53.0/12.0-1.75)/27.0;
    return unsigned(rpm*ratio*0.126*10+0.5);
}
// Packet completion: recognized modern units have fixed run length. An
// unidentified unit stays read-only and gets a longer 17-byte compatibility gap.
inline bool packetReady(size_t size,size_t expected,uint32_t idle,bool overflow) {
    if (overflow) return idle>=30;
    if (!size) return false;
    if (expected) return size>=expected && idle>=30;
    return size>=19 ? idle>=30 : size==17 && idle>=100;
}
}
