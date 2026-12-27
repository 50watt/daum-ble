#include "daum_fitness.h"
#include <cassert>
int main() {
    using namespace daum;
    const auto p=fitnessFromFtp(140);
    assert(validFitnessProfile(p) && p.ftp==140);
    assert(p.watts[0]==75 && p.watts[1]==105 && p.watts[2]==135 && p.watts[3]==160);
    const auto q=fitnessFromFtp(150,120);
    assert(q.watts[0]==85 && q.watts[1]==115 && q.watts[2]==120 && q.watts[3]==120);
    assert(fitnessFromFtp(800).watts[3]==800);
    assert(fitnessFromFtp(1).watts[0]==25);
    assert(!validFitnessProfile(fitnessFromFtp(0)));
    assert(!validFitnessProfile(fitnessFromFtp(801)));
    auto manual=p; manual.ftp=0; assert(validFitnessProfile(manual));
    manual.watts[1]=111; assert(!validFitnessProfile(manual));
    assert(fitnessLeaseMs==1800000);
    assert(!fitnessLeaseExpired(60000,0));
    assert(!fitnessLeaseExpired(fitnessLeaseMs-1,0) && fitnessLeaseExpired(fitnessLeaseMs,0));
    assert(!fitnessLeaseExpired(10,UINT32_MAX-10));
    const uint32_t beforeWrap=UINT32_MAX-10;
    assert(!fitnessLeaseExpired(uint32_t(beforeWrap+fitnessLeaseMs-1),beforeWrap));
    assert(fitnessLeaseExpired(uint32_t(beforeWrap+fitnessLeaseMs),beforeWrap));
}
