#include "ble_reason.h"
#include <cassert>
#include <cstring>

int main() {
    assert(std::strstr(bleDisconnectText(0x208), "zeitüberschreitung"));
    assert(std::strstr(bleDisconnectText(0x213), "entfernten"));
    assert(std::strstr(bleDisconnectText(0x216), "Lokal"));
    assert(std::strstr(bleDisconnectText(0x23e), "fehlgeschlagen"));
    assert(std::strstr(bleDisconnectText(8), "Unbekannter"));
}
