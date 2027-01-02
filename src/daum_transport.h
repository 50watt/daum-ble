#pragma once
// Internal module included within the application namespace.
void sendRequest(Request request) {
    // Read-only address, identity and live-data requests.
    const uint8_t op=request==Request::Address ? 0x11 : request==Request::Identify ? 0x73 : 0x40;
    const uint8_t bytes[] = {op, address};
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

void quarantineBus() { recovering=true; recoveryAt=millis(); }

void failed(const char* reason) {
    quarantineBus();
    const bool linkFailure=pending==Request::Address || pending==Request::Run;
    if (cockpitResetQueued()) {
        const bool sent=pending==Request::Setting;
        // Never repeat a reset whose acknowledgement may have been lost.
        stopSession(); enabled=true; active=true; lastPoll=millis()-kPollMs;
        cockpitResetReconnect=sent; cockpitResetConfirmed=false;
        cockpitResetState=sent ? "Keine gültige Reset-Quittierung. Verbindung wird neu aufgebaut." :
            "Cockpit-Prüfung fehlgeschlagen, kein Reset gesendet.";
        return;
    }
    if (pending==Request::Identify) {
        identityValid=false;
        identityAttempted=++identifyFailures>=kIdentifyAttempts;
    }
    if (pending==Request::TrainingProfile) {
        daum::TrainingProfile unread{};
        unread.person=trainingProfileReadSlot;
        unread.retainLimitFrom(trainingProfile);
        trainingProfile=unread;
        trainingProfileCandidate={}; trainingProfileAwaitRun=false;
    }
    if (linkFailure) {
        if (personTestPhase==PersonTestPhase::Preflight || personTestPhase==PersonTestPhase::Write ||
            personTestPhase==PersonTestPhase::Ack) {
            cancelPersonTest("Personenwechsel nicht bestätigt. Cockpit prüfen, kein automatischer Wiederholungsversuch.",true);
        } else {
            if (personTestPhase==PersonTestPhase::Readback || personTestPhase==PersonTestPhase::ReadbackVerify) {
                personTestPhase=PersonTestPhase::Verify; // Only repeat reads, never 0x24.
                personBatch=false; personRequested=false; diagnosticBusy=false; personDataMask=0; personDataAt=0;
            }
            if (personTestLink.identified) {
                personTestLink.lost(millis());
                // Before continuing the switch, re-read the actual identity,
                // even if the transport recovers without a full stopSession.
                identityAttempted=false; identityValid=false; identifyFailures=0;
                personTestMessage="RS232 unterbrochen. Warte auf dasselbe Cockpit.";
            }
        }
    } else if (personTestBusy() && !(pending==Request::Identify && personTestLink.waiting))
        cancelPersonTest("Personenwechsel nicht bestätigt. Cockpit prüfen, kein automatischer Wiederholungsversuch.",true);
    if (linkFailure) { clearTrainingProfile(); lastPulseAck=-1; }
    if (profileTx.busy()) {
        if (pending==Request::Setting) profileReferences={};
        profileTraceEvent(reason,rx,rxLength);
        cancelProfile(pending==Request::Setting ?
        "Keine gültige Profilquittierung. Werte am Cockpit prüfen." :
        "Profilabfrage fehlgeschlagen. Cockpit prüfen und erneut lesen.");
    }
    if (linkFailure && expectedGear>=0) { expectedGear=-1; settingState="Gang nicht bestätigt, Cockpit prüfen"; }
    if (linkFailure && settingCount && settingFrames[settingIndex][0]==0x52 && pending!=Request::Setting) {
        settingCount=0; settingIndex=0;
        memset(settingFrames,0,sizeof(settingFrames));
        personControlState=settingState="Cockpit-Prüfung fehlgeschlagen, kein Pulsbefehl gesendet.";
    }
    if (linkFailure && startupClockPhase==daum::StartupClockPhase::Reading)
        finishStartupClock("Cockpit-Verbindung beim Uhrabgleich unterbrochen.");
    if (linkFailure && clockSettingQueued()) {
        if (startupClockWriting()) finishStartupClock("Automatischer Uhrabgleich abgebrochen. Cockpit-Uhr prüfen.");
        settingCount=0; settingIndex=0;
        memset(settingFrames,0,sizeof(settingFrames));
        settingState="Cockpit-Prüfung fehlgeschlagen. Uhr prüfen.";
    }
    if (linkFailure && nativeSettingQueued()) {
        settingCount=0; settingIndex=0;
        memset(settingFrames,0,sizeof(settingFrames));
        nativeState=settingState="Cockpit-Prüfung fehlgeschlagen, kein nativer Befehl gesendet";
    }
    if (linkFailure) {
        nativeZeroAnswered=false;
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
        if (startupClockWriting()) finishStartupClock("Keine gültige Uhr-Quittierung. Cockpit-Uhr prüfen.");
        if (nativeSettingQueued()) {
            captureNativeReply();
            nativeState="Keine gültige native Antwort, Cockpit prüfen";
        }
        if (settingFrames[settingIndex][0]==0x52) personControlState="Keine gültige Puls-Quittierung.";
        settingCount=0; settingIndex=0;
        memset(settingFrames,0,sizeof(settingFrames));
        settingState="Keine gültige Quittierung, Cockpit prüfen";
    }
    if (pending==Request::Program) {
        requestedProgram=-1;
        programResult=3;
        programState="Programmwechsel fehlgeschlagen: keine gültige Antwort. Programm und Optionen am Cockpit prüfen.";
    }
    // A failed control command does not invalidate a recent Run_Daten sample.
    if (linkFailure) {
        lastData=0; personDataMask=0; personDataAt=0;
        if (owner>=0 || controlEnabled) releaseControl("RS232 unterbrochen");
        clearFitness("RS232 unterbrochen. Last am Cockpit prüfen.");
    }
    if (pending == Request::Control) {
        if (!job.internal && !job.fitnessWeb) ftReply(job.handle, job.op, ftms::Failed);
        const bool web=job.fitnessWeb;
        job={};
        clearFitness("Keine gültige Quittierung. Last am Cockpit prüfen.");
        if (!web) releaseControl("Keine gültige RS232-Quittierung");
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
        stopSession(true);
        retrySince = millis();
        Serial.println("Polling paused after 3 errors; retry in 5 s.");
    }
}

void finishFrame() {
    if (pending==Request::Diagnostic) {
        const bool valid=validDiagnosticFrame();
        if (!valid) quarantineBus();
        finishDiagnostic(valid);
        return;
    }
    if (pending!=Request::Setting && pending!=Request::ProfileRead && pending!=Request::TrainingProfile) {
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
        // Address zero is valid.
        discovered=true;
    } else if (pending==Request::Identify) {
        if (!daum::identityReply(rx,rxLength,address)) { failed("invalid cockpit identity"); return; }
        identityAttempted=true; identityValid=true; cockpitType=rx[10];
        memcpy(currentCockpitIdentity,rx,sizeof(currentCockpitIdentity));
        if (personTestLink.identified && !personTestLink.matches(currentCockpitIdentity))
            cancelPersonTest("Anderes Cockpit erkannt. Personenwechsel abgebrochen.",true);
        Serial.printf("Cockpit type 0x%02X: %s\n",cockpitType,webCockpitName());
    } else if (pending==Request::TrainingProfile) {
        if (!freshRunData() || !daum::stationary(latest) || latest.person!=trainingProfileReadSlot ||
            !daum::decodeTrainingProfile(rx,rxLength,address,trainingProfileReadSlot,trainingProfileCandidate)) {
            failed("invalid training profile response"); return;
        }
        profileReferenceCandidate.read(trainingProfileReadSlot,rx+3,16);
        trainingProfileAwaitRun=true;
    } else if (pending==Request::ProfileRead) {
        profileTraceEvent("RX Profilblock",rx,rxLength);
        if (!freshRunData() || !profileTx.checkRun(latest) || !profileTx.onBlock(rx,rxLength,address)) {
            cancelProfile("Profil geändert oder nicht lesbar, erneut lesen");
            quarantineBus();
        }
    } else if (pending == Request::Program) {
        if (!validDaumProgramAck(rx,rxLength,address,static_cast<uint8_t>(requestedProgram))) {
            failed("invalid program acknowledgement or pedalling");
            return;
        }
        programState="Antwort erhalten, Programm wird am Cockpit geprüft.";
        programConfirmSince=millis();
    } else if (pending == Request::Setting) {
        const auto* sent=settingFrames[settingIndex];
        const size_t size=settingSizes[settingIndex];
        if (cockpitResetQueued()) {
            if (!daum::resetAck(address,rx,rxLength)) {
                failed("invalid reset acknowledgement"); return;
            }
            stopSession(); enabled=true; active=true; lastPoll=millis()-kPollMs;
            cockpitResetReconnect=true; cockpitResetConfirmed=true;
            cockpitResetState=settingState="Cockpit-Neustart quittiert. Verbindung wird neu aufgebaut.";
            return;
        }
        if (personTestPhase==PersonTestPhase::Ack) {
            if (!daum::personAck(sent,size,rx,rxLength)) {
                failed("person test acknowledgement differs"); return;
            }
            personTestPhase=PersonTestPhase::Verify; personTestAt=millis();
            personTestMessage="Quittiert. Prüfe aktive Person und zurückgelesenes Profil.";
            memset(settingFrames,0,sizeof(settingFrames));
        } else if (profileTx.busy()) {
            profileTraceEvent("RX Set_Person",rx,rxLength);
            const int limitW=int(profileTx.desired.values[7])*daum::powerStepW;
            const int limitPulse=profileTx.wattOnly && profileTx.preservedPulse<0 ? -1 : profileTx.desired.values[8];
            const uint8_t limitPerson=profileTx.slot, limitProgram=profileTx.program;
            if (!profileTx.onAck(sent,size,rx,rxLength)) {
                failed("person acknowledgement differs"); return;
            }
            temporaryPowerLimit=limitW; temporaryPulseLimit=limitPulse;
            temporaryLimitPerson=limitPerson; temporaryLimitProgram=limitProgram;
            if (fitnessStartPhase==FitnessStartPhase::Profile) fitnessStartAcked=true;
            settingCount=0; settingIndex=0;
            memset(settingFrames,0,sizeof(settingFrames));
            profileWriteState=settingState="Trainingslimits quittiert. Wirkung am Cockpit prüfen, nicht dauerhaft gespeichert.";
            profileTraceEvent(profileWriteState);
        } else {
            const bool gear=sent[0]==0x53, pulse=sent[0]==0x52;
            const bool native=daum::nativeSetting(sent[0]);
            if (native) {
                captureNativeReply();
                Serial.print("RX native setting "); printHex(rx,rxLength);
            }
            const bool ok=native ? daum::nativeSettingAck(sent[0],sent[1],rx,rxLength) :
                          (gear || pulse) ? daum::controlAck(sent,size,rx,rxLength) :
                                 daum::settingAck(sent[0],address,rx,rxLength);
            if (!ok) { failed("invalid setting acknowledgement"); return; }
            if (gear) { expectedGear=sent[2]; gearConfirmAt=millis(); }
            if (pulse) lastPulseAck=sent[2];
            if (native) {
                if (sent[0]==0x55 && daum::nativeSlopeZero(sent,size)) {
                    nativeZeroAnswered=true;
                    nativeState="Antwort auf 0 % erhalten. Cockpit prüfen und FTMS-Sperre bewusst aufheben.";
                } else {
                    nativeState=sent[0]==0x55 ?
                        "Steigungsantwort erhalten, Wert am Cockpit prüfen. FTMS gesperrt." :
                        "Fahrradtyp-Antwort erhalten, Wert am Cockpit prüfen.";
                }
            }
            if (clockSettingQueued()) clockRunRequested=false;
            ++settingIndex;
            if (settingIndex>=settingCount) {
                const bool clockWritten=settingFrames[0][0]==0x64;
                settingCount=0; settingIndex=0;
                memset(settingFrames,0,sizeof(settingFrames));
                if (pulse) {
                    personControlState="Pulswert quittiert. Dauerhafte Speicherung nicht bestätigt.";
                    personDataMask=0; personDataAt=0;
                    profileReadbackPending=true; profileReadbackSlot=pulsePerson;
                }
                settingState=pulse ? personControlState : native ? nativeState : gear ? "Gang quittiert, prüfe Cockpit-Daten" :
                    "Quittiert, Datum und Uhrzeit unter Cockpit-Diagnose prüfen";
                if (clockWritten) {
                    if (startupClockWriting()) finishStartupClock("Automatischer Uhrabgleich quittiert.");
                    requestDaumDiagnostics();
                }
            }
        }
    } else if (pending == Request::Control) {
        if (!daum::controlAck(job.wire,job.size,rx,rxLength)) {
            failed("invalid control acknowledgement");
            return;
        }
        // A valid physical Watt acknowledgement is shared, independent of the
        // origin or whether the BLE peer disconnected while the frame was in flight.
        if (job.wire[0]==0x51) {
            recordFitnessPowerAck(latest.person,latest.program,job.cmd.power);
        }
        if (!job.fitnessWeb) {
            ++ftTrace.acked;
            ftTrace.ackW=job.wire[0]==0x51 ? job.cmd.power : -1;
            ftTrace.add(millis()/1000,2,job.wire[0],ftTrace.ackW);
        }
        if (job.wire[0]==0x52) {
            pulsePerson=latest.person; pulseProgram=latest.program; lastPulseAck=job.cmd.pulse;
            personControlState="Zielpuls quittiert. Aktuellen Wert am Cockpit prüfen.";
            personDataMask=0; personDataAt=0;
            profileReadbackPending=true; profileReadbackSlot=pulsePerson;
            ftStatus(0x09,&job.cmd.pulse,1);
        }
        if (job.fitnessWeb) {
            const uint8_t w[]={uint8_t(job.cmd.power),uint8_t(job.cmd.power>>8)};
            if (latest.program==0) ftStatus(0x08,w,2);
            job={};
            pending=Request::None;
            rxLength=0;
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
                trainingPhase=daum::TrainingPhase::Running;
                ftStatus(0x04); ftTraining(0x0d);
            } else if (job.op==0x08) {
                simulation=false; trainingPhase=daum::TrainingPhase::Stopped;
                const uint8_t v=1; ftStatus(0x02,&v,1); ftTraining(1);
            }
            ftReply(job.handle,job.op,ftms::Success);
        } else lastSimPower=job.cmd.power;
        job={};
    } else {
        DaumRunData data = {};
        if ((identityValid && daum::cockpit(cockpitType).runBytes &&
             rxLength!=daum::cockpit(cockpitType).runBytes) ||
            !decodeDaumRunData(rx, rxLength, address, data)) {
            failed("invalid run data");
            return;
        }
        Serial.printf("watts=%u rpm=%u pulse=%u pedalling=%u invalid=0x%02X\n",
                      data.watts, data.rpm, data.pulse, data.pedalling,unsigned(data.invalidFields));
        learnedRunBytes=uint8_t(rxLength);
        if (hasRunHistory && (latest.person!=data.person || latest.program!=data.program)) { lastPulseAck=-1; personControlState=""; if (owner>=0 || simulation) releaseControl("Person oder Programm gewechselt"); }
        if (hasRunHistory && latest.person!=data.person) {
            if (owner>=0 || simulation) releaseControl();
            clearTrainingProfile();
            personDataMask=0; personDataAt=0; personDataId=255; personBlock={}; personBlockId=255;
            if (personBatch) {
                personBatch=false; personRequested=false; diagnosticBusy=false; diagnosticStep=-1;
            }
        }
        if (trainingProfileAwaitRun) {
            if (data.person==trainingProfileCandidate.person && daum::stationary(data) &&
                data.controlMeasurementsValid() && daum::webPowerProgram(data.program)) {
                trainingProfileCandidate.retainLimitFrom(trainingProfile);
                trainingProfile=trainingProfileCandidate;
                if (profileReferences.person==profileReferenceCandidate.person)
                    profileReferenceCandidate.pulseLimit=profileReferences.pulseLimit;
                profileReferences=profileReferenceCandidate;
            } else {
                daum::TrainingProfile unread{};
                unread.person=data.person;
                unread.retainLimitFrom(trainingProfile);
                trainingProfile=unread;
            }
            trainingProfileCandidate={}; profileReferenceCandidate={}; trainingProfileAwaitRun=false;
        }
        if (temporaryLimitPerson!=data.person || temporaryLimitProgram!=data.program)
            clearTemporaryLimits();
        latest=data;
        observeFitnessPower(data);
        if (fitnessStartPhase==FitnessStartPhase::Profile && fitnessStartAcked)
            fitnessStartVerified=true; // actual context checked by the start service

        lastData=millis();
        lastRunReceivedAt=lastData;
        if (cockpitResetReconnect) {
            cockpitResetReconnect=false;
            cockpitResetState=cockpitResetConfirmed ? "Cockpit-Neustart quittiert. Daum wieder verbunden." :
                "Daum wieder verbunden. Reset-Quittierung fehlte.";
        }
        hasRunHistory=true;
        // Automatically allow FTMS in manual mode. Never retain ownership across
        // a program change or a lost session.
        if ((nativeSlopeBlocked || !writeCapable() || !ftms::controlProgram(data.program) ||
             (simulation && !data.valid(InvalidSpeed))) && (controlEnabled || owner>=0)) {
            releaseControl("Cockpit nicht steuerbar");
        } else if (!nativeSlopeBlocked && writeCapable() && ftms::controlProgram(data.program) && ftmsAllowed) {
            controlEnabled=true;
        }
        if (requestedProgram>=0 && pending!=Request::Program) {
            if (data.program==requestedProgram) {
                programResult=2;
                programState="Programm im Cockpit bestätigt.";
                requestedProgram=-1;
            } else if (uint32_t(millis()-programConfirmSince)>5000) {
                programResult=3;
                programState="Programmwechsel fehlgeschlagen: Cockpit hat das gewünschte Programm nicht bestätigt. Optionen am Cockpit abschließen.";
                requestedProgram=-1;
            }
        }
        if (expectedGear>=0) {
            if (data.program!=gearProgram) {
                expectedGear=-1; settingState="Programm geändert, Gang prüfen";
            } else if (data.valid(InvalidGear) && data.gear==expectedGear) {
                expectedGear=-1; settingState="Gang im Cockpit bestätigt";
            } else if (uint32_t(millis()-gearConfirmAt)>5000) {
                expectedGear=-1; settingState="Gang nicht bestätigt, Cockpit prüfen";
            }
        }
        if (profileTx.busy()) {
            profileTraceEvent("RX Laufdaten",rx,rxLength);
            if (!profileTx.onRun(data)) cancelProfile("Person, Programm oder Bewegung geändert, Cockpit prüfen");
        }
        if (personTestLink.waiting) {
            if (!identityValid || !personTestLink.resume(millis(),currentCockpitIdentity))
                cancelPersonTest("Wiederverbindung nicht eindeutig oder zu spät. Cockpit prüfen.",true);
            else personTestMessage=personTestPhase==PersonTestPhase::Verify ?
                "Cockpit wieder verbunden. Prüfe Wechsel ohne erneuten Schreibbefehl." :
                "Cockpit wieder verbunden.";
        }
        if (personTestBusy()) {
            if (!personTestSafe()) {
                cancelPersonTest("Zustand geändert. Personenwechsel abgebrochen, Cockpit prüfen.",true);
            } else if (personTestPhase==PersonTestPhase::Preflight) {
                if (data.person==personTestFrom && data.program==personTestProgram)
                    personTestPhase=PersonTestPhase::Write;
                else cancelPersonTest("Person oder Programm geändert, nichts gesendet.",true);
            } else if (personTestPhase==PersonTestPhase::Verify && data.person==personTestTo) {
                if (!personSwitchPayload.applying) {
                    temporaryPowerLimit=daum::minPowerW; temporaryPulseLimit=daum::minPulseLimit;
                    temporaryLimitPerson=data.person; temporaryLimitProgram=data.program;
                }
                personTestPhase=PersonTestPhase::Readback;
                if (!requestDaumPersonData())
                    cancelPersonTest("Person gewechselt, Profil konnte nicht gelesen werden.",true);
            } else if (personTestPhase==PersonTestPhase::Verify && data.person!=personTestFrom) {
                cancelPersonTest("Andere Person ausgewählt. Personenwechsel abgebrochen, Cockpit prüfen.",true);
            } else if (personTestPhase==PersonTestPhase::Readback && data.person!=personTestTo) {
                cancelPersonTest("Person während Rücklesung geändert, Cockpit prüfen.",true);
            } else if (personTestPhase==PersonTestPhase::ReadbackVerify) {
                finishPersonTestReadback(data);
            }
        }
        if (profileReadbackPending && !profileTx.busy()) {
            if (data.person!=profileReadbackSlot) profileReadbackPending=false;
            else if (daum::stationary(data) && requestDaumPersonData()) profileReadbackPending=false;
        }
        lastSpeed=data.valid(InvalidSpeed) ? data.speed : 0;
        publishPower(data, millis());
        publishHeartRate(data);
        // Speed is mandatory in the normal Indoor Bike Data packet. A bad
        // speed does not affect CPS, while optional damaged fields can be omitted.
        ftPublish(data);
    }
    pending = Request::None;
    rxLength = 0;
    failures = 0;
}

void sendControlJob() {
    rxLength=0;
    overflow=false;
    pending=Request::Control;
    if (!job.fitnessWeb) { ++ftTrace.sent; ftTrace.sentW=job.wire[0]==0x51 ? job.cmd.power : -1; ftTrace.add(millis()/1000,1,job.wire[0],ftTrace.sentW); }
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
    if (resetAll) releaseControl("BLE-Steuerverbindung getrennt");
    if (overflowed) {
        FtEvent e{};
        while (xQueueReceive(ftQueue,&e,0)==pdTRUE) {}
    }
}

