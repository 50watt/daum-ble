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
// Classic 0x24 requires 12 fields even when only selecting a person.
// Use non-personal, valid transition values with restrictive load limits.
// The target's own stored values are read immediately and reapplied once.
inline Profile personSwitchPlaceholder() {
    const uint8_t bytes[profileFields]={40,2,175,90,40,0,3,uint8_t(minPowerW/powerStepW),uint8_t(minPulseLimit),0,0,0};
    Profile profile{};
    std::memcpy(profile.values,bytes,sizeof(bytes));
    return profile;
}
enum class PersonSwitchReadback : uint8_t { Apply, Done, Invalid, Placeholder, Mismatch };
struct PersonSwitchPayload {
    Profile payload=personSwitchPlaceholder();
    bool applying=false;
    PersonSwitchReadback read(const Profile& observed) {
        if (!validProfile(observed)) return PersonSwitchReadback::Invalid;
        const bool same=std::memcmp(payload.values,observed.values,profileFields)==0;
        if (applying) return same ? PersonSwitchReadback::Done : PersonSwitchReadback::Mismatch;
        if (same) return PersonSwitchReadback::Placeholder;
        payload=observed; applying=true;
        return PersonSwitchReadback::Apply;
    }
};
constexpr uint32_t personTestVerifyMs=60000;
}
