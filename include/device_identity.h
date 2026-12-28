#pragma once
#include <cstdint>
#include <cstdio>

namespace daum {
// ESP.getEfuseMac() packs the MAC bytes little-endian. Use the actual
// last three displayed bytes, a stable, short DNS/BLE-compatible name.
inline void formatDeviceName(char (&out)[12], uint64_t mac) {
    std::snprintf(out,sizeof(out),"daum-%02x%02x%02x",
        unsigned((mac>>24)&255),unsigned((mac>>32)&255),unsigned((mac>>40)&255));
}
}
#ifdef ARDUINO
#include <Arduino.h>
inline const char* daumDeviceName() {
    static char name[12]{};
    if (!name[0]) daum::formatDeviceName(name,ESP.getEfuseMac());
    return name;
}
#endif
