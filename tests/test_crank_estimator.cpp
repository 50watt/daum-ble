#include "crank_estimator.h"
#include <cassert>
#include <cstdint>

int main() {
    CrankEstimator c;
    c.update(75, 0);
    c.update(75, 1000);
    assert(c.revolutions() == 1);
    c.update(75, 2000);
    assert(c.revolutions() == 2);
    assert(c.eventTime() == 1638);
    c.update(0, 3000);
    assert(c.revolutions() == 2);
    c.breakContinuity();
    c.update(75, 20000);
    assert(c.revolutions() == 2);
    c.update(75, 20800);
    assert(c.revolutions() == 3);
    CrankEstimator wrap;
    wrap.update(60, UINT32_MAX - 499);
    wrap.update(60, 500);
    assert(wrap.revolutions() == 1);
    return 0;
}
