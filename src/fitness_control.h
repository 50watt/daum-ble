#pragma once
// All state changes run on the same loop as FTMS, HTTP and the serial bus.
bool fitnessReady() {
    return !fitnessStartBusy() && !otaUpdating && !webUpdatePrepared() && !dongleRestartPending && wifiEnabled && WiFi.status()==WL_CONNECTED && controlToken.length() &&
        writeCapable() && freshRunData() && latest.program==0 &&
        latest.person<=daum::maxPerson && !nativeSlopeBlocked &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 &&
        requestedProgram<0 && pending!=Request::Program && !recovering;
}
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
        data.program!=0 || !data.pedalling || !data.rpm ||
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
        (fitnessConfirmed>=0 && measured!=fitnessConfirmed)) return -1;
    return measured;
}
bool fitnessTarget(unsigned person,int stage,int adjustment) {
    loadFitnessProfiles();
    if (!fitnessReady() || latest.person!=person || !daum::validFitnessProfile(fitnessProfiles[person]) ||
        pending==Request::Control || fitnessQueued>=0) return false;
    const bool relative=stage==-1 && (adjustment==5 || adjustment==-5 || adjustment==15 || adjustment==-15);
    const int base=relative ? fitnessAdjustmentBase() : -1;
    const int watts=stage>=0 && stage<4 && adjustment==0 ? fitnessProfiles[person].watts[stage] :
        relative && base>=0 ? base+adjustment : -1;
    if (!daum::validPowerTarget(watts,effectiveTrainingMaxPower())) return false;
    fitnessQueued=watts;
    fitnessQueuedBase=base;
    fitnessPerson=latest.person;
    fitnessMessage="Warte auf Watt-Quittierung";
    return true;
}
WebFitnessStatus webFitnessStatus() {
    loadFitnessProfiles();
    const bool fresh=freshRunData();
    const int person=fresh && latest.person<=daum::maxPerson ? latest.person : -1;
    const bool busy=pending==Request::Control || fitnessQueued>=0;
    // Report the accepted Watt command across both queueing and RS232 transport.
    const int requested=fitnessQueued>=0 ? fitnessQueued :
        pending==Request::Control && job.wire[0]==0x51 ? job.cmd.power : -1;
    return {fitnessReady() && !busy && person>=0 &&
                daum::validFitnessProfile(fitnessProfiles[person]),
            busy,
            person>=0 && canWriteSettings(),person,
            fresh && latest.valid(InvalidPower) ? int(latest.measuredWatts()) : -1,
            fresh && latest.valid(InvalidRpm) ? int(latest.measuredRpm()) : -1,
            fresh && latest.valid(InvalidPulse) && latest.pulse ? int(latest.pulse) : -1,
            fresh && latest.program==0 && latest.person==fitnessPerson ? fitnessConfirmed : -1,requested,
            effectiveTrainingMaxPower(),fitnessReady() && !busy ?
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
    if (fitnessStartBusy() || !freshRunData() || latest.person<1 || latest.person>daum::maxPerson ||
        !daum::stationary(latest) || (webPersonDataMask()==63 && webPersonDataId()==latest.person))
        return;
    if (lastPerson==latest.person && uint32_t(millis()-lastAttempt)<5000) return;
    if (requestDaumPersonData()) { lastAttempt=millis(); lastPerson=latest.person; }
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
void serviceFitness() {
    serviceFitnessStart();
    if (!freshRunData() || latest.program!=0 || (fitnessPerson>=0 && latest.person!=fitnessPerson)) {
        if (fitnessPerson>=0) clearFitness("Cockpit-Zustand geändert. Last am Cockpit prüfen.");
        return;
    }
    if (fitnessQueued<0) return;
    if (!fitnessReady()) {
        fitnessQueued=fitnessQueuedBase=-1;
        fitnessMessage="Wattanforderung abgebrochen. Cockpit prüfen.";
        return;
    }
    if (!serialReady()) return;
    if (!daum::validPowerTarget(fitnessQueued,effectiveTrainingMaxPower())) {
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
