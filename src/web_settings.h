#pragma once
// Configuration forms and their validated actions. Included by wifi_portal.h.
void appendDeviceSettings(String& page, const String& tokenField) {
    loadProfiles();
    page+=F("<style>"
        ".compactRow{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}"
        ".compactRow button{width:auto}.editDialog{width:min(92vw,480px);max-height:85vh;overflow:auto;box-sizing:border-box;border:1px solid #cbd5e1;border-radius:16px;padding:20px}"
        ".editDialog::backdrop{background:#15263d70}.editDialog input,.editDialog select{box-sizing:border-box;max-width:100%}"
        ".editDialog label{display:block;margin:.6rem 0}.editDialog button{margin:.3rem 0}"
        "</style><h2 class='section'>Cockpit-Uhr</h2><section class='card compactRow'>"
        "<div><strong id='cockpitClock'>—</strong><p class='hint' id='cockpitDate'>Datum wird gelesen</p></div>"
        "<button type='button' class='secondary' id='editClock' aria-label='Cockpit-Uhr bearbeiten'>✎ Uhr ändern</button></section>"
        "<dialog class='editDialog' id='clockDialog'><h2>Cockpit-Uhr</h2>"
        "<p class='muted'>Datum und Uhrzeit im Stillstand setzen.</p>"
        "<form method='post' action='/control/action' id='clockForm'>");
    page+=tokenField;
    page+=F("<label>Datum<input type='date' id='clockDate' name='date' min='2001-01-01' max='2099-12-31' required></label>"
            "<label>Uhrzeit<input type='time' id='clockTime' name='time' step='1' required></label>"
            "<button type='button' class='secondary' id='browserTime'>Zeit dieses Geräts einsetzen</button> "
            "<button name='action' value='clock'>An Daum übertragen</button> "
            "<button name='action' value='clock-ntp' class='secondary' formnovalidate>Dongle-Zeit übertragen</button> "
            "<button type='button' class='secondary' data-close>Schließen</button>"
            "</form></dialog><p class='hint' id='settingState' role='status'></p>");
    page+=F("<h2 class='section'>Personen</h2><section class='card'>"
            "<div class='compactRow'><div><strong id='activePerson'>Person wird gelesen</strong>"
            "<p class='hint' id='personReadState' role='status'>Warte auf Cockpit.</p></div>"
            "<div><button type='button' class='secondary' id='editActivePerson' disabled>✎ Bearbeiten</button> "
            "<button type='button' class='secondary' id='readPerson'>Neu lesen</button></div></div>"
            "<div class='metrics' id='personSummary'></div><p class='hint' id='personWriteState' role='status'></p><details><summary>Letzter Profil-Schreibversuch (RS232)</summary><pre id='profileTrace' style='white-space:pre-wrap;overflow-wrap:anywhere'>Noch kein Schreibversuch.</pre></details>"
            "<p class='hint'>Die am Cockpit gewählte Person wird angezeigt. Andere Plätze dort auswählen. Die Namen der Plätze bleiben lokal auf dem Dongle.</p>"
            "<button type='button' class='secondary' data-help='profile'>Feldbeschreibungen</button>"
            "<details class='settings'><summary>Personenplätze und Namen</summary>");
    for (unsigned slot=1;slot<=4;++slot) {
        const String label=personNames[slot-1].length() ? htmlEscape(personNames[slot-1]) : "Person "+String(slot);
        page+="<div class='compactRow'><span>"+label+" · Platz "+String(slot)+"</span><button type='button' class='secondary' data-edit-person='"+String(slot)+"'>✎ Bearbeiten</button></div>";
    }
    page+=F("</details>");
    for (unsigned slot=1;slot<=4;++slot) {
        page+="<dialog class='editDialog' id='personDialog"+String(slot)+"'><h2>Person · Platz "+String(slot)+"</h2>";
        page+="<form method='post' action='/control/action'>"+tokenField;
        page+="<input type='hidden' name='slot' value='"+String(slot)+"'>";
        page+="<label>Name auf dem Dongle<input name='name' maxlength='32' value='"+htmlEscape(personNames[slot-1])+"' placeholder='z. B. Person 1'></label>";
        page+=F("<button class='secondary' name='action' value='profile-name'>Namen speichern</button></form>");
        page+="<form class='profileForm' data-slot='"+String(slot)+"' method='post' action='/control/action'>"+tokenField;
        page+=F("<input type='hidden' name='snapshot' value=''>");
        page+="<input type='hidden' name='slot' value='"+String(slot)+"'>";
        page+=F("<button type='button' class='secondary' data-read-profile>Gelesene Werte übernehmen</button>"
                "<p class='hint' role='status' data-profile-state>Nur für die aktuell gelesene Person. Alter: 0 oder 10–99. Leistungslimit: 0 oder 25–800 W. Pulslimit: 0 oder 80–199.</p>");
        const char* labels[]={"Alter in Jahren","Geschlecht","Körpergröße in cm","Gewicht in kg",
            "Körperfett in %","Coaching-Leistungsstufe","Trainingstage pro Woche",
            "Leistungsgrenze in W","Pulsgrenze in bpm","Zeitgrenze (Daum-Wert)",
            "Distanzgrenze (Daum-Wert)","Kaloriengrenze in kcal"};
        for (unsigned i=0;i<daum::profileFields;++i) {
            page+="<label>"+String(labels[i]);
            if (i==1 || i==5) {
                page+="<select name='p"+String(i)+"' required><option value=''>Auswählen</option>";
                const char* genders[]={"Männlich","Weiblich","Unbekannt"};
                const char* levels[]={"Anfänger","Stufe 1","Stufe 2","Sehr gut trainiert"};
                for (unsigned j=0;j<(i==1 ? 3u : 4u);++j)
                    page+="<option value='"+String(j)+"'>"+String(i==1 ? genders[j] : levels[j])+"</option>";
                page+="</select>";
            } else {
                page+="<input type='number' name='p"+String(i)+"' min='"+String(daum::profileInputMin[i])+
                    "' max='"+String(daum::profileInputMax[i])+"' step='"+String(i==4 ? "0.5" : i==7 ? "5" : "1")+"' required>";
            }
            page+="</label>";
        }
        page+=F("<button name='action' value='profile-apply' disabled>Am Daum speichern</button>"
                "<button type='button' class='secondary' data-close>Schließen</button></form></dialog>");
    }
    page+=F("</section>");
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
// Set_Person uses half-percent body fat and five-watt limit units.
bool parseProfileForm(daum::Profile& profile) {
    for (unsigned i=0;i<daum::profileFields;++i) {
        const String key="p"+String(i);
        unsigned value=0;
        if (i==4) {
            if (!portalWeb.hasArg(key)) return false;
            const String text=portalWeb.arg(key);
            const int dot=text.indexOf('.');
            const String whole=dot<0 ? text : text.substring(0,dot);
            if (!whole.length() || whole.length()>2) return false;
            for (size_t j=0;j<whole.length();++j) {
                if (whole[j]<'0' || whole[j]>'9') return false;
                value=value*10+unsigned(whole[j]-'0');
            }
            unsigned half=0;
            if (dot>=0) {
                const String fraction=text.substring(dot+1);
                if (fraction!="0" && fraction!="5") return false;
                half=fraction=="5" ? 1 : 0;
            }
            value=value*2+half;
        } else {
            if (!parseUnsignedArg(key.c_str(),value,i==7 ? daum::maxPowerW : 255)) return false;
            if (i==7) {
                if (value%daum::powerStepW) return false;
                value/=daum::powerStepW;
            }
        }
        profile.values[i]=uint8_t(value);
    }
    return daum::validProfile(profile);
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
        const time_t now=time(nullptr);
        struct tm local{};
        return now>=1704067200 && localtime_r(&now,&local) &&
            queueClock(local.tm_year+1900,local.tm_mon+1,local.tm_mday,local.tm_hour,local.tm_min,local.tm_sec);
    }
    unsigned slot;
    if (action=="profile-apply") {
        if (webProfileBusy()) { profileActionError="Profilübertragung läuft bereits."; return false; }
        profileTraceStart();
        profileTraceEvent("HTTP: Speichern angefordert");
    }
    if (!parseUnsignedArg("slot",slot,4) || slot<1)
        return action=="profile-apply" ? rejectProfile("Ungültige Personennummer.") : false;
    if (action=="profile-name") return portalWeb.hasArg("name") && savePersonName(slot,portalWeb.arg("name"));
    if (action=="profile-save") {
        daum::Profile profile{};
        return parseProfileForm(profile) && savePersonProfile(slot,profile);
    }
    if (action=="profile-apply") {
        const auto live=webLiveStatus();
        daum::Profile profile{};
        if (!live.fresh || live.run.person!=slot)
            return rejectProfile("Aktive Person oder Cockpit-Verbindung hat sich geändert.");
        if (webPersonDataId()!=slot || webPersonDataMask()!=63)
            return rejectProfile("Personendaten fehlen oder sind abgelaufen. Neu lesen.");
        if (!portalWeb.hasArg("snapshot") || portalWeb.arg("snapshot")!=diagnosticHex(webPersonData()+8,12))
            return rejectProfile("Personendaten haben sich seit dem Öffnen geändert. Neu lesen.");
        if (!parseProfileForm(profile))
            return rejectProfile("Formularwerte sind ungültig. Eingabebereiche prüfen.");
        const char* reason=profileWriteBlockReason();
        if (*reason) return rejectProfile(reason);
        if (!queuePerson(slot,profile)) return rejectProfile("Profil konnte nicht vorgemerkt werden.");
        profileActionError="";
        return true;
    }
    // Set_Person overwrites all profile fields. Switching a different slot
    // using a saved (possibly outdated) snapshot is intentionally unavailable.
    if (action=="person-select") return false;
    return false;
}

