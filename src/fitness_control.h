#pragma once
// All state changes run on the same loop as FTMS, HTTP and the serial bus.
bool fitnessReady() {
    return !otaUpdating && !webUpdatePrepared() && wifiEnabled && WiFi.status()==WL_CONNECTED && controlToken.length() && ftmsAllowed &&
        writeCapable() && freshRunData() && latest.program==0 &&
        latest.person<=daum::maxPerson && !nativeSlopeBlocked &&
        !diagnosticBusy && !settingBusy() && queuedProgram<0 &&
        requestedProgram<0 && pending!=Request::Program && !recovering;
}
// This shortcut must not take control away from another app or send a start command.
bool fitnessCanSelectManualProgram() {
    return !otaUpdating && !webUpdatePrepared() && !recovering && !simulation && owner<0 &&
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
bool fitnessAcquire(const String& tab) {
    loadFitnessProfiles();
    if (!fitnessReady() || owner>=0 || pending==Request::Control ||
        !daum::validFitnessProfile(fitnessProfiles[latest.person])) return false;
    owner=kFitnessOwner;
    fitnessTab=tab; fitnessPerson=latest.person; fitnessSeen=millis();
    fitnessConfirmed=-1; fitnessQueued=-1;
    fitnessMessage="Aktiv. Intensität wählen.";
    simulation=false; lastSimPower=-1;
    return true;
}
bool fitnessRelease(const String& tab) {
    if (!fitnessOwns(tab)) return false;
    releaseControl();
    return true;
}
bool fitnessTarget(const String& tab,int stage,int adjustment) {
    if (!fitnessOwns(tab) || !fitnessReady() || latest.person!=fitnessPerson ||
        daum::fitnessLeaseExpired(millis(),fitnessSeen) ||
        pending==Request::Control || fitnessQueued>=0) return false;
    const int watts=stage>=0 && stage<4 ? fitnessProfiles[fitnessPerson].watts[stage] :
        fitnessConfirmed>=0 && (adjustment==5 || adjustment==-5) ? fitnessConfirmed+adjustment : -1;
    if (!daum::validPowerTarget(watts,trainingProfile.effectiveMaxPower())) return false;
    fitnessQueued=watts;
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
            owns ? fitnessConfirmed : -1,requested,
            trainingProfile.effectiveMaxPower(),fitnessMessage};
}
void serviceFitness() {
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
    if (!daum::validPowerTarget(fitnessQueued,trainingProfile.effectiveMaxPower())) {
        releaseControl("Wattwert außerhalb des gültigen Bereichs.");
        return;
    }
    job={}; job.fitnessWeb=true; job.op=0x05; job.cmd.power=fitnessQueued;
    job.wire[0]=0x51; job.wire[1]=address;
    job.wire[2]=uint8_t(fitnessQueued/daum::powerStepW); job.size=3;
    fitnessQueued=-1;
    sendControlJob();
}
