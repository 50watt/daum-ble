#pragma once
// Internal module included within the application namespace.
// Read-only bounded batches, each at most 120 samples. No persistent storage.
void trainingHistoryApi() {
    if (!controlAuthorized()) return;
    static const String boot=randomHex(8);
    const auto& h=trainingHistory;
    uint32_t start=h.first();
    if (portalWeb.arg("boot")==boot && portalWeb.arg("generation")==String(h.generation())) {
        const String cursor=portalWeb.arg("cursor");
        char* end=nullptr;
        const unsigned long requested=strtoul(cursor.c_str(),&end,10);
        if (cursor.length() && *end==0 && requested>=h.first() && requested<=h.next())
            start=uint32_t(requested);
    }
    const uint32_t next=start+((h.next()-start)>120 ? 120 : h.next()-start);
    portalWeb.sendHeader("Cache-Control","no-store");
    String body;
    if (!body.reserve(4096)) { portalWeb.send(503,"text/plain","Not enough memory"); return; }
    body=F("{\"boot\":"); body+=jsonString(boot);
    body+=F(",\"generation\":"); body+=String(h.generation());
    body+=F(",\"start\":"); body+=String(start);
    body+=F(",\"next\":"); body+=String(next);
    body+=F(",\"more\":"); body+=next<h.next() ? "true" : "false";
    body+=F(",\"points\":[");
    for (uint32_t i=start;i<next;++i) {
        if (i!=start) body+=',';
        const auto& p=h.at(i);
        body+='['; body+=String(p.seconds); body+=',';
        body+=p.watts==daum::TrainingHistory::missingWatts ? "null" : String(p.watts); body+=',';
        body+=p.pulse==daum::TrainingHistory::missingByte ? "null" : String(p.pulse); body+=',';
        body+=p.rpm==daum::TrainingHistory::missingByte ? "null" : String(p.rpm); body+=']';
    }
    body+=F("]}");
    portalWeb.send(200,"application/json; charset=utf-8",body);
}
// Live training values are available only to authenticated LAN clients.
void liveStatusApi() {
    if (!controlAuthorized()) return;
    if (portalWeb.arg("training")=="1") fitnessReadDefaults();
    const auto live=webLiveStatus();
    auto* server=NimBLEDevice::getServer();
    String body;
    body.reserve(4096);
    body=F("{\"fresh\":");
    body+=live.fresh ? "true" : "false";
    body+=F(",\"watts\":"); body+=live.fresh && live.run.valid(InvalidPower) ? String(live.watts) : "null";
    body+=F(",\"rpm\":"); body+=live.fresh && live.run.valid(InvalidRpm) ? String(live.rpm) : "null";
    body+=F(",\"pulse\":"); body+=live.fresh && live.run.valid(InvalidPulse) && live.pulse ? String(live.pulse) : "null";
    body+=F(",\"speed\":"); body+=live.fresh && live.run.valid(InvalidSpeed) ? String(live.speed) : "null";
    body+=F(",\"deviceName\":"); body+=jsonString(String(daumDeviceName()));
    body+=F(",\"wifiRssiDbm\":"); body+=WiFi.status()==WL_CONNECTED ? String(WiFi.RSSI()) : "null";
    body+=F(",\"wifiPowerSave\":"); body+=WiFi.status()==WL_CONNECTED ? String(unsigned(WiFi.getSleep())) : "null";
    body+=F(",\"wifiSetupState\":"); body+=jsonString(setupState);
    body+=F(",\"wifiSsid\":"); body+=jsonString(WiFi.status()==WL_CONNECTED ? WiFi.SSID() : String(""));
    body+=F(",\"ageMs\":"); body+=live.fresh ? String(live.ageMs) : "null";
    loadProfiles();
    body+=F(",\"chipTemp\":"); body+=isfinite(chipTemperature) ? String(chipTemperature,1) : "null";
    body+=F(",\"personLabel\":");
    body+=jsonString(live.fresh && live.run.person>=1 && live.run.person<=4 ?
                    personNames[live.run.person-1] : String(""));
    appendPersonSwitchJson(body);
    body+=F(",\"clockBatteryHint\":"); body+=cockpitBatteryHint() ? "true" : "false";
    body+=F(",\"settingState\":"); body+=jsonString(settingState);
    body+=F(",\"profileWriteState\":"); body+=jsonString(profileWriteState);
    body+=F(",\"profileWriteBusy\":"); body+=webProfileBusy() ? "true" : "false";
    body+=F(",\"profileAttempt\":"); body+=String(webProfileAttempt());
    body+=F(",\"httpIdleConnectionsDropped\":"); body+=String(portalWeb.idleConnectionsDropped);
    body+=F(",\"canSetWattLimit\":"); body+=canSetWattLimit() ? "true" : "false";
    body+=F(",\"canReadProfile\":"); body+=live.fresh && live.run.person>=1 && live.run.person<=daum::maxPerson && !*diagnosticBlockReason() ? "true" : "false";
    body+=F(",\"profileReading\":"); body+=webDiagnosticsBusy() ? "true" : "false";
    body+=F(",\"profileReadComplete\":"); body+=live.fresh && webPersonDataId()==live.run.person && webPersonDataMask()==63 ? "true" : "false";
    body+=F(",\"pulseAssessment\":"); body+=jsonString(live.fresh && live.run.valid(InvalidPulse) ? daumPulseStateLabel(live.pulse,live.run.pulseState) : "");
    body+=F(",\"canSetPersonControl\":"); body+=canSetPersonControl() ? "true" : "false";
    body+=F(",\"personControlState\":"); body+=jsonString(personControlState);
    body+=F(",\"cockpitResetState\":"); body+=jsonString(cockpitResetState);
    body+=F(",\"canResetCockpit\":"); body+=canResetCockpit() ? "true" : "false";
    body+=F(",\"canRestartDongle\":"); body+=canRestartDongle() ? "true" : "false";
    body+=F(",\"cockpitResetReason\":"); body+=jsonString(cockpitResetReason());
    body+=F(",\"dongleRestartReason\":"); body+=jsonString(dongleRestartReason());
    body+=F(",\"uptimeSeconds\":"); body+=String(uint32_t(esp_timer_get_time()/1000000));
    body+=F(",\"heapFree\":"); body+=String(ESP.getFreeHeap());
    body+=F(",\"heapLargest\":"); body+=String(ESP.getMaxAllocHeap());
    body+=F(",\"heapMin\":"); body+=String(ESP.getMinFreeHeap());
    body+=F(",\"historySamples\":"); body+=String(trainingHistory.size());
    body+=F(",\"historyCapacity\":"); body+=String(daum::TrainingHistory::capacity);
    body+=F(",\"historyBytes\":"); body+=String(sizeof(trainingHistory));
    body+=F(",\"assetCssRequests\":"); body+=String(webAssetCssRequests);
    body+=F(",\"assetJsRequests\":"); body+=String(webAssetJsRequests);
    body+=F(",\"assetPayloadBytes\":"); body+=String(webAssetPayloadBytes);
    const auto profile=webTrainingProfile();
    body+=F(",\"ftmsLimits\":{\"hardwareMaxW\":"); body+=String(daum::maxPowerW);
    body+=F(",\"effectiveMaxW\":"); body+=live.fresh && webWritesSupported() ? String(effectiveTrainingMaxPower()) : "null";
    body+=F(",\"temporaryLimitW\":"); body+=live.fresh && webTemporaryLimitW()>=0 ? String(webTemporaryLimitW()) : "null";
    body+=F(",\"profileLimitW\":"); body+=live.fresh && profile.limitKnown ? String(profile.personalLimitW) : "null";
    body+=F(",\"retainedLimitW\":"); body+=live.fresh && profile.retainedLimit ? String(profile.personalLimitW) : "null";
    body+=F(",\"riderWeightKg\":"); body+=live.fresh && profile.weightKg ? String(profile.weightKg,1) : "null";
    body+=F(",\"systemMassKg\":"); body+=String(profile.systemMassKg(),1);
    body+=F(",\"fallbackMass\":"); body+=profile.weightKg ? "false" : "true";
    body+="}";
    // Profile values are defaults, not a readback of active temporary targets.
    const bool profileFresh=live.fresh && live.run.person>=1 && live.run.person<=4 &&
        webPersonDataId()==live.run.person && webPersonDataMask()==63;
    const auto* personBytes=webPersonData();
    const int cardio=live.fresh ? webProfileReferenceCardio() : -1;
    const int cadence=profileFresh && personBytes[7]>0 && personBytes[7]<=daum::maxRpm ? personBytes[7] : -1;
    body+=F(",\"training\":{\"profileCardioBpm\":"); body+=cardio>=0 ? String(cardio) : "null";
    body+=F(",\"profileRpm\":"); body+=cadence>=0 ? String(cadence) : "null";
    const int pw=fitnessDefaultWatts(), pp=fitnessDefaultPulse(), pa=webLastPulseAck(), wa=webConfirmedTrainingWatts();
    body+=F(",\"profileLimitW\":"); body+=pw>=0 ? String(pw) : live.fresh && webProfileReferenceWatts()>=0 ? String(webProfileReferenceWatts()) : "null";
    body+=F(",\"profileLimitBpm\":"); body+=pp>=0 ? String(pp) : live.fresh && webProfileReferencePulse()>=0 ? String(webProfileReferencePulse()) : "null";
    body+=F(",\"temporaryPulseLimit\":"); body+=live.fresh && webTemporaryLimitPulse()>=0 ? String(webTemporaryLimitPulse()) : "null";
    body+=F(",\"pulseState\":"); body+=jsonString(webTrainingPulseState());
    body+=F(",\"lastPulseAck\":"); body+=pa>=0 ? String(pa) : "null";
    body+=F(",\"confirmedW\":"); body+=wa>=0 ? String(wa) : "null";
    const auto power=webFitnessStatus();
    const int adjustmentAck=webLastCardioPowerAck(), wattLimit=webDisplayWattLimit();
    body+=F(",\"adjustmentBase\":"); body+=power.adjustmentBase>=0 ? String(power.adjustmentBase) : "null";
    body+=F(",\"adjustmentMax\":"); body+=live.fresh ? String(power.maximum) : "null";
    body+=F(",\"adjustmentRequested\":"); body+=power.requested>=0 ? String(power.requested) : "null";
    body+=F(",\"adjustmentAck\":"); body+=adjustmentAck>=0 ? String(adjustmentAck) : "null";
    body+=F(",\"adjustmentState\":"); body+=jsonString(power.message);
    body+=F(",\"wattLimitW\":"); body+=wattLimit>=0 ? String(wattLimit) : "null";
    body+=F(",\"wattLimitTemporary\":"); body+=live.fresh && webTemporaryLimitW()>=0 ? "true" : "false";

    body+=F(",\"stationary\":"); body+=live.fresh && daum::stationary(live.run) ? "true" : "false";
    body+="}";
    body+=F(",\"invalidFields\":"); body+=live.fresh ? String(live.run.invalidFields) : "null";
    const auto control=webControlStatus();
    body+=F(",\"programName\":\""); body+=control.fresh ? daumProgram(control.program).name : "—";
    body+=F("\",\"programMark\":"); body+=jsonString(control.fresh ? (*daumProgramMark(control.program) ? String(daumProgramMark(control.program)) : String(control.program)) : String(""));
    body+=F(",\"programState\":\""); body+=control.state;
    body+=F("\",\"canSelectProgram\":");
    body+=webWritesSupported() && control.fresh && !control.pedalling && !control.busy ? "true" : "false";
    const auto gate=webUpdateGate();
    const auto blocked=daum::updateBlock(gate);
    body+=F(",\"update\":{\"ready\":"); body+=blocked==daum::UpdateBlock::None ? "true" : "false";
    body+=F(",\"canPrepare\":"); body+=daum::canPrepareUpdate(gate) ? "true" : "false";
    body+=F(",\"prepared\":"); body+=webUpdatePrepared() ? "true" : "false";
    body+=F(",\"owner\":"); body+=gate.owner ? "true" : "false";
    body+=F(",\"peers\":"); body+=String(gate.peers);
    body+=F(",\"message\":"); body+=jsonString(webUpdateBlockMessage(blocked));
    body+="}";
    body+=F(",\"run\":");
    if (!live.fresh) body+="null";
    else {
        const auto& r=live.run;
        body+=F("{\"gear\":"); body+=r.valid(InvalidGear) ? String(r.gear) : "null";
        body+=F(",\"distance\":"); body+=String(r.distanceDeciKm);
        body+=F(",\"seconds\":"); body+=String(r.elapsedSeconds);
        body+=F(",\"person\":"); body+=String(r.person);
        body+=F(",\"program\":"); body+=String(r.program);
        body+=F(",\"energy\":"); body+=String(r.energy100J);
        body+=F(",\"realEnergy\":"); body+=r.hasRealEnergy ? String(r.realEnergy100J) : "null";
        body+=F(",\"pulseState\":"); body+=String(r.pulseState);
        body+="}";
    }
    const auto serial=webSerialStatus();
    body+=F(",\"serial\":{\"enabled\":"); body+=serial.enabled ? "true" : "false";
    body+=F(",\"active\":"); body+=serial.active ? "true" : "false";
    body+=F(",\"discovered\":"); body+=serial.discovered ? "true" : "false";
    body+=F(",\"runAgeMs\":"); body+=serial.hasRun ? String(serial.runAgeMs) : "null";
    body+=F(",\"errorAgeMs\":"); body+=serial.hasError ? String(serial.errorAgeMs) : "null";
    body+=F(",\"errors\":"); body+=String(serial.errorCount);
    body+=F(",\"error\":"); body+=jsonString(serial.error);
    body+=F(",\"frame\":"); body+=jsonString(serial.frame);
    body+="}";
    body+=F(",\"ble\":{\"controlled\":"); body+=control.owner ? "true" : "false";
    body+=F(",\"peers\":[");
    const auto peers=server->getPeerDevices();
    for (size_t i=0;i<peers.size();++i) {
        if (i) body+=",";
        const uint16_t handle=peers[i];
        const auto info=server->getPeerInfoByHandle(handle);
        const auto addr=info.getAddress().toString();
        body+=F("{\"handle\":"); body+=String(handle);
        body+=F(",\"address\":"); body+=jsonString(String(addr.c_str()));
        body+=F(",\"controlling\":"); body+=webPeerControls(handle) ? "true" : "false";
        body+="}";
    }
    body+=F("],\"advertising\":");
    body+=NimBLEDevice::getAdvertising()->isAdvertising() ? "true" : "false";
    body+=F(",\"connected\":"); body+=String(server->getConnectedCount());
    body+=F(",\"capacity\":"); body+=String(kMaxBlePeers);
    body+=F(",\"connects\":"); body+=String(bleConnects.load());
    const uint32_t disconnects=bleDisconnects.load();
    body+=F(",\"disconnects\":"); body+=String(disconnects);
    body+=F(",\"lastDisconnectReason\":");
    body+=disconnects ? String(bleDisconnectReason.load()) : "null";
    body+=F(",\"history\":[");
    for (size_t i=0;i<bleHistoryCount;++i) {
        if (i) body+=",";
        const auto& event=bleHistory[i];
        body+=F("{\"reason\":"); body+=String(event.reason);
        body+=F(",\"text\":\""); body+=bleDisconnectText(event.reason);
        body+=F("\",\"epoch\":"); body+=String(uint32_t(bleEventEpoch(event)));
        body+=F(",\"uptimeSeconds\":"); body+=String(uint32_t(event.uptimeMs/1000));
        body+="}";
    }
    body+=F("],\"dropped\":"); body+=String(bleHistoryDropped.load());
    body+="}";
    body+=F(",\"firmware\":{\"version\":\""); body+=kFirmwareVersion;
    body+=F("\",\"build\":\""); body+=kFirmwareBuild; body+=F("\"}}");
    portalWeb.send(200,"application/json; charset=utf-8",body);
}

// Read-only LAN boot probe: intentionally works after the RAM login session is lost.
void updateHealthApi() {
    if (!webLanLocal()) { portalWeb.send(403,"text/plain","Forbidden"); return; }
    static const String bootId=randomHex(12);
    String body=F("{\"version\":");
    body+=jsonString(kFirmwareVersion);
    body+=F(",\"boot\":");
    body+=jsonString(bootId);
    body+="}";
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(200,"application/json; charset=utf-8",body);
}
bool webUploadAuthorized() {
    return webLanLocal() && webPassword.length()>=8 && webSessionAuthorized() &&
        controlToken.length() && portalWeb.hasHeader("X-CSRF-Token") &&
        portalWeb.header("X-CSRF-Token")==controlToken;
}
bool webUploadStarted=false, webUploadStopped=false, webUploadReceived=false;
int webUploadResult=400;
void cancelWebUpload() {
    if (webUploadStarted) { Update.abort(); webUploadStarted=false; }
    webUploadReceived=false;
    if (webUploadStopped) {
        otaUpdating=false;
        resumeAfterWebUpdate();
        webUploadStopped=false;
    }
}
void webUpload() {
    HTTPUpload& upload=portalWeb.upload();
    if (webUploadReceived) {
        // A second file or an interrupted multipart request must not be committed.
        if (upload.status==UPLOAD_FILE_START || upload.status==UPLOAD_FILE_ABORTED) {
            webUploadResult=400;
            cancelWebUpload();
        }
        return;
    }
    if (upload.status==UPLOAD_FILE_START) {
        webUploadResult=403;
        if (!webUploadAuthorized()) return;
        if (daum::updateBlock(webUpdateGate())!=daum::UpdateBlock::None) {
            webUploadResult=409; return;
        }
        String filename=upload.filename;
        filename.toLowerCase();
        if (!filename.endsWith(".bin")) { webUploadResult=400; return; }
        webUploadResult=100; // Authorized, waiting for the first image bytes.
    } else if (upload.status==UPLOAD_FILE_WRITE && webUploadResult==100) {
        if (!upload.currentSize) return;
        if (!webUploadStarted) {
            if (daum::updateBlock(webUpdateGate())!=daum::UpdateBlock::None) { webUploadResult=409; return; }
            if (upload.buf[0]!=0xe9) { webUploadResult=400; return; }
            if (!Update.begin(UPDATE_SIZE_UNKNOWN,U_FLASH)) { webUploadResult=500; return; }
            webUploadStarted=true;
            otaUpdating=true;
            stopForWebUpdate();
            webUploadStopped=true;
        }
        if (Update.write(upload.buf,upload.currentSize)!=upload.currentSize) {
            webUploadResult=500;
            cancelWebUpload();
        }
    } else if (upload.status==UPLOAD_FILE_END) {
        if (webUploadResult==100 && webUploadStarted) webUploadReceived=true;
        else {
            if (webUploadResult==100) webUploadResult=400;
            cancelWebUpload();
        }
    } else if (upload.status==UPLOAD_FILE_ABORTED) {
        webUploadResult=400;
        cancelWebUpload();
    }
}
void webUploadFinish() {
    if (!controlAuthorized()) { cancelWebUpload(); return; }
    if (!webUploadAuthorized()) {
        cancelWebUpload();
        portalWeb.send(403,"text/plain; charset=utf-8","Ungültige Anmeldung oder CSRF-Token.");
        return;
    }
    if (webUploadResult==100 && webUploadStarted && webUploadReceived) {
        if (Update.end(true)) {
            webUploadStarted=false;
            webUploadResult=200;
        } else webUploadResult=500;
    }
    const bool success=webUploadResult==200;
    const int result=webUploadResult==100 ? 400 : webUploadResult;
    if (!success) cancelWebUpload();
    webUploadReceived=false;
    webUploadResult=400;
    portalWeb.send(success ? 200 : result, "text/plain; charset=utf-8",
        success ? "Firmware geprüft. Neustart läuft." :
        result==409 ? "Training beenden und Trainings-App trennen." :
        result==403 ? "Upload nicht erlaubt." : "Upload fehlgeschlagen. Firmware-Datei prüfen.");
    if (success) { delay(300); ESP.restart(); }
}
String diagnosticHex(const uint8_t* bytes, size_t count) {
    String out;
    char pair[4];
    for (size_t i=0; i<count; ++i) {
        snprintf(pair,sizeof(pair),"%02X",bytes[i]);
        if (i) out+=" ";
        out+=pair;
    }
    return out;
}
void diagnosticsApi() {
    if (!controlAuthorized()) return;
    const auto* d=webDiagnostics();
    const auto live=webLiveStatus();
    String body;
    body.reserve(4096);
    body=F("{\"busy\":");
    body+=webDiagnosticsBusy() ? "true" : "false";
    body+=F(",\"personTestMask\":"); body+=String(webPersonTestMask());
    body+=F(",\"personTestState\":"); body+=jsonString(webPersonTestState());
    body+=F(",\"personTestCapture\":"); body+=personTestCaptureAvailable() ? "true" : "false";
    body+=F(",\"personTestSwitch\":"); body+=personTestSwitchAvailable() ? "true" : "false";
    const auto& probe=webPersonProbe();
    body+=F(",\"personProbe\":{\"slot\":"); body+=String(probe.slot);
    body+=F(",\"armed\":"); body+=probe.armed ? "true" : "false";
    body+=F(",\"sent\":"); body+=probe.sent ? "true" : "false";
    body+=F(",\"restored\":"); body+=probe.restored ? "true" : "false";
    body+=F(",\"canBackup\":"); body+=personProbeCanBackup() ? "true" : "false";
    body+=F(",\"canSend\":"); body+=personProbeCanSend() ? "true" : "false";
    body+=F(",\"canRestore\":"); body+=personProbeCanRestore() ? "true" : "false";
    body+=F(",\"busy\":"); body+=webPersonSwitchBusy() ? "true" : "false";
    body+=F(",\"original\":"); body+=probe.slot ? jsonString(diagnosticHex(probe.original.values,daum::profileFields)) : "null";
    body+=F(",\"modified\":"); body+=probe.slot ? jsonString(diagnosticHex(probe.modified.values,daum::profileFields)) : "null";
    body+=F(",\"observed\":"); body+=probe.observedValid ? jsonString(diagnosticHex(probe.observed.values,daum::profileFields)) : "null";
    body+=F(",\"current\":");
    const bool current=webPersonProbeCurrent();
    body+=current ? jsonString(diagnosticHex(webPersonData()+8,daum::profileFields)) : "null";
    body+=F("}");
    body+=F(",\"clockSyncState\":"); body+=jsonString(startupClockState());
    body+=F(",\"clockBatteryHint\":"); body+=cockpitBatteryHint() ? "true" : "false";
    body+=F(",\"internetClockReady\":"); daum::CivilClock internet{}; body+=internetClock(internet) ? "true" : "false";
    body+=F(",\"cockpitName\":"); body+=jsonString(String(webCockpitName()));
    body+=F(",\"cockpitTypeRaw\":"); body+=String(webCockpitType());
    body+=F(",\"runLength\":"); body+=String(webRunLength());
    body+=F(",\"writesSupported\":"); body+=webWritesSupported() ? "true" : "false";
    body+=F(",\"gearSpeedDeci\":"); body+=String(webEstimatedSpeed());
    body+=F(",\"gearAvailable\":"); body+=canWriteSettings() && daum::distanceProgram(live.run.program) ? "true" : "false";
    body+=F(",\"nativeAvailable\":"); body+=canWriteNativeSettings() ? "true" : "false";
    body+=F(",\"nativeSlopeBlocked\":"); body+=webNativeSlopeBlocked() ? "true" : "false";
    body+=F(",\"nativeZeroAnswered\":"); body+=webNativeZeroAnswered() ? "true" : "false";
    body+=F(",\"nativeState\":"); body+=jsonString(webNativeState());
    body+=F(",\"nativeReply\":"); body+=jsonString(webNativeReply());
    body+=F(",\"profileWriteState\":"); body+=jsonString(String(profileWriteState));
    body+=F(",\"profileWriteBusy\":"); body+=webProfileBusy() ? "true" : "false";
    body+=F(",\"profileWriteReason\":"); body+=jsonString(String(profileWriteBlockReason()));
    body+=F(",\"profileAttempt\":"); body+=String(webProfileAttempt());
    body+=F(",\"profileTrace\":"); body+=jsonString(String(webProfileTrace()));
    body+=F(",\"readReason\":"); body+=jsonString(String(diagnosticBlockReason()));
    body+=F(",\"version\":");
    body+=d[0].size==3 ? String(d[0].bytes[2]) : "null";
    body+=F(",\"serial\":\"");
    if (d[1].size==11) body+=diagnosticHex(d[1].bytes+2,8);
    body+=F("\",\"type\":");
    body+=d[1].size==11 ? String(d[1].bytes[10]) : "null";
    body+=F(",\"temperature\":");
    if (d[2].size==4) {
        const int raw=(int(d[2].bytes[2])<<8)|d[2].bytes[3];
        const float temp=(raw-2692)/10.0f;
        body+=temp>=-20 && temp<=100 ? String(temp,1) : "null";
    } else body+="null";
    body+=F(",\"language\":"); body+=d[3].size==3 ? String(d[3].bytes[2]) : "null";
    body+=F(",\"time\":\"");
    if (d[4].size==5 && d[4].bytes[2]<60 && d[4].bytes[3]<60 && d[4].bytes[4]<24) {
        char value[12]; snprintf(value,sizeof(value),"%02u:%02u:%02u",
            d[4].bytes[4],d[4].bytes[3],d[4].bytes[2]); body+=value;
    }
    body+=F("\",\"date\":\"");
    if (d[5].size==5 && d[5].bytes[2]>=1 && d[5].bytes[2]<=31 &&
        d[5].bytes[3]>=1 && d[5].bytes[3]<=12 && d[5].bytes[4]<=99) {
        char value[16]; snprintf(value,sizeof(value),"%02u.%02u.%04u",
            d[5].bytes[2],d[5].bytes[3],2000+unsigned(d[5].bytes[4])); body+=value;
    }
    body+=F("\",\"personBlock\":\"");
    const auto& person=webPersonBlock();
    if (person.size==19 && live.fresh && live.run.person==webPersonBlockId())
        body+=diagnosticHex(person.bytes+3,16);
    body+=F("\",\"block\":"); body+=String(webPersonBlockNumber());
    body+=F(",\"blockOp\":"); body+=String(webPersonBlockOp());
    body+=F(",\"person\":"); body+=live.fresh ? String(live.run.person) : "null";
    body+=F(",\"activeProgram\":"); body+=live.fresh ? String(live.run.program) : "null";
    body+=F(",\"personData\":\"");
    const bool samePerson=live.fresh && live.run.person==webPersonDataId();
    if (samePerson && webPersonDataMask()==63) {
        const auto* bytes=webPersonData();
        for (unsigned i=0;i<6;++i) {
            if (i) body+=" ";
            body+=diagnosticHex(bytes+16*i,16);
        }
    }
    body+=F("\",\"personProgram\":");
    if (samePerson && webPersonDataMask()==63) {
        const unsigned n=webPersonData()[1];
        body+=F("{\"name\":"); body+=jsonString(String(daumProgram(n).name));
        body+=F(",\"mark\":"); body+=jsonString(String(daumProgramMark(n)));
        body+=F(",\"number\":"); body+=String(n); body+="}";
    } else body+="null";
    body+=F(",\"personMask\":"); body+=samePerson ? String(webPersonDataMask()) : "0";
    body+=F(",\"attempted\":[");
    for (unsigned i=0;i<6;++i) {
        if (i) body+=",";
        body+=d[i].attempted ? "true" : "false";
    }
    body+=F("]}");
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(200,"application/json; charset=utf-8",body);
}


