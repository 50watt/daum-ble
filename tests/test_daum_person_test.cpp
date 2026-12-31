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
    daum::PersonProbe probe{};
    daum::Profile original{{42,1,180,101,35,2,4,40,150,0,0,0}};
    assert(!probe.prepare(1,one,original));
    assert(probe.prepare(3,one,original));
    assert(!probe.prepare(4,one,original));
    assert(probe.excludes(3) && !probe.excludes(2));
    assert(probe.modified.values[2]==181);
    for(unsigned i=0;i<daum::profileFields;++i)
        if(i!=2) assert(probe.modified.values[i]==original.values[i]);
    assert(probe.canProbe(1,one) && probe.canProbe(3,one) && !probe.canProbe(1,other));
    assert(!probe.setHeight(99) && !probe.setHeight(180) && !probe.setHeight(221));
    assert(probe.setHeight(182) && probe.modified.values[2]==182);
    for(unsigned i=0;i<daum::profileFields;++i)
        if(i!=2) assert(probe.modified.values[i]==original.values[i]);
    assert(!probe.canRestore(1,one) && !probe.canRestore(3,other));
    probe.sent=true;
    assert(!probe.canProbe(1,one));
    probe.record(probe.modified,daum::PersonProbeMode::Probe);
    assert(probe.observedValid && probe.armed && probe.canRestore(3,one));
    probe.record(probe.modified,daum::PersonProbeMode::Restore);
    assert(probe.armed && !probe.restored);
    probe.record(original,daum::PersonProbeMode::Restore);
    assert(!probe.armed && probe.restored && !probe.excludes(3));
    original.values[2]=daum::maxHeightCm;
    assert(probe.prepare(4,one,original) && probe.modified.values[2]==daum::maxHeightCm-1);
}
