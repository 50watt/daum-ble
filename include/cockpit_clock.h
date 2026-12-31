#pragma once
#include "daum_commands.h"
#include <cstdint>

namespace daum {
// Stable indices: stored as one NVS byte together with the auto-sync flag.
// Append new choices, never reorder. POSIX TZ signs are opposite UTC offsets.
struct ClockZone { const char* label; const char* posix; };
constexpr ClockZone clockZones[]={
    {"Mitteleuropa (MEZ/MESZ)","CET-1CEST,M3.5.0,M10.5.0/3"},
    {"UTC","UTC0"},
    {"Großbritannien / Irland","GMT0BST,M3.5.0/1,M10.5.0/2"},
    {"Osteuropa (EET/EEST)","EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Nordamerika Ost (New York)","EST5EDT,M3.2.0,M11.1.0"},
    {"Nordamerika Zentral (Chicago)","CST6CDT,M3.2.0,M11.1.0"},
    {"Nordamerika Mountain (Denver)","MST7MDT,M3.2.0,M11.1.0"},
    {"Nordamerika West (Los Angeles)","PST8PDT,M3.2.0,M11.1.0"},
    {"Indien","IST-5:30"},
    {"China / Singapur","CST-8"},
    {"Japan / Korea","JST-9"},
    {"Australien Ost (Sydney)","AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Neuseeland","NZST-12NZDT,M9.5.0,M4.1.0/3"},
    {"Türkei","TRT-3"},
    {"Südafrika","SAST-2"},
};
constexpr unsigned clockZoneCount=sizeof(clockZones)/sizeof(clockZones[0]);
constexpr uint8_t autoClockEnabledBit=0x80;
constexpr uint8_t defaultClockSettings=autoClockEnabledBit;
inline bool validClockSettings(uint8_t packed) { return (packed&0x7f)<clockZoneCount; }

struct CivilClock { unsigned year,month,day,hour,minute,second; };
inline bool validCivilClock(const CivilClock& c) {
    return validDate(c.year,c.month,c.day) && validTime(c.hour,c.minute,c.second);
}
// Compare wall-clock values, independently of DST and time_t width.
// This avoids treating an ambiguous autumn DST hour as a date error.
inline int64_t civilSeconds(const CivilClock& c) {
    int64_t days=0;
    for (unsigned y=2000;y<c.year;++y) days+=365+(y%4==0);
    constexpr unsigned monthDays[]={31,28,31,30,31,30,31,31,30,31,30,31};
    for (unsigned m=1;m<c.month;++m) days+=monthDays[m-1]+(m==2 && c.year%4==0);
    days+=c.day-1;
    return days*86400+c.hour*3600+c.minute*60+c.second;
}
struct ClockAssessment { bool correct, batteryHint; };
inline ClockAssessment assessClock(const CivilClock& cockpit,const CivilClock& reference) {
    if (!validCivilClock(reference)) return {false,false};
    // A valid RS232 frame with invalid date/time is evidence of a clock
    // problem, unlike a missing or malformed transport response.
    if (!validCivilClock(cockpit)) return {true,true};
    const int64_t delta=civilSeconds(cockpit)-civilSeconds(reference);
    const int64_t absolute=delta<0 ? -delta : delta;
    return {absolute>5,absolute>=7200};
}
constexpr uint32_t startupClockWindowMs=5*60*1000;
enum class StartupClockPhase : uint8_t { Waiting, Reading, Writing, Done };
enum class StartupClockGate : uint8_t { Ready, Disabled, Moving, Expired, NoTime };
inline StartupClockGate startupClockGate(uint32_t uptime,bool enabled,bool changed,bool moving,bool synced) {
    if (!enabled || changed) return StartupClockGate::Disabled;
    if (moving) return StartupClockGate::Moving;
    if (uptime>=startupClockWindowMs) return StartupClockGate::Expired;
    return synced ? StartupClockGate::Ready : StartupClockGate::NoTime;
}
}
