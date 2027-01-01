#include <cassert>
#include "cycling_power.h"
#include "simulated_sensor.h"

int main() {
    const auto initial = encodeCyclingPower(simulatedSample(0));
    const std::array<uint8_t, 8> expected = {{0x20, 0, 120, 0, 0, 0, 0, 0}};
    assert(initial == expected);

    const auto before = simulatedSample(799);
    const auto after = simulatedSample(800);
    assert(before.crankRevolutions == 0);
    assert(after.crankRevolutions == 1);
    assert(after.lastCrankEventTime == 819);

    // Event time wraps after 64 seconds, while the revolution count continues.
    const auto timeWrap = simulatedSample(64000);
    assert(timeWrap.crankRevolutions == 80);
    assert(timeWrap.lastCrankEventTime == 0);

    const auto countWrap = simulatedSample(65536ULL * 800);
    assert(countWrap.crankRevolutions == 0);

    const auto negative = encodeCyclingPower({-1, 0x1234, 0x5678});
    const std::array<uint8_t, 8> signedExpected = {{0x20, 0, 0xff, 0xff, 0x34, 0x12, 0x78, 0x56}};
    assert(negative == signedExpected);
    const auto csc=encodeCsc(0x1234,0xabcd);
    assert(csc[0]==2 && csc[1]==0x34 && csc[2]==0x12 && csc[3]==0xcd && csc[4]==0xab);
}
