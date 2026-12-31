#pragma once
// Configuration forms and their validated actions. Included by wifi_portal.h.
void appendDeviceSettings(String& page, const String& tokenField) {
    loadProfiles();
    page+=F("<style>"
        ".compactRow{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}"
        ".compactRow button{width:auto}.editDialog{width:min(92vw,480px);max-height:85vh;overflow:auto;box-sizing:border-box;border:1px solid #cbd5e1;border-radius:16px;padding:20px}"
        ".editDialog::backdrop{background:#15263d70}.editDialog input,.editDialog select{box-sizing:border-box;max-width:100%}"
        ".editDialog label{display:block;margin:.6rem 0}.editDialog button{margin:0;max-width:100%;white-space:normal}"
        "#clockDialog{width:calc(100% - 24px);max-width:480px;max-height:85vh;background:var(--card);color:var(--ink);border-color:var(--line)}"
        "#clockDialog form,#clockDialog label{min-width:0;width:100%}#clockDialog label.check{display:flex}"
        "#clockDialog input[type=date],#clockDialog input[type=time]{display:block;width:100%;min-width:0;max-width:100%;margin:4px 0 0;-webkit-appearance:none;appearance:none}"
        "#clockDialog input::-webkit-date-and-time-value{min-width:0;text-align:left}"
        "#clockDialog .clockActions{display:flex;flex-wrap:wrap;gap:8px;margin-top:16px}"
        "#clockDialog .clockActions button{flex:1 1 auto}"
        "#clockDialog details{margin-top:16px;border-top:1px solid var(--line)}"
        "#clockDialog details button{margin-top:8px}"
        "</style>");
    page+=F("<h2 class='section'>Personen und Cockpit</h2><section class='card'>"
            "<div class='compactRow'><div><strong id='activePerson'>Person wird gelesen</strong>"
            "<p class='hint' id='personReadState' role='status'>Warte auf Cockpit.</p></div>"
            "<button type='button' class='secondary' id='readPerson'>Neu lesen</button></div>"
            "<form id='readPersonForm' hidden>");
    page+=tokenField;
    page+=F("</form><details><summary>Personendaten vom Cockpit</summary><div class='metrics' id='personDetails'></div>"
            "<p class='hint'>Personendaten am Cockpit ändern. Temporäre Watt- und Pulsgrenzen befinden sich unter Training und Fitness+.</p>"
            "<button type='button' class='secondary' data-help='profile'>Feldbeschreibungen</button>"
            "<details><summary>Letztes Training und Gesamtwerte</summary><p class='hint' id='personUnitState'></p><div class='metrics' id='personHistory'></div></details>"
            "<details><summary>Technische Rohdaten</summary><div class='metrics' id='personTechnical'></div><pre id='personBytes'>—</pre></details>"
            "</details><details class='settings'><summary>Personennamen verwalten</summary>"
            "<p class='hint'>Andere Personen am Cockpit auswählen. Die Namen bleiben lokal.</p>");
    for (unsigned slot=1;slot<=4;++slot) {
        const String label=personNames[slot-1].length() ? htmlEscape(personNames[slot-1]) : "Person "+String(slot);
        page+="<form method='post' action='/control/action'>"+tokenField;
        page+="<input type='hidden' name='slot' value='"+String(slot)+"'>";
        page+="<label><span data-person-label='"+String(slot)+"'>"+label+"</span> · Platz "+String(slot)+"<input name='name' maxlength='32' value='"+htmlEscape(personNames[slot-1])+"' placeholder='Person "+String(slot)+"'></label>";
        page+=F("<button class='secondary' name='action' value='profile-name'>Namen speichern</button></form>");
    }
    page+=F("</details></section>");
    page+=F("<section class='card compactRow settings'>"
        "<div><div class='label'>Cockpit-Uhr</div><strong id='cockpitClock'>—</strong><p class='hint' id='cockpitDate'>Datum wird gelesen</p></div>"
        "<button type='button' class='secondary' id='editClock' aria-label='Cockpit-Uhr stellen'>✎ Uhr stellen</button></section>"
        "<dialog class='editDialog' id='clockDialog' aria-labelledby='clockTitle'><h2 id='clockTitle'>Cockpit-Uhr stellen</h2>"
        "<p class='muted'>Nur im Stillstand möglich.</p>"
        "<form method='post' action='/control/action' id='clockForm'>");
    page+=tokenField;
    page+=F("<label>Datum<input type='date' id='clockDate' name='date' min='2001-01-01' max='2099-12-31' required></label>"
            "<label>Uhrzeit<input type='time' id='clockTime' name='time' step='1' required></label>"
            "<button type='button' class='secondary' id='browserTime'>Aktuelle Gerätezeit einsetzen</button>"
            "<div class='clockActions'><button type='button' class='secondary' data-close>Abbrechen</button>"
            "<button name='action' value='clock'>Cockpit-Uhr stellen</button></div>"
            "<details><summary>Internetzeit verwenden</summary>"
            "<p class='hint'>Alternativ die Internetzeit in der eingestellten Zeitzone direkt ans Cockpit übertragen.</p>"
            "<button name='action' value='clock-ntp' class='secondary' formnovalidate id='clockNtp' disabled>Internetzeit übertragen</button></details>"
            "</form><details><summary>Automatische Synchronisierung</summary>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label class='check'><input type='checkbox' name='autoClock' value='1'");
    if (autoClockEnabled()) page+=F(" checked");
    page+=F(">Cockpit-Uhr beim Dongle-Start synchronisieren</label>"
            "<label>Zeitzone<select name='clockZone'>");
    for (unsigned i=0;i<daum::clockZoneCount;++i) {
        page+="<option value='"+String(i)+"'";
        if (clockZone()==i) page+=F(" selected");
        page+=">"+String(daum::clockZones[i].label)+"</option>";
    }
    page+=F("</select></label><p class='hint'>Einmalig beim Start, mit gültiger Internetzeit und nur im Stillstand. Änderungen gelten ab dem nächsten Start für die Automatik.</p>"
            "<button name='action' value='clock-settings' class='secondary'>Einstellungen speichern</button></form></details>"
            "</dialog><p class='hint' id='clockSyncState' role='status'></p>"
            "<p class='card' id='clockBatteryWarning' role='status' hidden><strong>Cockpit-Uhr auffällig</strong><br>"
            "Beim Start war Datum oder Uhrzeit deutlich falsch. Zeitzone prüfen. Falls die Uhr nach Ausschalten erneut falsch ist, die Stützbatterie des Cockpits prüfen bzw. ersetzen.</p>"
            "<p class='hint' id='settingState' role='status'></p>");

}
bool parseClockFields(unsigned& year,unsigned& month,unsigned& day,
                      unsigned& hour,unsigned& minute,unsigned& second) {
    const String d=portalWeb.arg("date"), t=portalWeb.arg("time");
    if (d.length()!=10 || (t.length()!=5 && t.length()!=8) ||
        d[4]!='-' || d[7]!='-' || t[2]!=':' || (t.length()==8 && t[5]!=':')) return false;
    for (size_t i=0;i<d.length();++i)
        if (i!=4 && i!=7 && (d[i]<'0' || d[i]>'9')) return false;
    for (size_t i=0;i<t.length();++i)
        if (i!=2 && i!=5 && (t[i]<'0' || t[i]>'9')) return false;
    year=d.substring(0,4).toInt(); month=d.substring(5,7).toInt(); day=d.substring(8,10).toInt();
    hour=t.substring(0,2).toInt(); minute=t.substring(3,5).toInt();
    second=t.length()==8 ? t.substring(6,8).toInt() : 0;
    return daum::validDate(year,month,day) && daum::validTime(hour,minute,second);
}
const char* profileActionError="";
bool rejectProfile(const char* reason) {
    profileActionError=reason;
    profileTraceEvent(reason);
    profileWriteState=reason;
    return false;
}
bool settingsAction(const String& action) {
    if (action=="native-unlock") {
        return portalWeb.arg("confirm")=="yes" && acknowledgeNativeReset(false);
    }
    if (action=="native-reset") {
        return portalWeb.arg("confirm")=="yes" && acknowledgeNativeReset(true);
    }
    if (action=="native-slope") {
        float grade=0;
        return portalWeb.arg("confirm")=="yes" && portalWeb.hasArg("grade") &&
            daum::parseNativeGrade(portalWeb.arg("grade").c_str(),grade) && queueNativeSlope(grade);
    }
    if (action=="native-bike") {
        unsigned type=0;
        return portalWeb.arg("confirm")=="yes" && parseUnsignedArg("bikeType",type,1) &&
            queueNativeBikeType(type);
    }
    if (action=="gear") {
        unsigned gear=0;
        return parseUnsignedArg("gear",gear,daum::maxGear) && queueGear(gear);
    }
    if (action=="clock") {
        unsigned y,m,d,h,mi,s;
        return parseClockFields(y,m,d,h,mi,s) && queueClock(y,m,d,h,mi,s);
    }
    if (action=="clock-ntp") {
        daum::CivilClock c{};
        return internetClock(c) && queueClock(c.year,c.month,c.day,c.hour,c.minute,c.second);
    }
    if (action=="clock-settings") {
        unsigned zone=0;
        return parseUnsignedArg("clockZone",zone,daum::clockZoneCount-1) &&
            saveClockSettings(zone,portalWeb.arg("autoClock")=="1");
    }
    unsigned slot;
    const bool wattOnly=action=="training-limits" && portalWeb.arg("wattOnly")=="1";
    if (action=="training-limits") {
        if (webProfileBusy()) { profileActionError="Limitübertragung läuft bereits."; return false; }
        profileTraceStart();
        profileTraceEvent("HTTP: Trainingslimits angefordert");
    }
    if (!parseUnsignedArg("slot",slot,4) || slot<1)
        return action=="training-limits" ? rejectProfile("Ungültige Personennummer.") : false;
    if (action=="profile-name") return portalWeb.hasArg("name") && savePersonName(slot,portalWeb.arg("name"));
    if (action=="training-pulse" || action=="training-limits") {
        const auto live=webLiveStatus();
        unsigned program=0;
        if (!live.fresh || live.run.person!=slot || !parseUnsignedArg("activeProgram",program,255) ||
            live.run.program!=program || !(wattOnly ? canSetWattLimit() : canSetPersonControl()))
            return action=="training-limits" ? rejectProfile("Person, Programm oder Cockpit-Zustand geändert.") : false;
        if (action=="training-pulse") {
            unsigned pulse=0;
            return parseUnsignedArg("pulse",pulse,daum::maxPulseBpm) && queuePersonPulse(slot,pulse);
        }
    }
    if (action=="training-limits") {
        unsigned watts=0,pulse=0;
        if (wattOnly) {
            if (portalWeb.hasArg("pulse") || !parseUnsignedArg("watts",watts,daum::maxPowerW) ||
                (watts!=0 && !daum::validPowerTarget(int(watts))) || !queueTrainingWattLimit(slot,watts))
                return rejectProfile("Wattgrenze nicht übertragen. Cockpit-Zustand und Wert prüfen.");
            profileActionError="";
            return true;
        }
        if (!parseUnsignedArg("watts",watts,daum::maxPowerW) ||
            !parseUnsignedArg("pulse",pulse,daum::maxPulseBpm) ||
            (watts!=0 && !daum::validPowerTarget(int(watts))) ||
            (pulse!=0 && pulse<daum::minPulseLimit))
            return rejectProfile("Ungültige Limits. Watt: 0 oder 25–800 in 5-W-Schritten. Puls: 0 oder 80–199.");
        const char* reason=profileWriteBlockReason();
        if (*reason) return rejectProfile(reason);
        if (!queueTrainingLimits(slot,watts,pulse))
            return rejectProfile("Trainingslimits konnten nicht vorgemerkt werden.");
        profileActionError="";
        return true;
    }
    return false;
}

