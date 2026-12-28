#include "device_identity.h"
#include <cassert>
#include <cstring>
int main() {
    char name[12]{};
    daum::formatDeviceName(name,0x563412efcdabULL);
    assert(std::strcmp(name,"daum-123456")==0);
    daum::formatDeviceName(name,0x563512efcdabULL);
    assert(std::strcmp(name,"daum-123556")==0);
    daum::formatDeviceName(name,0x000102efcdabULL);
    assert(std::strcmp(name,"daum-020100")==0);
}
