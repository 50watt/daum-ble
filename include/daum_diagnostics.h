#pragma once
#include <cstdint>
struct DiagnosticResult {
    uint8_t bytes[19]{};
    uint8_t size=0;
    uint32_t at=0;
    bool attempted=false;
};
