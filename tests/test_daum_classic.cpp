#include "daum_classic.h"
#include "daum_programs.h"
#include <cassert>

int main() {
    // 17-byte example from the supplied 2001 document.
    const uint8_t oldExample[] = {
        0x40, 0x01, 0x04, 0x02, 0x01, 0x05, 0x41, 0x17, 0x22,
        0x00, 0x7a, 0x00, 0x03, 0x00, 0x45, 0x01, 0x01
    };
    DaumRunData sample = {};
    assert(decodeDaumRunData(oldExample, sizeof(oldExample), 1, sample));
    assert(sample.watts == 25 && sample.rpm == 65 && sample.pulse == 69);
    assert(sample.gear == 1 && sample.pedalling);

    // Synthetic 19-byte response for 120 W and 75 rpm.
    uint8_t frame[19] = {0x40, 0x01, 0, 0, 0x81, 24, 75};
    assert(decodeDaumRunData(frame, sizeof(frame), 1, sample));
    assert(sample.watts == 120 && sample.rpm == 75 && sample.programSet);
    frame[8]=0x34; frame[9]=0x12; frame[10]=0x78; frame[11]=0x56;
    frame[12]=0xAB; frame[13]=0x01; frame[15]=3; frame[17]=0xCD; frame[18]=0x02;
    assert(decodeDaumRunData(frame, sizeof(frame), 1, sample));
    assert(sample.distanceDeciKm==0x1234 && sample.elapsedSeconds==0x5678);
    assert(sample.energy100J==0x01AB && sample.realEnergy100J==0x02CD);
    assert(sample.hasRealEnergy && sample.pulseState==3);
    for (unsigned n=0;n<80;++n) {
        assert(daumProgram(n).name && daumProgram(n).description);
        assert(selectableDaumProgram(n)==!(n>=74 && n<=76));
    }
    assert(!selectableDaumProgram(80));
    assert(!decodeDaumRunData(frame, sizeof(frame) - 1, 1, sample));
    assert(!decodeDaumRunData(frame, sizeof(frame), 2, sample));
    frame[5] = 161;
    assert(decodeDaumRunData(frame, sizeof(frame), 1, sample));
    assert(!sample.valid(InvalidPower) && sample.watts==805 && sample.valid(InvalidRpm));
    frame[5]=160;
    assert(decodeDaumRunData(frame,sizeof(frame),1,sample) && sample.valid(InvalidPower) && sample.watts==800);
    frame[14]=200;
    assert(decodeDaumRunData(frame,sizeof(frame),1,sample) && !sample.valid(InvalidPulse) && sample.valid(InvalidPower));
    frame[14]=0; frame[6]=200;
    assert(decodeDaumRunData(frame,sizeof(frame),1,sample) && !sample.valid(InvalidRpm) && !sample.controlMeasurementsValid());
    frame[6]=75; frame[7]=100; frame[16]=29;
    assert(decodeDaumRunData(frame,sizeof(frame),1,sample) && !sample.valid(InvalidSpeed) && !sample.valid(InvalidGear) && sample.controlMeasurementsValid());
    assert(!decodeDaumRunData(nullptr, 19, 1, sample));
    assert(decodeDaumRunData(oldExample, sizeof(oldExample), 1, sample) && !sample.hasRealEnergy);

    // Captured from the user's 8008 TRS, idle and pedalling.
    const uint8_t idle[] = {
        0x40,0x00,0x2f,0x01,0x02,0x18,0x00,0x00,0x58,0x00,
        0x82,0x04,0x1e,0x05,0x7b,0x01,0x01,0x01,0x18
    };
    uint8_t riding[] = {
        0x40,0x00,0x2f,0x01,0x03,0x19,0x51,0x1c,0x59,0x00,
        0x91,0x04,0x31,0x05,0x73,0x81,0x01,0x58,0x18
    };
    assert(decodeDaumRunData(idle, sizeof(idle), 0, sample));
    assert(!sample.pedalling && sample.watts == 120 && sample.rpm == 0);
    assert(decodeDaumRunData(riding, sizeof(riding), 0, sample));
    assert(sample.pedalling && sample.watts == 125 && sample.rpm == 81 && sample.pulse == 115);
    // Exact 19-byte frame captured from the 8008 TRS in firmware 0.6.4.
    const uint8_t captured[] = {
        0x40,0x00,0x00,0x01,0xC1,0x05,0x38,0x14,0x10,0x01,
        0xC9,0x00,0x8C,0x10,0x00,0x00,0x01,0xBD,0x4D
    };
    assert(decodeDaumRunData(captured, sizeof(captured), 0, sample));
    assert(sample.watts==25 && sample.rpm==56 && sample.pulse==0);
    assert(sample.pedalling && sample.programSet && sample.program==0);
    assert(!decodeDaumRunData(captured, sizeof(captured), 1, sample));
    riding[4] = 0x04;
    assert(!decodeDaumRunData(riding, sizeof(riding), 0, sample));
    riding[4] = 0x83;
    assert(decodeDaumRunData(riding, sizeof(riding), 0, sample));
    assert(sample.pedalling && sample.programSet);

    assert(validDaumProgram(0) && validDaumProgram(79) && !validDaumProgram(80));
    assert(maySelectDaumProgram(true,false,false,false,false));
    assert(!maySelectDaumProgram(false,false,false,false,false));
    assert(!maySelectDaumProgram(true,true,false,false,false));
    assert(!maySelectDaumProgram(true,false,true,false,false));
    assert(!maySelectDaumProgram(true,false,false,true,false));
    assert(!maySelectDaumProgram(true,false,false,false,true));
    const uint8_t ack[]={0x23,0,4,0};
    const uint8_t moving[]={0x23,0,4,1};
    assert(validDaumProgramAck(ack,4,0,4));
    assert(!validDaumProgramAck(ack,3,0,4));
    assert(!validDaumProgramAck(ack,4,1,4));
    assert(!validDaumProgramAck(ack,4,0,5));
    assert(!validDaumProgramAck(moving,4,0,4));
}


