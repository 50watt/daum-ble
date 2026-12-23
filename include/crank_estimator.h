#pragma once

#include <cstdint>

// Estimate crank events from sampled cadence. Event times use 1/1024 s.
class CrankEstimator {
public:
    void breakContinuity() {
        continuous_ = false;
        phase_ = 0;
    }

    void update(uint8_t rpm, uint32_t now) {
        const uint32_t delta = clockStarted_ ? now - lastMs_ : 0;
        elapsedMs_ += delta;
        lastMs_ = now;
        clockStarted_ = true;
        if (!continuous_ || delta > 2500 || rpm == 0) {
            phase_ = 0;
            continuous_ = true;
            return;
        }
        const uint32_t progress = phase_ + uint32_t(rpm) * delta;
        const uint32_t revolutions = progress / 60000;
        phase_ = progress % 60000;
        if (revolutions) {
            revolutions_ = static_cast<uint16_t>(revolutions_ + revolutions);
            const uint64_t eventMs = elapsedMs_ - phase_ / rpm;
            eventTime_ = static_cast<uint16_t>(eventMs * 1024 / 1000);
        }
    }

    uint16_t revolutions() const { return revolutions_; }
    uint16_t eventTime() const { return eventTime_; }

private:
    bool clockStarted_ = false;
    bool continuous_ = false;
    uint32_t lastMs_ = 0;
    uint64_t elapsedMs_ = 0;
    uint32_t phase_ = 0;
    uint16_t revolutions_ = 0;
    uint16_t eventTime_ = 0;
};
