#pragma once
// Internal module included within the application namespace.
void controlAction() {
    if (!controlAuthorized()) return;
    if (!controlToken.length() || !portalWeb.hasArg("token") || portalWeb.arg("token")!=controlToken) {
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    const String action=portalWeb.arg("action");
    if (action=="history-clear") {
        const auto live=webLiveStatus();
        unsigned person=0;
        const bool ok=portalWeb.arg("confirm")=="yes" && live.fresh &&
            parseUnsignedArg("person",person,daum::maxPerson) && live.run.person==person &&
            portalWeb.arg("generation")==String(trainingHistory.generation());
        if (ok) trainingHistory.startNew(live.run.person,live.run.elapsedSeconds);
        portalWeb.send(ok ? 200 : 409,"text/plain; charset=utf-8",ok ?
            "Verlauf gelöscht." : "Trainingsverlauf inzwischen geändert oder Cockpit nicht erreichbar.");
        return;
    }
    if (action=="training-power") {
        unsigned person=0,program=0,base=0;
        const String delta=portalWeb.arg("delta");
        const int adjustment=delta=="-15" ? -15 : delta=="-5" ? -5 : delta=="5" ? 5 : delta=="15" ? 15 : 0;
        const bool ok=adjustment && parseUnsignedArg("person",person,daum::maxPerson) &&
            parseUnsignedArg("program",program,daum::maxProgram) &&
            parseUnsignedArg("base",base,daum::maxPowerW) &&
            queueWebPowerAdjustment(person,program,base,adjustment);
        portalWeb.send(ok ? 202 : 409,"text/plain; charset=utf-8",ok ?
            "Leistungsänderung vorgemerkt." : "Leistung, Person, Programm oder Wattgrenze geändert. Bitte erneut wählen.");
        return;
    }
    if (action=="cockpit-reset" || action=="dongle-restart") {
        const bool ok=portalWeb.arg("confirm")=="yes" &&
            (action=="cockpit-reset" ? queueCockpitReset() : requestDongleRestart());
        portalWeb.send(ok ? 202 : 409,"text/plain; charset=utf-8",ok ?
            "Neustart angefordert." :
            (portalWeb.arg("confirm")!="yes" ? "Neustart muss bestätigt werden." :
             action=="cockpit-reset" ? cockpitResetReason() : dongleRestartReason()));
        return;
    }
    if (action=="person-probe-backup" || action=="person-probe-send" ||
        action=="person-probe-restore" || action=="person-probe-discard") {
        unsigned from=0,target=0,height=0;
        const bool ok=portalWeb.arg("confirm")=="yes" &&
            parseUnsignedArg("person",from,daum::maxPerson) &&
            (action=="person-probe-backup" ? backupPersonProbe(from) :
             action=="person-probe-discard" ? discardPersonProbe() :
             parseUnsignedArg("target",target,daum::maxPerson) &&
             (action=="person-probe-restore" || parseUnsignedArg("height",height,daum::maxHeightCm)) &&
             queuePersonProbe(from,target,action=="person-probe-restore",height));
        portalWeb.send(ok ? 202 : 409,"text/plain; charset=utf-8",ok ?
            "Diagnoseauftrag angenommen." : "Test nicht verfügbar. Person, Stillstand, Profil und Bestätigung prüfen.");
        return;
    }
    if (action=="person-test-capture" || action=="person-test-switch" || action=="person-switch") {
        unsigned from=0,target=0;
        const bool ok=parseUnsignedArg("person",from,daum::maxPerson) &&
            (action=="person-test-capture" ? capturePersonTest(from) :
             portalWeb.arg("confirm")=="yes" && parseUnsignedArg("target",target,daum::maxPerson) &&
             queuePersonTest(from,target));
        portalWeb.send(ok ? 202 : 409,"text/plain; charset=utf-8",ok ?
            webPersonTestState() : (*webPersonSwitchReason() ? webPersonSwitchReason() : "Personenprofil nicht verfügbar. Person am Cockpit auswählen und neu einlesen."));
        return;
    }
    if (action=="person-read" || action=="diagnostics-read") {
        const auto live=webLiveStatus();
        const bool ok=action=="person-read" ?
            (personTestCaptureAvailable() && live.fresh && live.run.person>=1 ?
                capturePersonTest(live.run.person) : requestDaumPersonData()) : requestDaumDiagnostics();
        if (!ok) {
            const char* reason=diagnosticBlockReason();
            portalWeb.send(409,"text/plain; charset=utf-8",*reason ? reason : "Abfrage derzeit nicht möglich.");
        } else portalWeb.send(202,"text/plain; charset=utf-8","Abfrage gestartet.");
        return;
    }
    profileActionError="";
    bool ok=false;
    if (action=="serial-retry") ok=retryWebSerial();
    else if (action=="ble-disconnect") {
        unsigned handle=0;
        if (parseUnsignedArg("handle",handle,65535)) {
            auto* server=NimBLEDevice::getServer();
            for (const auto peer:server->getPeerDevices()) {
                if (peer!=handle) continue;
                const auto address=server->getPeerInfoByHandle(peer).getAddress().toString();
                if (portalWeb.arg("address")==address.c_str()) ok=server->disconnect(peer);
                break;
            }
        }
    } else if (action=="wifi-setup") {
        startPortal(true);
        ok=portalActive;
    } else if (action=="wifi-close") {
        if (portalActive && !wifiProvisioning) { portalCloseRequested=true; ok=true; }
    } else if (action=="clock" || action=="clock-ntp" || action=="clock-settings" || action=="gear" || action=="native-slope" || action=="native-bike" || action=="native-reset" || action=="native-unlock" || action=="profile-name" ||
               action=="training-limits" || action=="training-pulse") ok=settingsAction(action);
    else if (action=="diagnostics") ok=requestDaumDiagnostics();
    else if (action=="person-data") ok=requestDaumPersonData();
    else if (action=="person-block") {
        const String op=portalWeb.arg("blockOp"), block=portalWeb.arg("block");
        bool valid=block.length()>=1 && block.length()<=2;
        for (size_t i=0;i<block.length();++i) if (block[i]<'0' || block[i]>'9') valid=false;
        if (valid && (op=="116" || op=="117") && block.toInt()<=15)
            ok=requestDaumPersonBlock(op.toInt(),block.toInt());
    } else if (action=="off") ok=setControlEnabled(false);
    else if (portalWeb.arg("confirm")=="yes" && action=="on") ok=setControlEnabled(true);
    else if (action=="program") {
        const String value=portalWeb.arg("program");
        bool valid=value.length()>=1 && value.length()<=2;
        for (size_t i=0; i<value.length(); ++i)
            if (value[i]<'0' || value[i]>'9') valid=false;
        if (valid) ok=queueProgram(value.toInt());
    }
    if (!ok) {
        if (action=="training-limits") {
            portalWeb.send(409,"text/plain; charset=utf-8",
                *profileActionError ? profileActionError : "Trainingslimits nicht übertragen. Personendaten neu lesen.");
            return;
        }
        if (action=="diagnostics" || action=="person-data" || action=="person-block") {
            const char* reason=diagnosticBlockReason();
            if (*reason) { portalWeb.send(409,"text/plain; charset=utf-8",reason); return; }
        }
        portalWeb.send(409,"text/plain; charset=utf-8",
            "Aktion nicht möglich. Status aktualisieren und Cockpit prüfen.");
        return;
    }
    if (action=="training-limits") {
        portalWeb.sendHeader("X-Profile-Attempt",String(webProfileAttempt()));
        portalWeb.send(202,"text/plain; charset=utf-8","Trainingslimits vorgemerkt."); return;
    }
    Serial.print("Web action: "); Serial.println(action);
    portalWeb.sendHeader("Location", (action=="program" || action=="training-pulse") ? "/" : "/config",true);
    portalWeb.send(303,"text/plain","");
}
void controlPassword() {
    if (!controlAuthorized()) return;
    if (!controlToken.length() || !portalWeb.hasArg("token") || portalWeb.arg("token")!=controlToken) {
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    if (!matchingWebPassword()) {
        portalWeb.send(400,"text/plain; charset=utf-8",
            "Passwörter müssen übereinstimmen und 8 bis 64 Bytes lang sein.");
        return;
    }
    if (!saveWebPassword(portalWeb.arg("password"))) {
        portalWeb.send(500,"text/plain","NVS write failed"); return;
    }
    controlToken="";
    portalWeb.send(200,"text/html; charset=utf-8",
        "<meta charset='utf-8'><p>Passwort geändert. Bei der nächsten Anmeldung das neue Passwort verwenden.</p><a href='/control'>Zur Steuerung</a>");
}

