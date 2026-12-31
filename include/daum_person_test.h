#pragma once
#include <cstdint>
#include <cstring>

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
constexpr uint32_t personTestProfileMs=7200000;
constexpr uint32_t personTestVerifyMs=60000;
}
