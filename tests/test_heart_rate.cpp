#include <cassert>
#include "heart_rate.h"

int main() {
    const auto data = encodeHeartRate(142);
    assert(data.size() == 2);
    assert(data[0] == 0x00 && data[1] == 142);
}
