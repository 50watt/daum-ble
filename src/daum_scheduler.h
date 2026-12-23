#pragma once
// Internal module included within the application namespace.
void serviceDaum() {
    while (Serial1.available()) {
        const int byte = Serial1.read();
        lastWire = millis();
        if (pending != Request::None) {
            if (rxLength < sizeof(rx)) rx[rxLength++] = static_cast<uint8_t>(byte);
            else overflow = true;
        } else {
            Serial.printf("Unsolicited RX %02X\n", byte);
        }
    }
    const uint32_t now = millis();
    if (pending != Request::None) {
        if ((rxLength || overflow) && uint32_t(now - lastWire) >= kFrameIdleMs) {
            const bool wasAddress = pending == Request::Address;
            finishFrame();
            if (wasAddress && pending == Request::None && failures == 0 && active)
                discovered = true;
        } else if (uint32_t(now - requestAt) >=
                   (pending==Request::Diagnostic ? 500 : kResponseTimeoutMs)) {
            if (pending==Request::Diagnostic) finishDiagnostic(false);
            else failed("timeout");
        }
        return;
    }
    if (!active || uint32_t(now - lastWire) < kPacketGapMs) return;
    if (settingCount) {
        // Recheck immediately before every write, including the second clock frame.
        if (!freshRunData() || latest.pedalling || owner>=0 || diagnosticBusy) {
            settingCount=0; settingIndex=0;
            memset(settingFrames,0,sizeof(settingFrames));
            settingState="Zustand geändert, Vorgang abgebrochen";
            return;
        }
        pending=Request::Setting; rxLength=0; overflow=false;
        Serial1.write(settingFrames[settingIndex],settingSizes[settingIndex]);
        Serial1.flush(); requestAt=lastWire=millis();
        settingState="Warte auf Cockpit";
        return;
    }
    if (queuedProgram>=0) {
        const int target=queuedProgram;
        queuedProgram=-1;
        if (!maySelectDaumProgram(freshRunData(),latest.pedalling,
                                  owner>=0,simulation,false)) {
            programState="Abgelehnt, Zustand geaendert";
        } else {
            requestedProgram=target;
            programState="Warte auf Cockpit";
            const uint8_t bytes[]={0x23,address,static_cast<uint8_t>(target)};
            pending=Request::Program;
            Serial1.write(bytes,sizeof(bytes));
            Serial1.flush();
            requestAt=lastWire=millis();
            Serial.print("TX program "); printHex(bytes,sizeof(bytes));
            return;
        }
    }
    if (!discovered) sendRequest(Request::Address);
    else if (uint32_t(now - lastPoll) >= kPollMs) sendRequest(Request::Run);
    else if (diagnosticBusy) {
        // Stop read-only diagnostics when pedalling or a setting starts.
        // FTMS commands are serviced between packets by serviceFtms().
        if (latest.pedalling || queuedProgram>=0 || requestedProgram>=0 || settingCount) {
            diagnosticBusy=false; diagnosticStep=-1; personRequested=false; personBatch=false;
        } else if (uxQueueMessagesWaiting(ftQueue)==0 &&
                 uint32_t(now-lastPoll)<kPollMs-150) sendDiagnostic();
    }
}

