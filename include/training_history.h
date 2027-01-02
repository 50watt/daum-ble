#pragma once
#include <stdint.h>
#include <stddef.h>

namespace daum {
// All measurements fit in 8 bytes; sentinels distinguish missing from zero.
struct HistoryPoint {
    uint32_t seconds;
    uint16_t watts;
    uint8_t pulse, rpm;
};
static_assert(sizeof(HistoryPoint)==8, "Unexpected history point size");

class TrainingHistory {
public:
    static constexpr uint32_t capacity=1800, interval=2, window=3600;
    static constexpr uint16_t missingWatts=UINT16_MAX;
    static constexpr uint8_t missingByte=UINT8_MAX;

    void capture(uint32_t now, bool fresh, uint8_t person, uint16_t elapsed,
                 bool moving, uint16_t watts, uint8_t pulse, uint8_t rpm) {
        if (fresh && (!known_ || person!=person_)) {
            reset();
            known_=true; person_=person; elapsed_=elapsed;
            // Do not infer motion from a different person's elapsed counter.
        }
        // The cockpit may reset its own elapsed counter when a program is
        // selected. The graph uses dongle uptime and must not lose samples.
        if (fresh && elapsed<elapsed_) elapsed_=elapsed;
        if (sampled_ && now-lastTick_<interval) return;
        sampled_=true; lastTick_=now;
        if (!fresh) {
            if (active_) append(now,missingWatts,missingByte,missingByte);
            active_=false;
            return;
        }
        const bool running=moving || elapsed>elapsed_;
        elapsed_=elapsed;
        if (!running) {
            if (active_) append(now,missingWatts,missingByte,missingByte);
            active_=false;
            return;
        }
        if (!started_) { started_=true; origin_=now; }
        active_=true;
        append(now,watts,pulse,rpm);
    }
    void startNew(uint8_t person,uint16_t elapsed) {
        reset(); known_=true; person_=person; elapsed_=elapsed;
    }
    uint32_t generation() const { return generation_; }
    uint32_t first() const { return first_; }
    uint32_t next() const { return next_; }
    uint32_t size() const { return next_-first_; }
    const HistoryPoint& at(uint32_t sequence) const { return points_[sequence%capacity]; }
private:
    HistoryPoint points_[capacity]{};
    uint32_t first_=0,next_=0,generation_=0,origin_=0,lastTick_=0;
    uint16_t elapsed_=0;
    uint8_t person_=0;
    bool known_=false,started_=false,active_=false,sampled_=false;
    void reset() {
        first_=next_=0; ++generation_;
        started_=active_=false; sampled_=false;
    }
    void append(uint32_t now,uint16_t watts,uint8_t pulse,uint8_t rpm) {
        const uint32_t t=now-origin_;
        while (first_!=next_ && (size()>=capacity || t-at(first_).seconds>window)) ++first_;
        points_[next_%capacity]={t,watts,pulse,rpm};
        ++next_;
    }
};
}
