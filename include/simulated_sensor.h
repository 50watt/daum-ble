#pragma once

#include "cycling_power.h"

// A revolution every 800 ms represents 75 rpm.
inline CyclingPowerSample simulatedSample(uint64_t elapsedMs) {
    constexpr uint64_t crankPeriodMs = 800;
    const uint64_t revolutions = elapsedMs / crankPeriodMs;
    const uint64_t eventTicks = revolutions * crankPeriodMs * 1024 / 1000;
    return {
        120,
        static_cast<uint16_t>(revolutions),
        static_cast<uint16_t>(eventTicks)
    };
}
