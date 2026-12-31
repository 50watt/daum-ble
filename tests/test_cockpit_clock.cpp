#include "cockpit_clock.h"
#include <cassert>
#include <cstdlib>
#include <ctime>

int main() {
    using namespace daum;
    const CivilClock now{2026,12,31,11,57,0};
    assert(validCivilClock(now));
    auto c=assessClock(now,now);
    assert(!c.correct && !c.batteryHint);
    c=assessClock({2026,12,31,11,56,55},now);
    assert(!c.correct && !c.batteryHint);
    c=assessClock({2026,12,31,11,56,54},now);
    assert(c.correct && !c.batteryHint);
    c=assessClock({2026,12,31,10,57,0},now);
    assert(c.correct && !c.batteryHint); // DST-like offset
    c=assessClock({2026,12,31,0,59,39},now);
    assert(c.correct && c.batteryHint); // observed battery incident
    c=assessClock({2026,12,31,13,57,0},now);
    assert(c.correct && c.batteryHint);
    c=assessClock({2026,2,30,0,0,0},now);
    assert(c.correct && c.batteryHint);
    c=assessClock(now,{});
    assert(!c.correct && !c.batteryHint);
    assert(civilSeconds({2024,3,1,0,0,0})-civilSeconds({2024,2,29,23,59,59})==1);
    assert(civilSeconds({2027,1,1,0,0,0})-civilSeconds({2026,12,31,23,59,59})==1);
    assert(validClockSettings(defaultClockSettings));
    assert(!validClockSettings(0xff));
    assert(validClockSettings(uint8_t(clockZoneCount-1)));
    assert(!validClockSettings(uint8_t(clockZoneCount)));
    assert(startupClockGate(0,true,false,false,false)==StartupClockGate::NoTime);
    assert(startupClockGate(1000,true,false,false,true)==StartupClockGate::Ready);
    assert(startupClockGate(1000,true,false,true,true)==StartupClockGate::Moving);
    assert(startupClockGate(1000,true,false,true,false)==StartupClockGate::Moving);
    assert(startupClockGate(1000,false,false,false,true)==StartupClockGate::Disabled);
    assert(startupClockGate(1000,true,true,false,true)==StartupClockGate::Disabled);
    assert(startupClockGate(startupClockWindowMs,true,false,false,true)==StartupClockGate::Expired);
    assert(setenv("TZ",clockZones[0].posix,1)==0); tzset();
    const time_t winter=1798729200; // 31 Dec 2026 15:00 UTC
    const time_t summer=1782918000; // 1 Jul 2026 15:00 UTC
    struct tm a{},b{};
    assert(localtime_r(&winter,&a) && localtime_r(&summer,&b));
    assert(a.tm_hour==16 && a.tm_isdst==0);
    assert(b.tm_hour==17 && b.tm_isdst==1);
}
