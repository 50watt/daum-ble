#pragma once
#include <cstdint>
#include <cstring>
#include "daum_commands.h"

namespace daum {
// 0x73 includes address, eight serial bytes and cockpit type.
// Retain only the identity needed to recognize the same unit after a timeout.
struct PersonTestLink {
    uint8_t identity[11]{};
    bool identified=false, waiting=false;
    uint32_t lostAt=0;
    void clear() { *this={}; }
    void bind(const uint8_t* reply) {
        std::memcpy(identity,reply,sizeof(identity));
        identified=true;
    }
    void lost(uint32_t now) {
        if (identified && !waiting) { waiting=true; lostAt=now; }
    }
    bool matches(const uint8_t* reply) const {
        return identified && std::memcmp(identity,reply,sizeof(identity))==0;
    }
    bool expired(uint32_t now) const { return waiting && uint32_t(now-lostAt)>60000; }
    bool resume(uint32_t now,const uint8_t* reply) {
        if (!waiting || expired(now) || !matches(reply)) return false;
        waiting=false; return true;
    }
};
// Separate backup survives cache invalidations and cockpit reconnects, not an ESP reset.
enum class PersonProbeMode : uint8_t { Normal, Probe, Restore };
struct PersonProbe {
    uint8_t slot=0;
    uint8_t identity[11]{};
    Profile original{}, modified{}, observed{};
    bool armed=false, sent=false, observedValid=false, restored=false;
    bool prepare(unsigned target,const uint8_t* id,const Profile& profile) {
        if (armed || target<3 || target>maxPerson || !id || !validProfile(profile)) return false;
        *this={}; slot=uint8_t(target); std::memcpy(identity,id,sizeof(identity));
        original=modified=profile;
        modified.values[2]=uint8_t(profile.values[2]==maxHeightCm ? maxHeightCm-1 : profile.values[2]+1);
        armed=validProfile(modified);
        return armed;
    }
    bool matches(const uint8_t* id) const { return id && std::memcmp(identity,id,sizeof(identity))==0; }
    bool excludes(unsigned target) const { return armed && slot==target; }
    bool canProbe(unsigned from,const uint8_t* id) const {
        return armed && !sent && from>=1 && from<=maxPerson && matches(id);
    }
    bool setHeight(unsigned height) {
        if (!armed || sent || height<minHeightCm || height>maxHeightCm || height==original.values[2]) return false;
        modified=original; modified.values[2]=uint8_t(height);
        return validProfile(modified);
    }
    bool canRestore(unsigned from,const uint8_t* id) const { return armed && sent && from==slot && matches(id); }
    void record(const Profile& profile,PersonProbeMode mode) {
        if (mode==PersonProbeMode::Probe) { observed=profile; observedValid=true; }
        else if (mode==PersonProbeMode::Restore && std::memcmp(original.values,profile.values,profileFields)==0) {
            restored=true; armed=false;
        }
    }
};
constexpr uint32_t personTestProfileMs=7200000;
constexpr uint32_t personTestVerifyMs=60000;
}
