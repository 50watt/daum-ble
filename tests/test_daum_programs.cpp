#include "daum_programs.h"
#include <cassert>
#include <cstring>
int main(){
    for(unsigned n=0;n<=daum::maxProgram;++n) {
        assert(unsigned(daumProgramGroup(n))<unsigned(DaumProgramGroup::Count));
        assert(*daumProgramGroupLabel(daumProgramGroup(n)));
    }
    assert(daumProgramGroup(0)==DaumProgramGroup::Manual);
    assert(daumProgramGroup(47)==DaumProgramGroup::Pulse);
    assert(daumProgramGroup(49)==DaumProgramGroup::Cadence);
    assert(daumProgramGroup(36)==DaumProgramGroup::Test);
    assert(daumProgramGroup(52)==DaumProgramGroup::Tour);
    assert(!selectableDaumProgram(74));
    assert(std::strcmp(daumProgramFocus(47),"pulse")==0);
    assert(std::strcmp(daumProgramFocus(49),"speed")==0);
}
