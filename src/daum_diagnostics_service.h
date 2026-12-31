#pragma once
// Internal module included within the application namespace.
bool requestDaumDiagnostics() {
    // Read-only requests share the serial scheduler with FTMS.
    if (*diagnosticBlockReason()) return false;
    for (auto& d: diagnostics) d={};
    diagnosticStep=0;
    personRequested=false;
    diagnosticBusy=true;
    return true;
}
const uint8_t* webPersonData() { return personData; }
uint8_t webPersonDataMask() {
    return uint32_t(millis()-personDataAt)<=daum::profileRefreshMs ? personDataMask : 0;
}
uint8_t webPersonDataId() { return personDataId; }
bool requestDaumPersonData() {
    if (*diagnosticBlockReason() || latest.person>daum::maxPerson)
        return false;
    memset(personData,0,sizeof(personData));
    personDataMask=0; personDataAt=0; personDataId=latest.person; personBatchStep=0;
    personBatch=true; personRequested=true; personBlockOp=0x74;
    personBlockNumber=0; diagnosticStep=-1; diagnosticBusy=true;
    return true;
}
bool requestDaumPersonBlock(uint8_t op, uint8_t block) {
    if (*diagnosticBlockReason() || latest.person>daum::maxPerson || (op!=0x74 && op!=0x75) ||
        (op==0x74 && block>5) || (op==0x75 && block>15)) return false;
    personBlock={}; personBlockId=latest.person;
    personBlockOp=op; personBlockNumber=block;
    personRequested=true; diagnosticStep=-1; diagnosticBusy=true;
    return true;
}
void finishDiagnostic(bool valid) {
    if (personBatch) {
        if (valid && rxLength==19 && freshRunData() && daum::stationary(latest) && latest.person==personDataId) {
            memcpy(personData+16*personBatchStep,rx+3,16);
            personDataMask |= uint8_t(1u<<personBatchStep);
        }
        ++personBatchStep;
        pending=Request::None; rxLength=0; overflow=false;
        if (personBatchStep<6 && latest.person==personDataId) {
            personBlockNumber=personBatchStep;
        } else {
            personBatch=false; personRequested=false; diagnosticBusy=false;
            if (personTestPhase==PersonTestPhase::CaptureRead) {
                if (personDataMask==63) personTestPhase=PersonTestPhase::CaptureVerify;
                else cancelPersonTest("Profil nicht vollständig gelesen. Erneut vormerken.",false);
            }
            if (personTestPhase==PersonTestPhase::Readback) {
                if (personDataMask==63) personTestPhase=PersonTestPhase::ReadbackVerify;
                else cancelPersonTest("Person gewechselt, Profil nicht vollständig gelesen. Cockpit prüfen.",true);
            }
            if (personDataMask==63) {
                personDataAt=millis();
                profileReferences.read(personDataId,personData,16);
                profileReferences.readPulseLimit(personDataId,personData[16]);
            }
        }
        return;
    }
    DiagnosticResult* result=nullptr;
    if (diagnosticStep>=0 && diagnosticStep<int(diagnosticCount))
        result=&diagnostics[diagnosticStep];
    else if (personRequested) result=&personBlock;
    if (result) {
        result->attempted=true;
        result->at=millis();
        result->size=0;
        if (valid && rxLength<=sizeof(result->bytes)) {
            memcpy(result->bytes,rx,rxLength);
            result->size=rxLength;
        }
    }
    if (diagnosticStep>=0 && ++diagnosticStep<int(diagnosticCount)) {
        // The next read is scheduled after the normal packet gap.
    } else {
        diagnosticStep=-1; personRequested=false; diagnosticBusy=false;
    }
    pending=Request::None; rxLength=0; overflow=false;
}
bool validDiagnosticFrame() {
    if (overflow || rxLength<2 || rx[0]!=diagnosticOp || rx[1]!=address) return false;
    switch (diagnosticOp) {
        case 0x10: case 0x61: return rxLength==3;
        case 0x32: return rxLength==4;
        case 0x63: case 0x65: return rxLength==5;
        case 0x73: return rxLength==11;
        case 0x74: case 0x75: return rxLength==19 && rx[2]==diagnosticBlock;
        default: return false;
    }
}
void sendDiagnostic() {
    diagnosticOp=personRequested ? personBlockOp : diagnosticOps[diagnosticStep];
    diagnosticBlock=personBlockNumber;
    const uint8_t bytes[]={diagnosticOp,address,diagnosticBlock};
    const size_t count=personRequested ? 3 : 2;
    rxLength=0; overflow=false; pending=Request::Diagnostic;
    Serial1.write(bytes,count); Serial1.flush();
    requestAt=lastWire=millis();
}

