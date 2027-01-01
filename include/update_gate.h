#pragma once
#include <stdint.h>
namespace daum {
struct UpdateGate {
    bool updating, busy, fresh, pedalling, owner;
    unsigned peers;
};
enum class UpdateBlock { None, Updating, Busy, Moving, Unknown, Owner, Peers };
inline UpdateBlock updateBlock(const UpdateGate& s, bool firmware=false) {
    if (s.updating) return UpdateBlock::Updating;
    if (s.busy) return UpdateBlock::Busy;
    if (!firmware && s.fresh && s.pedalling) return UpdateBlock::Moving;
    if (!s.fresh && (s.owner || s.peers)) return UpdateBlock::Unknown;
    if (s.owner) return UpdateBlock::Owner;
    if (s.peers) return UpdateBlock::Peers;
    return UpdateBlock::None;
}
// Firmware installation only affects the dongle. Do not send a cockpit
// stop or load command. Keep the existing stricter WLAN-change gate.
inline UpdateBlock firmwareUpdateBlock(const UpdateGate& s) { return updateBlock(s,true); }
inline bool canPrepareUpdate(const UpdateGate& s) {
    const auto block=firmwareUpdateBlock(s);
    return block==UpdateBlock::None || block==UpdateBlock::Owner || block==UpdateBlock::Peers;
}
constexpr uint32_t updatePrepMs=30UL*1000UL;
inline bool updatePrepExpired(uint32_t now,uint32_t started) {
    return uint32_t(now-started)>=updatePrepMs;
}
}
