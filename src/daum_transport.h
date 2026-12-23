#pragma once
// Internal module included within the application namespace.
void sendRequest(Request request) {
    // Only Get_Address and Run_Daten are permitted here.
    const uint8_t bytes[] = {request == Request::Address ? uint8_t(0x11) : uint8_t(0x40), address};
    const size_t count = request == Request::Address ? 1 : 2;
    rxLength = 0;
    overflow = false;
    pending = request;
    Serial1.write(bytes, count);
    Serial1.flush();
    requestAt = lastWire = millis();
    if (request == Request::Run) lastPoll = requestAt;
    Serial.print("TX ");
    printHex(bytes, count);
}

void failed(const char* reason) {
    const bool linkFailure=pending==Request::Address || pending==Request::Run;
    if (linkFailure) {
        hasLinkError=true;
        lastLinkError=reason;
        lastLinkErrorAt=millis();
        ++linkErrorCount;
        lastBadFrame[0]='\0';
        size_t used=0;
        for (size_t i=0;i<rxLength && i<sizeof(rx);++i) {
            const int n=snprintf(lastBadFrame+used,sizeof(lastBadFrame)-used,
                                 i ? " %02X" : "%02X",unsigned(rx[i]));
            if (n<0 || size_t(n)>=sizeof(lastBadFrame)-used) break;
            used+=size_t(n);
        }
    }
    if (pending==Request::Setting) {
        settingCount=0; settingIndex=0;
        memset(settingFrames,0,sizeof(settingFrames));
        settingState="Keine gültige Quittierung, Cockpit prüfen";
    }
    if (pending==Request::Program) {
        requestedProgram=-1;
        programState="Keine gueltige Antwort, Cockpit pruefen";
    }
    // A failed control command does not invalidate a recent Run_Daten sample.
    if (linkFailure) lastData=0;
    if (pending == Request::Control) {
        if (!job.internal) ftReply(job.handle, job.op, ftms::Failed);
        job={};
        simulation=false;
        lastSimPower=-1;
    }
    if (linkFailure) invalidatePower();
    Serial.print("RX error: ");
    Serial.println(reason);
    pending = Request::None;
    rxLength = 0;
    overflow = false;
    // Retry the link only for failed address/run polls. A rejected FTMS
    // command must not stop the independent live-data stream.
    if (linkFailure && ++failures >= 3) {
        stopSession();
        retrySince = millis();
        Serial.println("Polling paused after 3 errors; retry in 5 s.");
    }
}

void finishFrame() {
    if (pending==Request::Diagnostic) {
        finishDiagnostic(validDiagnosticFrame());
        return;
    }
    if (pending!=Request::Setting) {
        Serial.print("RX ");
        printHex(rx, rxLength);
    }
    if (overflow) {
        failed("buffer overflow");
        return;
    }
    if (pending == Request::Address) {
        if (rxLength != 2 || rx[0] != 0x11) {
            failed("invalid address response");
            return;
        }
        address = rx[1];
        // Address zero is valid, so use a separate discovery flag below.
    } else if (pending == Request::Program) {
        if (!validDaumProgramAck(rx,rxLength,address,static_cast<uint8_t>(requestedProgram))) {
            failed("invalid program acknowledgement or pedalling");
            return;
        }
        programState="Antwort erhalten, pruefe Cockpit-Daten";
        programConfirmSince=millis();
    } else if (pending == Request::Setting) {
        const auto* sent=settingFrames[settingIndex];
        const size_t size=settingSizes[settingIndex];
        const bool ok=sent[0]==0x24 ? daum::personAck(sent,size,rx,rxLength) :
                                      daum::settingAck(sent[0],address,rx,rxLength);
        if (!ok) { failed("invalid setting acknowledgement"); return; }
        ++settingIndex;
        if (settingIndex>=settingCount) {
            const bool clockWritten=settingFrames[0][0]==0x64;
            settingCount=0; settingIndex=0;
            memset(settingFrames,0,sizeof(settingFrames));
            settingState=clockWritten ? "Quittiert, Datum und Uhrzeit unter Cockpit-Diagnose prüfen" :
                                       "Vom Cockpit quittiert, Personenwerte prüfen";
            if (clockWritten) requestDaumDiagnostics();
        }
    } else if (pending == Request::Control) {
        if (!daum::controlAck(job.wire,job.size,rx,rxLength)) {
            failed("invalid control acknowledgement");
            return;
        }
        if ((!controlEnabled || (!job.internal && owner!=job.handle)) && !job.internal) {
            ftReply(job.handle,job.op,ftms::NotPermitted);
            job={};
            pending=Request::None;
            rxLength=0;
            return;
        }
        if (!job.internal) {
            if (job.op==0x05) {
                simulation=false;
                const uint8_t w[] = {uint8_t(job.cmd.power), uint8_t(job.cmd.power>>8)};
                ftStatus(0x08, w, 2);
            } else if (job.op==0x11) {
                simulation=true;
                simParams=job.cmd.sim;
                lastSimPower=job.cmd.power;
                const uint8_t v[] = {uint8_t(simParams.wind),uint8_t(simParams.wind>>8),
                    uint8_t(simParams.grade),uint8_t(simParams.grade>>8),simParams.crr,simParams.cw};
                ftStatus(0x12,v,6);
            } else if (job.op==0x07) {
                ftStatus(0x04); ftTraining(0x0d);
            } else if (job.op==0x08) {
                simulation=false;
                const uint8_t v=job.cmd.power == 2 ? 2 : 1; ftStatus(0x02,&v,1); ftTraining(1);
            } else if (job.op==0x01) {
                simulation=false; owner=-1; ftStatus(0x01); ftTraining(1);
            }
            ftReply(job.handle,job.op,ftms::Success);
        } else lastSimPower=job.cmd.power;
        job={};
    } else {
        DaumRunData data = {};
        if (!decodeDaumRunData(rx, rxLength, address, data)) {
            failed("invalid run data");
            return;
        }
        Serial.printf("watts=%u rpm=%u pulse=%u pedalling=%u\n",
                      data.watts, data.rpm, data.pulse, data.pedalling);
        latest=data;
        lastData=millis();
        lastRunReceivedAt=lastData;
        hasRunHistory=true;
        // Automatically allow FTMS in manual mode. Never retain ownership across
        // a program change or a lost session.
        if (data.program!=0 && controlEnabled) {
            controlEnabled=false; owner=-1; simulation=false; lastSimPower=-1;
            ftStatus(0xff);
        } else if (data.program==0 && ftmsAllowed) {
            controlEnabled=true;
        }
        if (requestedProgram>=0 && pending!=Request::Program) {
            if (data.program==requestedProgram) {
                programState="Programm im Cockpit bestaetigt";
                requestedProgram=-1;
            } else if (uint32_t(millis()-programConfirmSince)>5000) {
                programState="Programm nicht bestaetigt, Cockpit pruefen";
                requestedProgram=-1;
            }
        }
        lastSpeed=rx[7]; // Daum reports integer km/h.
        const unsigned rpm=data.pedalling ? data.rpm : 0;
        const unsigned watts=rpm ? data.watts : 0;
        publishPower(data, millis());
        ftPublish(rpm ? lastSpeed : 0, rpm, watts, data.pulse,
                  ftms::u16(rx+8), ftms::u16(rx+10));
    }
    pending = Request::None;
    rxLength = 0;
    failures = 0;
}

void sendControlJob() {
    rxLength=0;
    overflow=false;
    pending=Request::Control;
    Serial1.write(job.wire,job.size);
    Serial1.flush();
    requestAt=lastWire=millis();
    Serial.print("TX control "); printHex(job.wire,job.size);
}

void servicePeerDisconnects() {
    uint16_t handle;
    const bool overflowed=ftDisconnectOverflow.exchange(false);
    bool resetAll=overflowed;
    while (xQueueReceive(ftDisconnectQueue,&handle,0)==pdTRUE) {
        if (owner==handle) resetAll=true;
        // Discard pending writes from this peer, retaining other clients' writes.
        FtEvent e{};
        const UBaseType_t count=uxQueueMessagesWaiting(ftQueue);
        for (UBaseType_t i=0; i<count; ++i) {
            if (xQueueReceive(ftQueue,&e,0)==pdTRUE && e.handle!=handle)
                xQueueSend(ftQueue,&e,0);
        }
    }
    if (resetAll) {
        controlEnabled=false; owner=-1; simulation=false; lastSimPower=-1;
        if (overflowed) {
            FtEvent e{};
            while (xQueueReceive(ftQueue,&e,0)==pdTRUE) {}
        }
    }
}

