#include "update_gate.h"
#include <cassert>
int main() {
    using namespace daum;
    UpdateGate s{false,false,true,false,false,0};
    assert(updateBlock(s)==UpdateBlock::None && canPrepareUpdate(s));
    s.owner=true; s.peers=2;
    assert(updateBlock(s)==UpdateBlock::Owner && canPrepareUpdate(s));
    s.owner=false;
    assert(updateBlock(s)==UpdateBlock::Peers && canPrepareUpdate(s));
    s.pedalling=true;
    assert(updateBlock(s)==UpdateBlock::Moving && !canPrepareUpdate(s));
    s.pedalling=false; s.fresh=false;
    assert(updateBlock(s)==UpdateBlock::Unknown && !canPrepareUpdate(s));
    s.peers=0; s.owner=true;
    assert(updateBlock(s)==UpdateBlock::Unknown && !canPrepareUpdate(s));
    s.owner=false;
    assert(updateBlock(s)==UpdateBlock::None && canPrepareUpdate(s));
    s.busy=true;
    assert(updateBlock(s)==UpdateBlock::Busy && !canPrepareUpdate(s));
    s.updating=true;
    assert(updateBlock(s)==UpdateBlock::Updating && !canPrepareUpdate(s));
    assert(updatePrepMs==300000 && !updatePrepExpired(299999,0) && updatePrepExpired(300000,0));
    const uint32_t start=UINT32_MAX-10;
    assert(!updatePrepExpired(uint32_t(start+updatePrepMs-1),start));
    assert(updatePrepExpired(uint32_t(start+updatePrepMs),start));
}
