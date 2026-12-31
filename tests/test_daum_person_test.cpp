#include "daum_person_test.h"
#include <cassert>
int main() {
    const uint8_t one[]={0x73,0,1,2,3,4,5,6,7,8,0x2a};
    const uint8_t other[]={0x73,0,1,2,3,4,5,6,7,9,0x2a};
    daum::PersonTestLink link{};
    link.bind(one);
    assert(link.matches(one) && !link.matches(other));
    link.lost(100);
    link.lost(300); // repeated timeouts cannot extend the window
    assert(!link.resume(310,other) && link.waiting);
    assert(link.resume(600,one) && !link.waiting);
    link.lost(1000);
    assert(!link.resume(61001,one));
    link.clear();
    assert(!link.matches(one) && !link.waiting);
    link.bind(one); link.lost(0xfffffff0u);
    assert(link.resume(100,one)); // millis wrap
    assert(daum::personTestProfileMs==7200000);
}
