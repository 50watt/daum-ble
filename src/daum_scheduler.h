#pragma once
// Internal module included within the application namespace.
size_t expectedReplyLength() {
    switch (pending) {
        case Request::Address: return 2;
        case Request::Identify: return 11;
        case Request::Run: return identityValid ? daum::cockpit(cockpitType).runBytes : 0;
        case Request::Program: return 4;
        case Request::Control: return 3;
        case Request::ProfileRead: case Request::TrainingProfile: return 19;
        case Request::Setting: {
            const uint8_t op=settingFrames[settingIndex][0];
            return (profileTx.busy() || personTestPhase==PersonTestPhase::Ack) ? 16 : daum::nativeSetting(op) ? daum::nativeReplyLength(op) :
                   (op==0x52 || op==0x53) ? 3 : 2;
        }
        case Request::Diagnostic:
            switch (diagnosticOp) {
                case 0x10: case 0x61: return 3;
                case 0x32: return 4;
                case 0x63: case 0x65: return 5;
                case 0x73: return 11;
                case 0x74: case 0x75: return 19;
                default: return 2;
            }
        default: return 0;
    }
}

void writeSetting() {
    // An explicit limit/pulse write can change the active person's values.
    // Other persons were not addressed; retain only their verified snapshots.
    const uint8_t op=settingFrames[settingIndex][0];
    if (personTestPhase!=PersonTestPhase::Ack && (op==0x24 || op==0x52) &&
        latest.person>=1 && latest.person<=daum::maxPerson)
        personTestProfiles[latest.person]={};
    pending=Request::Setting; rxLength=0; overflow=false;
    Serial1.write(settingFrames[settingIndex],settingSizes[settingIndex]);
    Serial1.flush(); requestAt=lastWire=millis();
}

void serviceProfile() {
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending || !freshRunData() || !writeCapable() || (fitnessStartBusy() && (!wifiEnabled || WiFi.status()!=WL_CONNECTED || nativeSlopeBlocked || uint32_t(millis()-fitnessStartAt)>15000)) || !profileTx.checkRun(latest)) {
        cancelProfile("Person, Programm oder Zustand geändert, Limits erneut lesen"); return;
    }
    using daum::ProfilePhase;
    switch (profileTx.phase) {
        case ProfilePhase::BeforeRun: case ProfilePhase::WriteRun:
            profileTraceEvent("TX 40: Person und Stillstand prüfen");
            sendRequest(Request::Run); break;
        case ProfilePhase::Before0: case ProfilePhase::Before1: {
            const uint8_t block=profileTx.phase==ProfilePhase::Before1 ? 1 : 0;
            const uint8_t frame[]={0x74,address,block};
            profileTraceEvent("TX Profilblock",frame,sizeof(frame));
            pending=Request::ProfileRead; rxLength=0; overflow=false;
            Serial1.write(frame,sizeof(frame)); Serial1.flush(); requestAt=lastWire=millis();
            break;
        }
        case ProfilePhase::Write: {
            const size_t n=daum::personCommand(settingFrames[0],address,profileTx.slot,profileTx.desired);
            if (!n) { cancelProfile("Ungültiges Profil"); return; }
            settingSizes[0]=uint8_t(n); settingIndex=0;
            profileWriteState=settingState="Trainingslimits werden übertragen";
            if (!fitnessStartBusy()) { profileReadbackPending=true; profileReadbackSlot=profileTx.slot; }
            profileTraceEvent("TX Set_Person",settingFrames[0],n);
            writeSetting();
            break;
        }
        default: break;
    }
}

void serviceDaum() {
    while (Serial1.available()) {
        const int byte=Serial1.read();
        lastWire=millis();
        if (pending!=Request::None && !recovering) {
            if (rxLength<sizeof(rx)) rx[rxLength++]=static_cast<uint8_t>(byte);
            else overflow=true;
        } else {
            Serial.printf("Unsolicited RX %02X\n",byte);
        }
    }
    const uint32_t now=millis();
    if (recovering) {
        // This protocol has no transaction ID. Give late responses a full
        // reply window and discard them before another request can be sent.
        if (uint32_t(now-recoveryAt)<kRecoveryMs || uint32_t(now-lastWire)<kPacketGapMs) return;
        recovering=false;
    }
    if (pending!=Request::None) {
        if (daum::packetReady(rxLength,expectedReplyLength(),uint32_t(now-lastWire),overflow)) {
            finishFrame();
        } else if (uint32_t(now-requestAt)>=kResponseTimeoutMs) {
            if (pending==Request::Diagnostic) {
                quarantineBus(); finishDiagnostic(false);
            } else failed("timeout or incomplete response");
        }
        return;
    }
    if (personTestLink.expired(now))
        cancelPersonTest("RS232 länger als 60 Sekunden unterbrochen. Profile neu vormerken.",true);
    if (!active || !serialReady()) return;
    if (!discovered) { sendRequest(Request::Address); return; }
    if (!identityAttempted) { sendRequest(Request::Identify); return; }
    if (personTestLink.waiting && personTestPhase==PersonTestPhase::Verify) {
        if (uint32_t(now-personTestAt)>daum::personTestVerifyMs)
            cancelPersonTest("Wechsel quittiert, Cockpitprüfung nicht abgeschlossen.",true);
        else if (uint32_t(now-lastPoll)>=kPollMs) sendRequest(Request::Run);
        return;
    }
    if (personTestSerialBusy()) {
        const bool verify=personTestPhase==PersonTestPhase::Verify || personTestPhase==PersonTestPhase::ReadbackVerify;
        if (!personTestSafe() || uint32_t(now-personTestAt)>(verify ? daum::personTestVerifyMs : 15000) ||
            ((personTestPhase==PersonTestPhase::Preflight || personTestPhase==PersonTestPhase::Write) &&
             (latest.person!=personTestFrom || latest.program!=personTestProgram ||
              !personTestTargetValid()))) {
            cancelPersonTest("Personenwechsel abgebrochen. Person und Profil am Cockpit prüfen.",true);
            return;
        }
        if (personTestPhase==PersonTestPhase::Write) {
            const size_t n=daum::personCommand(settingFrames[0],address,personTestTo,personTestPayload());
            if (!n) { cancelPersonTest("Ungültiges Profil, nichts gesendet.",true); return; }
            settingSizes[0]=uint8_t(n); settingIndex=0;
            if (personProbeMode!=daum::PersonProbeMode::Normal) {
                // Never display data obtained before an experimental write as its readback.
                personDataMask=0; personDataAt=0;
                if (personProbeMode==daum::PersonProbeMode::Probe) personProbe.sent=true;
            }
            personTestPhase=PersonTestPhase::Ack;
            personTestMessage="Personenwechsel gesendet, warte auf Quittierung.";
            writeSetting();
        } else if (personTestPhase!=PersonTestPhase::Verify || uint32_t(now-lastPoll)>=kPollMs)
            sendRequest(Request::Run);
        return;
    }
    if (personTestPhase==PersonTestPhase::CaptureRead &&
        (!diagnosticBusy || !personTestSafe() || temporaryPowerLimit>=0 || temporaryPulseLimit>=0 || latest.person!=personTestFrom || uint32_t(now-personTestAt)>15000)) {
        cancelPersonTest("Profilabfrage abgebrochen. Erneut vormerken.",false);
        personBatch=false; personRequested=false; diagnosticBusy=false; personDataMask=0; personDataAt=0;
        return;
    }
    if (personTestPhase==PersonTestPhase::Readback &&
        (!diagnosticBusy || !personTestSafe() || latest.person!=personTestTo || uint32_t(now-personTestAt)>daum::personTestVerifyMs)) {
        cancelPersonTest("Wechsel quittiert, Profilprüfung abgebrochen. Cockpit prüfen.",true);
        personBatch=false; personRequested=false; diagnosticBusy=false; personDataMask=0; personDataAt=0;
        return;
    }
    if (profileTx.busy()) { serviceProfile(); return; }
    if (fitnessStartPhase==FitnessStartPhase::Profile && fitnessStartAcked && !fitnessStartVerified) {
        sendRequest(Request::Run); return;
    }
    if (settingCount) {
        const bool pulse=settingFrames[settingIndex][0]==0x52;
        const bool clock=clockSettingQueued();
        if (!writeCapable() || !freshRunData() || !daum::stationary(latest) ||
            diagnosticBusy || (clock && (otaUpdating || webUpdatePrepared() || dongleRestartPending ||
                settingFrames[settingIndex][1]!=address || (startupClockWriting() &&
                (owner>=0 || simulation || trainingPhase==daum::TrainingPhase::Running ||
                 trainingPhase==daum::TrainingPhase::Paused || (ftQueue && uxQueueMessagesWaiting(ftQueue)))))) ||
            (pulse && (otaUpdating || webUpdatePrepared() || dongleRestartPending ||
                latest.person!=pulsePerson || latest.program!=pulseProgram || settingFrames[settingIndex][1]!=address)) ||
            (settingFrames[settingIndex][0]==0x53 && latest.program!=gearProgram) ||
            (nativeSettingQueued() && (latest.program!=0 || settingFrames[settingIndex][1]!=address))) {
            if (startupClockWriting()) finishStartupClock("Automatischer Uhrabgleich abgebrochen. Cockpit-Uhr prüfen.");
            if (pulse) personControlState="Zustand geändert, Pulsübertragung abgebrochen";
            if (cockpitResetQueued()) cockpitResetState="Zustand geändert, Cockpit-Neustart abgebrochen";
            if (nativeSettingQueued()) nativeState="Zustand geändert, Vorgang abgebrochen";
            settingCount=0; settingIndex=0;
            memset(settingFrames,0,sizeof(settingFrames));
            settingState="Zustand geändert, Vorgang abgebrochen"; return;
        }
        if (cockpitResetQueued()) {
            if (otaUpdating || webUpdatePrepared() || dongleRestartPending ||
                settingFrames[settingIndex][1]!=address) {
                settingCount=0; settingIndex=0;
                cockpitResetState="Cockpit-Neustart abgebrochen";
                return;
            }
            if (!cockpitResetRunRequested) {
                cockpitResetRunRequested=true;
                cockpitResetState="Prüfe Stillstand vor Cockpit-Neustart";
                sendRequest(Request::Run); return;
            }
            cockpitResetState="Cockpit-Neustart gesendet, warte auf Quittierung";
        }
        if (nativeSettingQueued()) {
            if (!nativeRunRequested) {
                // A new Run_Data response directly before the write, not just
                // the cached state from the HTTP request.
                nativeRunRequested=true;
                nativeState="Prüfe Cockpit vor Übertragung";
                sendRequest(Request::Run);
                return;
            }
            if (settingFrames[settingIndex][0]==0x55) {
                // Even a zero request can select native slope mode. Keep the
                // interlock until the operator explicitly verifies the cockpit.
                if (!saveNativeSlopeBlock(true)) {
                    settingCount=0; settingIndex=0;
                    memset(settingFrames,0,sizeof(settingFrames));
                    nativeState=settingState="NVS-Fehler, kein Steigungsbefehl gesendet";
                    return;
                }
                nativeZeroAnswered=false;
                releaseControl();
            }
            nativeState="Warte auf Cockpit";
            Serial.print("TX native setting "); printHex(settingFrames[settingIndex],settingSizes[settingIndex]);
        }
        if (pulse && !pulseRunRequested) {
            pulseRunRequested=true;
            sendRequest(Request::Run); return;
        }
        if (clock && !clockRunRequested) {
            // Obtain a new stopped Run reply before each date/time write.
            clockRunRequested=true;
            sendRequest(Request::Run); return;
        }
        if (clock && startupClockWriting()) {
            daum::CivilClock c{};
            if (!internetClock(c) || (c.hour==23 && c.minute>=58) || (c.hour==0 && c.minute<2)) {
                finishStartupClock("Internetzeit geändert. Automatischer Uhrabgleich abgebrochen.");
                settingCount=0; settingIndex=0;
                memset(settingFrames,0,sizeof(settingFrames));
                settingState="Uhrabgleich abgebrochen."; return;
            }
            // Refresh the time at transmission, not at the earlier read.
            auto* frame=settingFrames[settingIndex];
            if (frame[0]==0x64) {
                frame[2]=uint8_t(c.day); frame[3]=uint8_t(c.month); frame[4]=uint8_t(c.year-2000);
            } else {
                frame[2]=uint8_t(c.second); frame[3]=uint8_t(c.minute); frame[4]=uint8_t(c.hour);
            }
        }
        writeSetting(); settingState="Warte auf Cockpit"; return;
    }
    if (queuedProgram>=0) {
        const int target=queuedProgram; queuedProgram=-1;
        if ((fitnessStartBusy() && (latest.person!=fitnessStartPerson || !wifiEnabled || WiFi.status()!=WL_CONNECTED || nativeSlopeBlocked || uint32_t(millis()-fitnessStartAt)>15000)) || !writeCapable() || !maySelectDaumProgram(freshRunData(),!daum::stationary(latest),
                                  owner>=0,simulation,false)) {
            programState="Abgelehnt, Zustand geaendert";
        } else {
            requestedProgram=target; programState="Warte auf Cockpit";
            const uint8_t bytes[]={0x23,address,static_cast<uint8_t>(target)};
            pending=Request::Program; rxLength=0; overflow=false;
            Serial1.write(bytes,sizeof(bytes)); Serial1.flush();
            requestAt=lastWire=millis();
            Serial.print("TX program "); printHex(bytes,sizeof(bytes)); return;
        }
    }
    // Profile inputs are read only while idle, once per selected person and
    // periodically while the cockpit is stationary. Confirm identity with the
    // next Run_Data before adopting them. No profile writes are generated.
    if (trainingProfileAwaitRun) {
        sendRequest(Request::Run);
        return;
    }
    if (!fitnessStartBusy() && !diagnosticBusy && requestedProgram<0 &&
        writeCapable() && freshRunData() && daum::stationary(latest) &&
        daum::webPowerProgram(latest.program) && latest.person>=1 && latest.person<=daum::maxPerson &&
        (!trainingProfileAttempted || uint32_t(now-trainingProfileAttemptAt)>=daum::profileRefreshMs)) {
        trainingProfileAttempted=true; trainingProfileAttemptAt=now;
        trainingProfileReadSlot=latest.person;
        const uint8_t frame[]={0x74,address,0};
        pending=Request::TrainingProfile; rxLength=0; overflow=false;
        Serial1.write(frame,sizeof(frame)); Serial1.flush(); requestAt=lastWire=millis();
        return;
    }
    if (uint32_t(now-lastPoll)>=kPollMs) sendRequest(Request::Run);
    else if (diagnosticBusy) {
        if (!freshRunData() || !daum::stationary(latest) || queuedProgram>=0 ||
            requestedProgram>=0 || settingBusy()) {
            if (personBatch) { personDataMask=0; personDataAt=0; }
            diagnosticBusy=false; diagnosticStep=-1; personRequested=false; personBatch=false;
        } else if (uxQueueMessagesWaiting(ftQueue)==0 &&
                   uint32_t(now-lastPoll)<kPollMs-150) sendDiagnostic();
    }
}
