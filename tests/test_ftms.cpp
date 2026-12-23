#include "ftms.h"
#include <cassert>
int main() {
    ftms::Command c{};
    const uint8_t power[] = {5, 120, 0}, bad[] = {5, 121, 0};
    assert(ftms::parse(power, 3, c) == ftms::Success && c.power == 120);
    assert(ftms::parse(bad, 3, c) == ftms::Invalid);
    const uint8_t sim[] = {0x11, 0, 0, 0xf4, 1, 40, 50};
    assert(ftms::parse(sim, 7, c) == ftms::Success && c.sim.grade == 500);
    assert(ftms::simulatedPower(c.sim, 20) >= 25);
    uint8_t b[16]{};
    assert(ftms::bikeData(b, 20, 75, 120, 130, 12, 32) == 14);
    assert(b[0] == 0x54 && b[1] == 0x0a && b[4] == 150);
    assert(b[6] == 0xb0 && b[7] == 4 && b[9] == 120 && b[11] == 130);
    assert(b[12] == 32 && b[13] == 0);
}
