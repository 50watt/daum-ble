#include "training_history.h"
#include <cassert>
int main() {
    using H=daum::TrainingHistory;
    H h;
    assert(sizeof(h)<15000);
    h.capture(0,true,1,0,false,0,0,0);
    assert(h.size()==0);
    h.capture(2,true,1,2,true,100,120,75);
    assert(h.size()==1 && h.at(h.first()).seconds==0);
    h.capture(3,true,1,3,true,0,120,75);
    assert(h.size()==1);
    h.capture(4,true,1,4,true,0,H::missingByte,75);
    assert(h.at(h.next()-1).watts==0 && h.at(h.next()-1).pulse==H::missingByte);
    h.capture(6,false,1,4,false,0,0,0);
    assert(h.at(h.next()-1).watts==H::missingWatts);
    h.capture(20,false,1,4,false,0,0,0);
    assert(h.size()==3);
    h.capture(22,true,1,4,true,80,120,75);
    assert(h.at(h.next()-1).seconds==20);
    const auto generation=h.generation();
    h.capture(23,true,2,0,false,0,0,0);
    assert(h.size()==0 && h.generation()!=generation);
    for (uint32_t i=25;i<4100;i+=2) h.capture(i,true,2,i-23,true,100,110,80);
    assert(h.size()==H::capacity);
    assert(h.at(h.next()-1).seconds-h.at(h.first()).seconds==3598);
    const auto beforeProgramChange=h.generation();
    h.capture(4101,true,2,0,false,0,0,0);
    assert(h.size()==H::capacity && h.generation()==beforeProgramChange);
    h.capture(4103,true,2,0,true,100,120,80);
    assert(h.size()==H::capacity && h.generation()==beforeProgramChange);
    // Explicit new training still clears the graph.
    h.startNew(2,0);
    h.capture(4103,true,2,0,true,100,120,80);
    h.capture(4105,true,2,0,false,0,0,0);
    h.capture(9000,true,2,0,false,0,0,0);
    assert(h.size()==2); // completed graph retained while idle
    h.capture(9002,true,2,1,true,100,120,80);
    assert(h.size()==1); // long pause rolls out of the visible window

    const auto beforeClear=h.generation();
    h.startNew(2,1);
    assert(h.generation()!=beforeClear && h.size()==0);
    h.capture(9003,true,2,2,true,110,121,81);
    assert(h.size()==1 && h.at(h.first()).seconds==0 && h.at(h.first()).watts==110);
}
