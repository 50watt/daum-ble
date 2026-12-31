#pragma once
// All state changes run on the same loop as FTMS, HTTP and the serial bus.
bool webPowerReady() {
    return !fitnessStartBusy() && !otaUpdating && !webUpdatePrepared() && !dongleRestartPending && wifiEnabled && WiFi.status()==WL_CONNECTED && controlToken.length() &&
        writeCapable() && freshRunData() && daum::webPowerProgram(latest.program) &&
        latest.person<=daum::maxPerson && !nativeSlopeBlocked &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 &&
        requestedProgram<0 && pending!=Request::Program && !recovering;
}
bool fitnessReady() { return webPowerReady() && latest.program==0; }
// Explicit program selection in standstill; no physical start command.
bool fitnessCanSelectManualProgram() {
    return !fitnessStartBusy() && !otaUpdating && !webUpdatePrepared() && !dongleRestartPending && !recovering &&
        writeCapable() && freshRunData() && latest.program!=0 && daum::stationary(latest) &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 && requestedProgram<0 &&
        pending!=Request::Program && pending!=Request::Control && fitnessQueued<0;
}
bool fitnessSelectManualProgram() {
    return fitnessCanSelectManualProgram() && queueProgram(0);
}
// Run data has a single Watt field, not a separately verified cockpit setpoint.
// A sustained difference invalidates the shared reference, never sends a command.
void observeFitnessPower(const DaumRunData& data) {
    if (fitnessConfirmed<0 || data.person!=fitnessPerson ||
        fitnessProgram!=0 || data.program!=0 || !data.pedalling || !data.rpm ||
        !data.controlMeasurementsValid() || data.measuredWatts()==unsigned(fitnessConfirmed)) {
        fitnessMismatchSamples=0; return;
    }
    if (++fitnessMismatchSamples>=3) {
        fitnessConfirmed=-1; fitnessMismatchSamples=0;
        fitnessMessage="Leistung weicht vom zuletzt quittierten Soll ab. Cockpit prüfen.";
    }
}
// Only use a fresh, valid moving measurement for relative actions. When the
// last acknowledgement disagrees, wait for the discrepancy to settle.
int fitnessAdjustmentBase() {
    if (!freshRunData() || !latest.pedalling || !latest.rpm ||
        !latest.controlMeasurementsValid()) return -1;
    const int measured=int(latest.measuredWatts());
    if (!daum::validPowerTarget(measured) ||
        (latest.program==0 && fitnessProgram==0 && latest.person==fitnessPerson && fitnessConfirmed>=0 && measured!=fitnessConfirmed)) return -1;
    return measured;
}
void recordFitnessPowerAck(unsigned person,unsigned program,int watts) {
    fitnessPerson=int(person);
    fitnessProgram=int(program);
    fitnessConfirmed=watts;
    fitnessMismatchSamples=0;
    fitnessMessage=program==47 ? "Leistungsänderung quittiert. Cardio regelt weiter." : "Zielleistung quittiert";
}
int webPowerLimitReference() {
    if (!freshRunData()) return -1;
    const int temporary=webTemporaryLimitW();
    if (temporary>=0) return temporary;
    const int profile=fitnessDefaultWatts();
    if (profile>=0) return profile;
    return trainingProfile.person==latest.person && trainingProfile.limitKnown ? trainingProfile.personalLimitW : -1;
}
int webProfileReferenceWatts() { return freshRunData() ? profileReferences.watts(latest.person) : -1; }
int webProfileReferenceCardio() { return freshRunData() ? profileReferences.cardio(latest.person) : -1; }
int webProfileReferencePulse() { return freshRunData() ? profileReferences.pulse(latest.person) : -1; }
int webDisplayWattLimit() {
    const int limit=webPowerLimitReference();
    return limit>=0 || !freshRunData() ? limit : profileReferences.watts(latest.person);
}
int webDisplayCardioTarget() {
    if (!freshRunData() || latest.program!=47) return -1;
    const int ack=webLastPulseAck();
    return ack>=0 ? ack : profileReferences.cardio(latest.person);
}
int webPowerMaximum() {
    const int max=effectiveTrainingMaxPower();
    const int limit=webPowerLimitReference();
    if (limit>0 && limit<max) return limit;
    // In Cardio, never increase beyond a known limit when the person's profile
    // has not yet been read. Decreases remain possible using the current load.
    if (latest.program==47 && latest.person>0 && limit<0 &&
        !(trainingProfile.person==latest.person && trainingProfile.retainedLimit)) {
        const int base=fitnessAdjustmentBase();
        return base>=0 && base<max ? base : max;
    }
    return max;
}
bool queueWebPower(unsigned person,unsigned program,int watts,int base) {
    if (!webPowerReady() || latest.person!=person || latest.program!=program ||
        pending==Request::Control || fitnessQueued>=0 ||
        !daum::validPowerTarget(watts,webPowerMaximum())) return false;
    if (fitnessPerson!=int(person) || fitnessProgram!=int(program)) fitnessConfirmed=-1;
    fitnessQueued=watts;
    fitnessQueuedBase=base;
    fitnessPerson=latest.person;
    fitnessProgram=latest.program;
    fitnessMessage="Warte auf Watt-Quittierung";
    return true;
}
bool queueWebPowerAdjustment(unsigned person,unsigned program,unsigned base,int adjustment) {
    if (!webPowerReady() || latest.person!=person || latest.program!=program ||
        (adjustment!=5 && adjustment!=-5 && adjustment!=15 && adjustment!=-15)) return false;
    const int measured=fitnessAdjustmentBase();
    if (measured<0 || unsigned(measured)!=base) return false;
    return queueWebPower(person,program,measured+adjustment,measured);
}
bool fitnessTarget(unsigned person,int stage,int adjustment) {
    // Presets are for manual training only. Relative actions use the shared
    // path independently of whether a personal Fitness+ profile is configured.
    if (stage==-1) {
        const int base=fitnessAdjustmentBase();
        return base>=0 && queueWebPowerAdjustment(person,latest.program,unsigned(base),adjustment);
    }
    loadFitnessProfiles();
    if (!fitnessReady() || latest.person!=person || stage<0 || stage>=4 || adjustment!=0 ||
        !daum::validFitnessProfile(fitnessProfiles[person])) return false;
    return queueWebPower(person,0,fitnessProfiles[person].watts[stage],-1);
}
WebFitnessStatus webFitnessStatus() {
    loadFitnessProfiles();
    const bool fresh=freshRunData();
    const int person=fresh && latest.person<=daum::maxPerson ? latest.person : -1;
    const bool busy=pending==Request::Control || fitnessQueued>=0;
    // Report the accepted Watt command across both queueing and RS232 transport.
    const int requested=fitnessQueued>=0 && fitnessPerson==person && fitnessProgram==latest.program ? fitnessQueued :
        pending==Request::Control && job.wire[0]==0x51 ? job.cmd.power : -1;
    return {fitnessReady() && !busy && person>=0 &&
                daum::validFitnessProfile(fitnessProfiles[person]),
            busy,
            person>=0 && canWriteSettings(),person,
            fresh && latest.valid(InvalidPower) ? int(latest.measuredWatts()) : -1,
            fresh && latest.valid(InvalidRpm) ? int(latest.measuredRpm()) : -1,
            fresh && latest.valid(InvalidPulse) && latest.pulse ? int(latest.pulse) : -1,
            fresh && latest.program==0 && fitnessProgram==0 && latest.person==fitnessPerson ? fitnessConfirmed : -1,requested,
            webPowerMaximum(),webPowerReady() && !busy ?
                fitnessAdjustmentBase() : -1,fitnessMessage};
}
// The persisted profile is a default only; 0x74 cannot read back temporary limits.
int fitnessDefaultWatts() {
    if (!freshRunData() || latest.person<1 || latest.person>daum::maxPerson ||
        webPersonDataId()!=latest.person || webPersonDataMask()!=63) return -1;
    const unsigned units=webPersonData()[15];
    return daum::validProfilePowerUnits(units) ? int(units)*daum::powerStepW : -1;
}
int fitnessDefaultPulse() {
    if (fitnessDefaultWatts()<0) return -1;
    const unsigned pulse=webPersonData()[16];
    return pulse==0 || (pulse>=daum::minPulseLimit && pulse<=daum::maxPulseBpm) ? int(pulse) : -1;
}
void fitnessReadDefaults() {
    static uint32_t lastAttempt=0;
    static uint8_t lastPerson=255;
    if (fitnessStartBusy() || personTestBusy() || !freshRunData() || latest.person<1 ||
        latest.person>daum::maxPerson || !daum::stationary(latest)) return;
    const bool needRead=webPersonDataMask()!=63 || webPersonDataId()!=latest.person;
    const bool learn=personTestCaptureAvailable() && (needRead || !personTestSnapshotValid(latest.person));
    if (!needRead && !learn) return;
    if (lastPerson==latest.person && uint32_t(millis()-lastAttempt)<(needRead ? 5000u : 60000u)) return;
    if (learn ? capturePersonTest(latest.person) : requestDaumPersonData()) {
        lastAttempt=millis(); lastPerson=latest.person;
    }
}
const char* fitnessStartReason() {
    if (fitnessStartBusy()) return "Trainingsstart läuft.";
    if (!freshRunData() || !writeCapable()) return "Keine aktuellen schreibfähigen Cockpit-Daten.";
    if (latest.person<1 || latest.person>daum::maxPerson) return "Person 1–4 am Cockpit wählen.";
    if (!daum::stationary(latest)) return "Bitte aufhören zu treten.";
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending || recovering ||
        !wifiEnabled || WiFi.status()!=WL_CONNECTED || nativeSlopeBlocked)
        return "Dongle derzeit nicht bereit.";
    if (!canWriteSettings() || pending==Request::Program || pending==Request::Control)
        return "Cockpit-Abfrage läuft, bitte kurz warten.";
    if (fitnessDefaultWatts()<0 || fitnessDefaultPulse()<0)
        return "Dauerhafte Personenlimits werden gelesen oder sind ungültig.";
    loadFitnessProfiles();
    if (!daum::validFitnessProfile(fitnessProfiles[latest.person])) return "Leistungsstufen zuerst speichern.";
    return "";
}
const char* fitnessStartResult() { return latest.person==fitnessStartPerson ? fitnessStartState : ""; }
bool fitnessStartTraining(unsigned person,unsigned watts,unsigned pulse) {
    if (*fitnessStartReason() || latest.person!=person ||
        (watts!=0 && !daum::validPowerTarget(int(watts))) ||
        (pulse!=0 && (pulse<daum::minPulseLimit || pulse>daum::maxPulseBpm))) return false;
    if (latest.program!=0 && !queueProgram(0)) return false;
    fitnessStartPerson=uint8_t(person);
    fitnessStartWatts=watts; fitnessStartPulse=pulse;
    fitnessStartAcked=fitnessStartVerified=false; fitnessStartAt=millis();
    fitnessStartPhase=FitnessStartPhase::Program;
    fitnessStartState="Manuelles Programm wird bestätigt, danach Limits übertragen.";
    return true;
}
void finishFitnessStart(const char* message) {
    fitnessStartPhase=FitnessStartPhase::Idle;
    fitnessStartState=message;
}
void serviceFitnessStart() {
    if (!fitnessStartBusy()) return;
    // Allow the transport to finish/abort its own outstanding transaction.
    if (fitnessStartPhase==FitnessStartPhase::Profile && profileTx.busy()) return;
    const bool valid=freshRunData() && writeCapable() && latest.person==fitnessStartPerson &&
        daum::stationary(latest) && !otaUpdating && !webUpdatePrepared() &&
        !dongleRestartPending && wifiEnabled && WiFi.status()==WL_CONNECTED &&
        !nativeSlopeBlocked && uint32_t(millis()-fitnessStartAt)<=15000;
    if (!valid) {
        if (fitnessStartPhase==FitnessStartPhase::Program && queuedProgram==0) queuedProgram=-1;
        finishFitnessStart("Trainingsstart abgebrochen. Person, Stillstand und Cockpit prüfen.");
        return;
    }
    if (fitnessStartPhase==FitnessStartPhase::Program) {
        if (queuedProgram>=0 || requestedProgram>=0 || pending==Request::Program) return;
        if (latest.program!=0 || recovering) {
            finishFitnessStart("Programm 0 nicht bestätigt. Keine Limits gesendet."); return;
        }
        if (pending!=Request::None || diagnosticBusy || settingBusy()) return;
        if (!profileTx.beginLimits(fitnessStartPerson,0,fitnessStartWatts,fitnessStartPulse)) {
            finishFitnessStart("Limits ungültig. Keine Übertragung."); return;
        }
        profileTraceStart(); profileTraceEvent("Fitness+: temporäre Limits mit frischem Profil");
        settingCount=1; settingIndex=0;
        fitnessStartPhase=FitnessStartPhase::Profile;
        fitnessStartState=profileWriteState="Cockpit-Limits werden übertragen.";
        return;
    }
    if (!fitnessStartAcked || latest.program!=0 || recovering) {
        finishFitnessStart("Limits nicht bestätigt. Cockpit prüfen, Training erneut starten."); return;
    }
    if (!fitnessStartVerified) return;
    finishFitnessStart("Limits quittiert. Wirkung am Cockpit prüfen.");
    clearFitness("Training bereit. Intensität wählen.");
    trainingHistory.startNew(latest.person,latest.elapsedSeconds);
    fitnessStartState="Training bereit. Limits quittiert, Verlauf zurückgesetzt.";
    fitnessMessage="Training bereit. Intensität wählen.";
}
int webLastCardioPowerAck() {
    return freshRunData() && latest.program==47 && fitnessProgram==47 && latest.person==fitnessPerson ? fitnessConfirmed : -1;
}
void serviceFitness() {
    serviceFitnessStart();
    if (!freshRunData() || !daum::webPowerProgram(latest.program) || (fitnessPerson>=0 && (latest.person!=fitnessPerson || latest.program!=fitnessProgram))) {
        if (fitnessPerson>=0) clearFitness("Cockpit-Zustand geändert. Last am Cockpit prüfen.");
        return;
    }
    if (fitnessQueued<0) return;
    if (!webPowerReady()) {
        fitnessQueued=fitnessQueuedBase=-1;
        fitnessMessage="Wattanforderung abgebrochen. Cockpit prüfen.";
        return;
    }
    if (!serialReady()) return;
    if (!daum::validPowerTarget(fitnessQueued,webPowerMaximum())) {
        fitnessQueued=fitnessQueuedBase=-1;
        fitnessMessage="Wattwert außerhalb des gültigen Bereichs.";
        return;
    }
    if (fitnessQueuedBase>=0 && fitnessAdjustmentBase()!=fitnessQueuedBase) {
        fitnessQueued=fitnessQueuedBase=-1;
        fitnessMessage="Leistung inzwischen geändert. Bitte erneut wählen.";
        return;
    }
    job={}; job.fitnessWeb=true; job.op=0x05; job.cmd.power=fitnessQueued;
    job.wire[0]=0x51; job.wire[1]=address;
    job.wire[2]=uint8_t(fitnessQueued/daum::powerStepW); job.size=3;
    fitnessQueued=fitnessQueuedBase=-1;
    sendControlJob();
}
