#pragma once
// All state changes run on the same loop as FTMS, HTTP and the serial bus.
bool fitnessReady() {
    return !fitnessStartBusy() && !otaUpdating && !webUpdatePrepared() && wifiEnabled && WiFi.status()==WL_CONNECTED && controlToken.length() && ftmsAllowed &&
        writeCapable() && freshRunData() && latest.program==0 &&
        latest.person<=daum::maxPerson && !nativeSlopeBlocked &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 &&
        requestedProgram<0 && pending!=Request::Program && !recovering;
}
// This shortcut must not take control away from another app or send a start command.
bool fitnessCanSelectManualProgram() {
    return !fitnessStartBusy() && !otaUpdating && !webUpdatePrepared() && !recovering && !simulation && owner<0 &&
        writeCapable() && freshRunData() && latest.program!=0 && daum::stationary(latest) &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 && requestedProgram<0 &&
        pending!=Request::Program && pending!=Request::Control && fitnessQueued<0;
}
bool fitnessSelectManualProgram() {
    return fitnessCanSelectManualProgram() && queueProgram(0);
}
bool fitnessOwns(const String& tab) {
    return webFitnessActive() && fitnessTab==tab;
}
void fitnessHeartbeat(const String& tab) {
    if (fitnessOwns(tab) && !daum::fitnessLeaseExpired(millis(),fitnessSeen)) fitnessSeen=millis();
}
bool fitnessAcquire(const String& tab,const String& resumeKey) {
    loadFitnessProfiles();
    if (!fitnessReady() || owner>=0 || pending==Request::Control ||
        !daum::validFitnessProfile(fitnessProfiles[latest.person])) return false;
    owner=kFitnessOwner;
    fitnessTab=tab; fitnessResumeKey=resumeKey; fitnessPerson=latest.person; fitnessSeen=millis();
    fitnessConfirmed=-1; fitnessQueued=-1; fitnessQueuedBase=-1; fitnessMismatchSamples=0;
    fitnessMessage="Aktiv. Intensität wählen.";
    simulation=false; lastSimPower=-1;
    return true;
}
// An authenticated reload may rotate its document ID using the same browser
// session key. The previous document then loses all write permission. Never
// acquire idle or FTMS-owned control, replay commands or reset the chart here.
bool fitnessResume(const String& tab,const String& resumeKey) {
    if (!resumeKey.length()) return false;
    if (webFitnessActive() && resumeKey==fitnessResumeKey && fitnessReady() &&
        latest.person==fitnessPerson && !daum::fitnessLeaseExpired(millis(),fitnessSeen)) {
        fitnessTab=tab; fitnessSeen=millis();
        return true;
    }
    if (fitnessStartBusy() && owner<0 && resumeKey==fitnessStartResumeKey &&
        uint32_t(millis()-fitnessStartAt)<=15000) {
        fitnessStartTab=tab;
        return true;
    }
    return false;
}
bool fitnessRelease(const String& tab) {
    if (!fitnessOwns(tab)) return false;
    releaseControl();
    return true;
}
// Run data has a single Watt field, not a separately verified cockpit setpoint.
// A sustained difference invalidates the active web reference, never sends a command.
void observeFitnessPower(const DaumRunData& data) {
    if (!webFitnessActive() || fitnessConfirmed<0 || data.person!=fitnessPerson ||
        data.program!=0 || !data.pedalling || !data.rpm ||
        !data.controlMeasurementsValid() || data.measuredWatts()==unsigned(fitnessConfirmed)) {
        fitnessMismatchSamples=0; return;
    }
    if (++fitnessMismatchSamples>=3) {
        fitnessConfirmed=-1; fitnessMismatchSamples=0;
        fitnessMessage="Leistung weicht vom Web-Soll ab. Cockpit prüfen.";
    }
}
// Only use a fresh, valid moving measurement for relative actions. When the
// last Web acknowledgement disagrees, wait for the discrepancy to settle.
int fitnessAdjustmentBase() {
    if (!freshRunData() || !latest.pedalling || !latest.rpm ||
        !latest.controlMeasurementsValid()) return -1;
    const int measured=int(latest.measuredWatts());
    if (!daum::validPowerTarget(measured) ||
        (fitnessConfirmed>=0 && measured!=fitnessConfirmed)) return -1;
    return measured;
}
bool fitnessTarget(const String& tab,int stage,int adjustment) {
    if (!fitnessOwns(tab) || !fitnessReady() || latest.person!=fitnessPerson ||
        daum::fitnessLeaseExpired(millis(),fitnessSeen) ||
        pending==Request::Control || fitnessQueued>=0) return false;
    const bool relative=stage==-1 && (adjustment==5 || adjustment==-5 || adjustment==15 || adjustment==-15);
    const int base=relative ? fitnessAdjustmentBase() : -1;
    const int watts=stage>=0 && stage<4 && adjustment==0 ? fitnessProfiles[fitnessPerson].watts[stage] :
        relative && base>=0 ? base+adjustment : -1;
    if (!daum::validPowerTarget(watts,effectiveTrainingMaxPower())) return false;
    fitnessQueued=watts;
    fitnessQueuedBase=base;
    fitnessSeen=millis();
    fitnessMessage="Warte auf Watt-Quittierung";
    return true;
}
WebFitnessStatus webFitnessStatus(const String& tab) {
    loadFitnessProfiles();
    const bool fresh=freshRunData();
    const int person=fresh && latest.person<=daum::maxPerson ? latest.person : -1;
    const bool busy=pending==Request::Control || fitnessQueued>=0;
    const bool owns=fitnessOwns(tab);
    // Report the accepted Watt command across both queueing and RS232 transport.
    const int requested=owns ? (fitnessQueued>=0 ? fitnessQueued :
        pending==Request::Control && job.fitnessWeb ? job.cmd.power : -1) : -1;
    return {fitnessReady() && owner<0 && !busy && person>=0 &&
                daum::validFitnessProfile(fitnessProfiles[person]),
            owns,owner>=0,busy,
            person>=0 && canWriteSettings(),person,
            fresh && latest.valid(InvalidPower) ? int(latest.measuredWatts()) : -1,
            fresh && latest.valid(InvalidRpm) ? int(latest.measuredRpm()) : -1,
            fresh && latest.valid(InvalidPulse) && latest.pulse ? int(latest.pulse) : -1,
            owns ? fitnessConfirmed : -1,requested,
            effectiveTrainingMaxPower(),owns && fitnessReady() && latest.person==fitnessPerson && !busy ?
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
        owner>=0 || !daum::stationary(latest) || (webPersonDataMask()==63 && webPersonDataId()==latest.person))
        return;
    if (lastPerson==latest.person && uint32_t(millis()-lastAttempt)<5000) return;
    if (requestDaumPersonData()) { lastAttempt=millis(); lastPerson=latest.person; }
}
const char* fitnessStartReason() {
    if (fitnessStartBusy()) return "Trainingsstart läuft.";
    if (!freshRunData() || !writeCapable()) return "Keine aktuellen schreibfähigen Cockpit-Daten.";
    if (latest.person<1 || latest.person>daum::maxPerson) return "Person 1–4 am Cockpit wählen.";
    if (!daum::stationary(latest)) return "Bitte aufhören zu treten.";
    if (owner>=0) return "Bestehende Steuerung zuerst freigeben.";
    if (otaUpdating || webUpdatePrepared() || dongleRestartPending || recovering ||
        !wifiEnabled || WiFi.status()!=WL_CONNECTED || !ftmsAllowed || nativeSlopeBlocked)
        return "Dongle oder FTMS derzeit nicht bereit.";
    if (!canWriteSettings() || pending==Request::Program || pending==Request::Control)
        return "Cockpit-Abfrage läuft, bitte kurz warten.";
    if (fitnessDefaultWatts()<0 || fitnessDefaultPulse()<0)
        return "Dauerhafte Personenlimits werden gelesen oder sind ungültig.";
    loadFitnessProfiles();
    if (!daum::validFitnessProfile(fitnessProfiles[latest.person])) return "Leistungsstufen zuerst speichern.";
    return "";
}
const char* fitnessStartResult() { return latest.person==fitnessStartPerson ? fitnessStartState : ""; }
bool fitnessStartTraining(const String& tab,const String& resumeKey,unsigned person,unsigned watts,unsigned pulse) {
    if (*fitnessStartReason() || latest.person!=person ||
        (watts!=0 && !daum::validPowerTarget(int(watts))) ||
        (pulse!=0 && (pulse<daum::minPulseLimit || pulse>daum::maxPulseBpm))) return false;
    if (latest.program!=0 && !queueProgram(0)) return false;
    fitnessStartTab=tab; fitnessStartResumeKey=resumeKey; fitnessStartPerson=uint8_t(person);
    fitnessStartWatts=watts; fitnessStartPulse=pulse;
    fitnessStartAcked=fitnessStartVerified=false; fitnessStartAt=millis();
    fitnessStartPhase=FitnessStartPhase::Program;
    fitnessStartState="Manuelles Programm wird bestätigt, danach Limits übertragen.";
    return true;
}
void finishFitnessStart(const char* message) {
    fitnessStartPhase=FitnessStartPhase::Idle;
    fitnessStartTab=""; fitnessStartResumeKey=""; fitnessStartState=message;
}
void serviceFitnessStart() {
    if (!fitnessStartBusy()) return;
    // Allow the transport to finish/abort its own outstanding transaction.
    if (fitnessStartPhase==FitnessStartPhase::Profile && profileTx.busy()) return;
    const bool valid=freshRunData() && writeCapable() && latest.person==fitnessStartPerson &&
        daum::stationary(latest) && owner<0 && !otaUpdating && !webUpdatePrepared() &&
        !dongleRestartPending && wifiEnabled && WiFi.status()==WL_CONNECTED &&
        ftmsAllowed && !nativeSlopeBlocked && uint32_t(millis()-fitnessStartAt)<=15000;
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
    const String tab=fitnessStartTab, resumeKey=fitnessStartResumeKey;
    finishFitnessStart("Limits quittiert. Wirkung am Cockpit prüfen.");
    if (!fitnessAcquire(tab,resumeKey)) {
        fitnessStartState="Limits quittiert, Steuerung nicht übernommen. Cockpit prüfen."; return;
    }
    trainingHistory.startNew(latest.person,latest.elapsedSeconds);
    fitnessStartState="Training bereit. Limits quittiert, Verlauf zurückgesetzt.";
    fitnessMessage="Training bereit. Intensität wählen.";
}
void serviceFitness() {
    serviceFitnessStart();
    if (!webFitnessActive()) return;
    if (!fitnessReady() || latest.person!=fitnessPerson) {
        releaseControl("Steuerung unterbrochen. Last am Cockpit prüfen.");
        return;
    }
    if (daum::fitnessLeaseExpired(millis(),fitnessSeen)) {
        releaseControl("Nach 30 Minuten ohne Browserkontakt freigegeben. Last am Cockpit unverändert.");
        return;
    }
    if (fitnessQueued<0 || !serialReady()) return;
    if (!daum::validPowerTarget(fitnessQueued,effectiveTrainingMaxPower())) {
        releaseControl("Wattwert außerhalb des gültigen Bereichs.");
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
