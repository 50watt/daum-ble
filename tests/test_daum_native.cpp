#include "daum_experimental.h"
#include <cassert>
#include <cstring>
#include <limits>
int main() {
    using namespace daum;
    uint8_t frame[6]{};
    assert(experimentalSlope(frame,3,-2.5f)==6);
    const uint8_t negative[]={0x55,3,0,0,0x20,0xc0};
    assert(std::memcmp(frame,negative,6)==0 && !nativeSlopeZero(frame,6));
    assert(experimentalSlope(frame,3,-0.0f)==6 && nativeSlopeZero(frame,6));
    assert(experimentalSlope(frame,3,0)==6 && nativeSlopeZero(frame,6));
    assert(!nativeSlopeZero(frame,5) && !nativeSlopeZero(nullptr,6));
    assert(!experimentalSlope(frame,3,std::numeric_limits<float>::quiet_NaN()));
    assert(!experimentalSlope(frame,3,std::numeric_limits<float>::infinity()));
    assert(!experimentalSlope(frame,3,-15.1f));
    assert(experimentalSlope(frame,3,15)==6);
    assert(experimentalBikeType(frame,3,0)==5);
    const uint8_t race[]={0x69,3,0,0,0};
    assert(std::memcmp(frame,race,5)==0);
    assert(experimentalBikeType(frame,3,1)==5 && frame[4]==1);
    assert(!experimentalBikeType(frame,3,2));
    assert(nativeReplyLength(0x55)==6 && nativeReplyLength(0x69)==3);
    assert(!nativeReplyLength(0x51));
    // Incyclist's simulator returns status data, not a float echo.
    const uint8_t slopeAck[]={0x55,3,0,0,128,0};
    const uint8_t bikeAck[]={0x69,3,1};
    assert(nativeSettingAck(0x55,3,slopeAck,6));
    assert(nativeSettingAck(0x69,3,bikeAck,3));
    assert(!nativeSettingAck(0x55,3,slopeAck,5));
    assert(!nativeSettingAck(0x55,3,slopeAck,7));
    assert(!nativeSettingAck(0x69,4,bikeAck,3));
    assert(!nativeSettingAck(0x55,3,bikeAck,3));
    assert(!nativeSettingAck(0x69,3,nullptr,3));
    assert(!nativeSettingAck(0x51,3,bikeAck,3));
    float grade=9;
    assert(parseNativeGrade("-2.5",grade) && grade==-2.5f);
    assert(parseNativeGrade("0",grade) && grade==0);
    assert(parseNativeGrade("15.0",grade) && grade==15);
    assert(parseNativeGrade("-15",grade) && grade==-15);
    const char* invalid[]={nullptr,""," ","0.0x","nan","inf","15.1","-15.1","1e1","1,5","1.23","--1","+1",".5","2.","000"," 0","0 "};
    for (const char* value:invalid) {
        grade=7;
        assert(!parseNativeGrade(value,grade) && grade==7);
    }
}
