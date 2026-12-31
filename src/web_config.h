#pragma once
// Internal module included within the application namespace.
#include "web_settings.h"
String configScriptUrl();
void configPage() {
    if (!controlAuthorized()) return;
    const uint32_t pageStarted=millis();
    if (!controlToken.length()) controlToken=randomHex(16);
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    String page=dashboardStart(true);
    page.reserve(24000);
    page+=F(R"HTML(<style>
.configSection{margin-top:24px}.configSection>.section{margin-bottom:10px}
.configSection>details.card{margin-top:10px}.configSection>details.card>summary{padding:5px 0;min-height:44px}
.configSection details[open]>summary{margin-bottom:8px}.configSection h3{margin:18px 0 8px;font-size:1rem}
#diagnosticsPanel .metrics{grid-template-columns:repeat(auto-fit,minmax(115px,1fr))}
#diagnosticsPanel .metric .value{font-size:1rem}
#diagnosticsPanel pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:.8rem}
#deviceUptime{font-variant-numeric:tabular-nums}
</style><p class="card" id="nativeWarning" role="status" hidden>FTMS-Steuerung gesperrt. <button class="secondary" type="button" id="openNative">Cockpit prüfen und FTMS freigeben</button></p><section class="configSection">)HTML");
    appendDeviceSettings(page,tokenField);
    page+=F("</section><section class='configSection'><h2 class='section'>Verbindungen und Zugang</h2>");
    page+=F("<details class='card settings' id='wifiChange'><summary>WLAN · <span id='wifiCurrent'>—</span></summary>"
            "<form id='wifiChangeForm' method='post' action='/control/wifi/save' autocomplete='off'>");
    page+=tokenField;
    page+=F(R"HTML(<label>WLAN auswählen<select id="wifiNetwork" required><option value="">Wird gesucht …</option></select></label>
<button type="button" class="secondary" id="wifiRescan">WLANs erneut suchen</button>
<label id="wifiManualLabel" hidden>WLAN-Name<input id="wifiManual" maxlength="32" autocomplete="off" disabled></label>
<div id="wifiPasswordFields"></div>
<button id="wifiChangeSubmit" disabled>Verbinden</button></form>
<p class="hint" id="wifiChangeState" role="status">Die bisherige Verbindung bleibt bei fehlgeschlagenem Wechsel erhalten.</p></details>
)HTML");
    page+=F(R"HTML(<details class="card settings"><summary>Bluetooth · <span id="bleClients">—</span></summary>
<p><strong id="deviceName">—</strong> · <span id="bleBadge" class="badge">Status wird geladen</span></p>
<p id="bleControl">Steuerstatus wird geladen …</p><div id="blePeers"></div>
<input type="hidden" id="bleToken" value=")HTML");
    page+=controlToken;
    page+=F(R"HTML(">
<p class="hint">Getrennte Geräte können sich erneut verbinden. Die aktuelle Last bleibt am Cockpit unverändert.</p>
</details>)HTML");
    page+=F("<details class='card settings' id='webPasswordChange'><summary>Web-Passwort ändern</summary>"
            "<form method='post' action='/control/password'>");
    page+=tokenField;
    page+=F("<div id='webPasswordFields'></div>"
            "<button id='webPasswordSubmit' disabled>Passwort ändern</button></form></details>" );
    page+=F("</section><section class='configSection'><h2 class='section'>Wartung</h2>");
    page+=F("<details class='card settings' id='updateSection'><summary>Firmware-Update · <span id='installedFirmwareVersion'>");
    page+=kFirmwareVersion;
    page+=F(R"HTML(</span></summary>
<h3>Online-Update</h3>
<button type="button" id="updateCheck">Auf Update prüfen</button>
<progress id="onlineProgress" max="100" aria-label="Online-Update Fortschritt" hidden></progress>
<p id="updateState" class="hint" role="status"></p>
<button type="button" id="updateInstall" hidden disabled>Update installieren</button>
<p id="updateReady" class="hint" role="status" hidden></p>
<details id="manualUpdateSection"><summary>Manuelles Update (Datei)</summary>
<p class="muted">Nur firmware.bin für den LEOTRO C3 auswählen.</p>
<form id="firmwareForm"><label>Firmware-Datei<input type="file" id="firmwareFile" accept=".bin" required></label>
)HTML");
    page+=tokenField;
    page+=F(R"HTML(<button id="uploadButton" disabled>Firmware installieren</button>
<progress id="uploadProgress" max="100" aria-label="Datei-Upload Fortschritt" hidden></progress>
<p id="uploadState" class="hint" role="status"></p></form>
<p id="manualUpdateReady" class="hint" role="status"></p></details>
<details id="rollbackSection"><summary>Ältere Firmware installieren</summary>
<p class="muted">Nur freigegebene ältere Versionen. Neuere Einstellungen können möglicherweise nicht gelesen werden.</p>
<button type="button" id="rollbackCheck">Verfügbare Versionen suchen</button>
<label>Firmware-Version<select id="rollbackVersion" disabled><option value="">Bitte Versionen suchen</option></select></label>
<button type="button" id="rollbackInstall" disabled>Ältere Version installieren</button>
<progress id="rollbackProgress" max="100" aria-label="Downgrade Fortschritt" hidden></progress>
<p id="rollbackState" class="hint" role="status"></p></details>

<p class="muted">Nur für die Installation das Training beenden und aufhören zu treten. Bluetooth wird dann automatisch getrennt.</p></details>
)HTML");
    page+=F("<details class='card settings'><summary>Geräte neu starten</summary>"
            "<form id='restartForm' method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<button type='button' class='secondary' id='cockpitReset' disabled>Daum-Cockpit neu starten</button>"
            "<p class='hint' id='cockpitResetReason'></p><p class='hint' id='cockpitResetState' role='status'></p>"
            "<button type='button' class='secondary' id='dongleRestart' disabled>Dongle neu starten</button>"
            "<p class='hint' id='dongleRestartReason'>Neustart ohne Löschen der Einstellungen.</p><p class='hint' id='dongleRestartState' role='status'></p>"
            "</form></details>");
    // USB/setup recovery stays available. A connected LAN does not need to open a second AP.
    if (portalActive) {
        page+=F(R"HTML(<details class="card settings"><summary>Setup-Hotspot aktiv</summary>)HTML");
        page+="<p class='secret'>Setup-Hotspot: "+portalName+"<br>Passwort: "+portalPassword+"</p>";
        page+=F("<p class='muted'>Mit dem Hotspot verbinden und http://192.168.4.1/ öffnen.</p>"
                "<form method='post' action='/control/action'>");
        page+=tokenField;
        page+=F("<button class='secondary' name='action' value='wifi-close'>Hotspot schließen</button></form></details>");
    }
    page+=F(R"HTML(</section><section class="configSection"><details class="card" id="diagnosticsPanel"><summary>Diagnose und Support</summary>
<p class="hint">Nur bei Störungen benötigt. Werte gelten seit dem letzten Neustart.</p>
<button type="button" class="secondary" id="downloadDiagnostics" disabled>Diagnosebericht herunterladen</button>
<p class="hint">JSON ohne WLAN-Namen, Geräteadressen, Personendaten, Zugangsdaten oder Rohtelegramme.</p>
<p class="hint" id="diagnosticReportState" role="status"></p>)HTML");
    page+=F(R"HTML(<h3>RS232 und Messwerte</h3>
<div class="metrics">
<div class="card metric"><div class="label">Leistung</div><div class="value" id="cfgWatts">—</div></div>
<div class="card metric"><div class="label">Trittfrequenz</div><div class="value" id="cfgRpm">—</div></div>
<div class="card metric"><div class="label">Puls</div><div class="value" id="cfgPulse">—</div></div>
<div class="card metric"><div class="label">Geschwindigkeit</div><div class="value" id="cfgSpeed">—</div></div>
</div><p class="hint" id="serialState">RS232-Status wird geladen …</p>
<details><summary>RS232-Rohdaten</summary><p id="serialError">—</p><pre id="serialFrame">—</pre>
<form method="post" action="/control/action" id="serialRetryForm">
)HTML");
    page+=tokenField;
    page+=F(R"HTML(<button name="action" value="serial-retry">RS232 neu verbinden</button></form></details>
<h3>Systemzustand</h3><p id="connectionSummary" role="status">Daum · Bluetooth · WLAN</p><p class="hint" id="webTiming"></p><p class="hint" id="resourceDiagnostics"></p>
<p class="hint">ESP32-Chiptemperatur: <strong id="chipTemp">—</strong> · interner Sensor, kein Raumthermometer.</p>
<p class="hint">Betriebszeit: <span id="deviceUptime">—</span></p>
<p class="hint" id="bleHistory">Verbindungsstatus wird geladen …</p>
<details><summary>Bluetooth-Trennungen</summary><ul id="bleEvents"><li>—</li></ul></details>
<p class="hint" id="ftmsLimits">Leistungsbereich wird gelesen …</p>
)HTML");
    page+=F("<details id='cockpitDiagnostics'><summary>Cockpit-Diagnose und erweiterte Funktionen</summary>"
            "<p class='muted'>Zusatzdaten werden im Stillstand ohne aktive Laststeuerung abgefragt.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<button name='action' value='diagnostics'>Cockpit-Daten lesen</button></form>"
            "<div class='metrics' id='diagnosticValues'></div><p class='hint' id='diagnosticState'></p>"
            "<p class='hint' id='cockpitCapabilities'></p><p class='hint' id='gearEstimate'></p>"
            "<details id='personTest'><summary>Personenprofile für Wechsel einlesen</summary>"
            "<p class='hint'>Personenprofile werden unter Training und Fitness+ automatisch im Stillstand eingelesen. Hier können sie zusätzlich manuell eingelesen werden. "
            "Zwei Personen nacheinander am Cockpit auswählen und jeweils hier Profil einlesen und vormerken. "
            "Nach Änderungen am Cockpit das jeweilige Profil neu einlesen. Vormerkung nur im RAM (2 Stunden). Kurze RS232-Unterbrechungen beim Wechsel werden abgefangen.</p>"
            "<p id='personTestProfiles'>Keine Profile vorgemerkt.</p>"
            "<button type='button' class='secondary' id='personTestCapture' disabled>Aktuelles Profil einlesen und vormerken</button>"
            "<label>Wechsel zu<select id='personTestTarget' disabled></select></label>"
            "<label><input id='personTestConfirm' type='checkbox'> Person bewusst wechseln (Set_Person enthält Profildaten)</label>"
            "<button type='button' id='personTestSwitch' disabled>Person wechseln und prüfen</button>"
            "<p id='personTestState' role='status'></p></details>"
            "<details id='personProbe'><summary>Test: Personenprofil ändern</summary>"
            "<p class='hint'>Einen ungenutzten Platz 3 oder 4 am Cockpit wählen. Originaldaten dokumentieren. Nicht trainieren. Dongle eingeschaltet lassen.</p>"
            "<button type='button' class='secondary' id='probeBackup' disabled>Testprofil lesen</button>"
            "<p id='probeState' role='status'></p>"
            "<label id='probeHeightLabel' hidden>Körpergröße (cm)<input type='number' id='probeHeight' min='100' max='220' step='1' disabled></label>"
            "<button type='button' id='probeSend' disabled>Änderung senden</button>"
            "<div id='probeValues'></div>"
            "<button type='button' class='secondary' id='probeRead' disabled>Neu lesen</button>"
            "<button type='button' class='secondary' id='probeRestore' disabled>Original wiederherstellen</button>"
            "<button type='button' class='secondary' id='probeDiscard' disabled>Abbrechen</button>"
            "<p id='probeFeedback' role='status'></p></details>"
            "<details><summary>Gang setzen (Streckenprogramm)</summary>"
            "<p class='hint'>Nur im Stillstand und ohne App-Steuerung. Der Cockpitwert wird danach geprüft.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+="<label>Gang<input type='number' name='gear' min='"+String(daum::minGear)+"' max='"+String(daum::maxGear)+"' required></label>";
    page+=F(
            "<button name='action' value='gear' id='gearSet' disabled>Gang übertragen</button></form></details>"
            "<details id='nativeSettings'><summary>Native Steigung und Fahrradtyp (experimentell)</summary>"
            "<p class='hint'>Nur im manuellen Programm 0, im Stillstand und ohne App-Steuerung. "
            "Native Steigung kann die Last verändern. Die Leistungsbegrenzung der FTMS-Watt-Simulation gilt hier nicht. "
            "Zuerst 0 %, anschließend kleine Schritte testen. Vor FTMS erneut 0 % übertragen, Cockpit prüfen und Sperre aufheben.</p>"
            "<p id='nativeState' role='status'>Warte auf Cockpit.</p><pre id='nativeReply'>—</pre>"
            "<p class='hint' id='nativeLock'></p><form method='post' action='/control/action'>");
    page+=tokenField;
    page+="<label>Steigung in %<input type='number' name='grade' min='"+String(-daum::experimentalSlopeLimitPercent)+
        "' max='"+String(daum::experimentalSlopeLimitPercent)+"' step='0.1' value='0' required></label>";
    page+=F(
            "<label><input type='checkbox' name='confirm' value='yes' required> Steigung bewusst übertragen</label>"
            "<button name='action' value='native-slope' id='nativeSlopeSet' disabled>Steigung übertragen</button></form>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label>Fahrradtyp<select name='bikeType' required><option value='0'>Rennrad / Triathlon</option>"
            "<option value='1'>Mountainbike</option></select></label>"
            "<label><input type='checkbox' name='confirm' value='yes' required> Fahrradtyp bewusst übertragen</label>"
            "<button name='action' value='native-bike' id='nativeBikeSet' disabled>Fahrradtyp übertragen</button></form>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label><input type='checkbox' name='confirm' value='yes' required> 0-%-Antwort erhalten und Cockpit geprüft</label>"
            "<button name='action' value='native-unlock' id='nativeUnlock' disabled>FTMS wieder freigeben</button></form>"
            "<details><summary>FTMS-Sperre nach Cockpit-Neustart aufheben</summary>"
            "<p class='hint'>Nur wenn 0 % nicht beantwortet werden: Daum-Cockpit vollständig aus- und wieder einschalten, "
            "manuelles Programm und normale Last am Gerät prüfen. Diese Aktion sendet keinen RS232-Befehl.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label><input type='checkbox' name='confirm' value='yes' required> Cockpit neu gestartet und geprüft</label>"
            "<button name='action' value='native-reset' id='nativeReset' disabled>FTMS-Sperre aufheben</button></form></details></details>"
            "<details><summary>Personendaten als Rohblock</summary>"
            "<p class='hint'>Jeweils einen 16-Byte-Block der aktuell gewählten Person lesen. Die Feldaufteilung ist noch nicht am 8008 verifiziert.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label>Datenbereich<select name='blockOp'><option value='116'>Person</option>"
            "<option value='117'>Gewichts- und Fettverlauf</option></select></label>"
            "<label>Blocknummer<input type='number' name='block' min='0' max='15' value='0' required></label>"
            "<button name='action' value='person-block'>Block lesen</button></form>"
            "<pre id='personRaw'>—</pre></details></details>");
    page+=F(R"HTML(</details></section>
<dialog id="helpDialog"><h2 id="helpTitle"></h2><p id="helpText"></p>
<p><a href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=14" target="_blank" rel="noopener">8008 TRS Bedienungsanleitung</a></p>
<p><a href="https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf#page=7" target="_blank" rel="noopener">RS232-Schnittstellenbeschreibung</a></p>
<button type="button" class="secondary" id="closeHelp">Schließen</button></dialog>
)HTML");
    page+="<script src='"+configScriptUrl()+"'></script>";
    dashboardEnd(page);
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.send(200,"text/html; charset=utf-8",page);
}

static const char configScript[] PROGMEM=R"JS(
const el=id=>document.getElementById(id);
let uploading=false, checkingUpdate=false, lastPeerList="", updateInfo=null;
let restartingDongle=false, requestingReset=false;
let statusSnapshot=null,statusObservedAt=null,diagnosticObservedAt=null;
let availableUpdateVersion=null,updateReloading=false,updateUncertain=false;
// The authenticated station dialog does not require opening the setup AP.
let wifiNetworks=[], wifiScanning=false, wifiChanging=false, wifiAccepted=false;
const wifiForm=el('wifiChangeForm'), wifiNet=el('wifiNetwork');
const wifiToken=()=>wifiForm.querySelector('[name=token]').value;
// Keep credential inputs out of the live DOM until the user opens a dialog.
// Only static markup is inserted; no user-controlled HTML or credentials.
function syncPasswordFields(){
 const webOpen=el('webPasswordChange').open, wifiOpen=el('wifiChange').open;
 const webFields=el('webPasswordFields'), wifiFields=el('wifiPasswordFields');
 if(webOpen){
  if(!webFields.firstElementChild) webFields.innerHTML='<label>Neues Passwort<input type="password" name="password" minlength="8" maxlength="64" autocomplete="new-password" required></label><label>Wiederholen<input type="password" name="confirmation" minlength="8" maxlength="64" autocomplete="new-password" required></label>';
 }else webFields.replaceChildren();
 el('webPasswordSubmit').disabled=!webOpen;
 if(wifiOpen){
  if(!wifiFields.firstElementChild) wifiFields.innerHTML='<label>WLAN-Passwort<input type="password" id="wifiPassword" name="wifi" minlength="8" maxlength="63" autocomplete="off" required></label>';
 }else wifiFields.replaceChildren();
}
el('webPasswordChange').addEventListener('toggle',syncPasswordFields);
syncPasswordFields();
function wifiManualToggle(){
 const manual=wifiNet.value==='manual';
 el('wifiManualLabel').hidden=!manual;
 el('wifiManual').disabled=!manual;
 el('wifiManual').required=manual;
 el('wifiChangeSubmit').disabled=wifiScanning||wifiChanging||!wifiNet.value||!el('wifiChange').open;
}
function wifiOptions(networks){
 const previous=wifiNet.value==='manual'?'manual':(wifiNet.value?wifiNetworks[Number(wifiNet.value)]:undefined);
 wifiNetworks=networks;
 wifiNet.replaceChildren(new Option('WLAN auswählen',''));
 networks.forEach((name,i)=>wifiNet.add(new Option(name,String(i))));
 wifiNet.add(new Option('Andere SSID …','manual'));
 if(previous==='manual')wifiNet.value='manual';
 else if(networks.includes(previous))wifiNet.value=String(networks.indexOf(previous));
 wifiManualToggle();
}
async function scanWifi(){
 if(wifiScanning||wifiChanging||uploading)return;
 wifiScanning=true;el('wifiRescan').disabled=true;wifiManualToggle();
 el('wifiChangeState').textContent='Suche sichtbare WLANs …';
 try{
  for(let i=0;i<30;i++){
   if(!el('wifiChange').open)return;
   const body=new URLSearchParams({token:wifiToken()});
   if(i===0)body.set('refresh','1');
   const r=await fetch('/control/wifi/scan',{method:'POST',body,cache:'no-store'});
   if(r.status===401){location.assign('/login');return;}
   if(!r.ok)throw Error(await r.text());
   const d=await r.json();
   if(d.state==='ready'){
    wifiOptions(d.networks);
    el('wifiChangeState').textContent=d.networks.length?'WLAN auswählen und Passwort eingeben.':'Keine sichtbaren WLANs gefunden. SSID manuell eingeben.';
    return;
   }
   if(d.state!=='scanning')throw Error('WLAN-Suche fehlgeschlagen.');
   await new Promise(resolve=>setTimeout(resolve,700));
  }
  throw Error('WLAN-Suche dauert zu lange. Bitte erneut suchen.');
 }catch(e){wifiOptions([]);wifiNet.value='manual';el('wifiChangeState').textContent=e.message||'WLAN-Suche fehlgeschlagen.';}
 finally{wifiScanning=false;el('wifiRescan').disabled=wifiChanging;wifiManualToggle();}
}
el('wifiChange').addEventListener('toggle',()=>{syncPasswordFields();wifiManualToggle();if(el('wifiChange').open)scanWifi();});
el('wifiRescan').addEventListener('click',scanWifi);
wifiNet.addEventListener('change',wifiManualToggle);
wifiForm.addEventListener('submit',async event=>{
 event.preventDefault();
 const password=el('wifiPassword');
 if(wifiScanning||wifiChanging||!wifiNet.value||uploading||!el('wifiChange').open||!password)return;
 const ssid=wifiNet.value==='manual'?el('wifiManual').value:wifiNetworks[Number(wifiNet.value)];
 if(!ssid)return;
 if(!confirm('WLAN wechseln? Die Webverbindung wird kurz getrennt. Bei einem Fehler verbindet sich der Dongle wieder mit dem bisherigen WLAN.'))return;
 wifiChanging=true;wifiAccepted=false;wifiManualToggle();el('wifiRescan').disabled=true;
 const body=new URLSearchParams({token:wifiToken(),ssid,wifi:password.value});
 try{
  const r=await fetch('/control/wifi/save',{method:'POST',body,cache:'no-store'});
  if(r.status===401){location.assign('/login');return;}
  if(r.status!==202)throw Error(await r.text());
  wifiAccepted=true;password.value='';
  el('wifiChangeState').textContent='Wechsel angefordert. Falls sich die IP ändert, die neue Adresse im Router (DHCP) suchen. Bei einem Fehler verbindet sich der Dongle nach etwa 40 Sekunden wieder mit dem alten WLAN.';
 }catch(e){wifiChanging=false;el('wifiRescan').disabled=false;wifiManualToggle();el('wifiChangeState').textContent=e.message||'WLAN-Wechsel nicht bestätigt. Verbindung prüfen.';}
});

function renderUpdate(d){
 updateInfo=d;
 const message=d?d.message:'Verbindungsstatus wird geladen …';
 el('updateReady').textContent=message;
 el('updateReady').hidden=el('updateInstall').hidden;
 el('manualUpdateReady').textContent=message;
 el('updateCheck').disabled=uploading||checkingUpdate||updateUncertain;
 el('updateInstall').disabled=uploading||checkingUpdate||updateUncertain||!d||!d.canPrepare;
 el('uploadButton').disabled=uploading||checkingUpdate||updateUncertain||!d||!d.canPrepare;
 el('rollbackCheck').disabled=uploading||checkingUpdate||updateUncertain;
 el('rollbackVersion').disabled=uploading||checkingUpdate||updateUncertain||!el('rollbackVersion').value;
 el('rollbackInstall').disabled=uploading||checkingUpdate||updateUncertain||!d||!d.canPrepare||!el('rollbackVersion').value;
}

// Support export: explicit user action, only an allowlist of technical status.
function makeDiagnosticReport(data,diagnostic,observedAt,diagAt,now=new Date().toISOString()){
 const pick=(obj,keys)=>Object.fromEntries(keys.map(k=>[k,obj?.[k]??null]));
 const nav=globalThis.performance?.getEntriesByType('navigation')[0];
 const timing=nav?{htmlMs:Math.round(nav.responseEnd-nav.startTime),ttfbMs:Math.round(nav.responseStart-nav.startTime),serverMs:nav.serverTiming?.find(t=>t.name==='build')?.duration??null}:null;
 return {schema:1,createdAt:now,statusObservedAt:observedAt,cockpitObservedAt:diagAt,
  firmware:pick(data?.firmware,['version','build']),
  system:pick(data,['uptimeSeconds','heapFree','heapMin','heapLargest','historySamples','historyCapacity','historyBytes','assetCssRequests','assetJsRequests','assetPayloadBytes','httpIdleConnectionsDropped','chipTemp']),
  wifi:pick(data,['wifiRssiDbm','wifiPowerSave','wifiSetupState']),
  daum:{fresh:data?.fresh??null,...pick(data?.serial,['enabled','active','discovered','runAgeMs','errorAgeMs','errors']),invalidFields:data?.invalidFields??null},
  bluetooth:{...pick(data?.ble,['advertising','connected','capacity','connects','disconnects','dropped','controlled']),events:(data?.ble?.history||[]).map(e=>pick(e,['epoch','uptimeSeconds','reason']))},
  cockpit:diagnostic?pick(diagnostic,['cockpitTypeRaw','runLength','writesSupported','version','nativeSlopeBlocked','nativeZeroAnswered','busy']):null,
  timing};
}
el('openNative').addEventListener('click',()=>{el('diagnosticsPanel').open=true;el('cockpitDiagnostics').open=true;el('nativeSettings').open=true;el('nativeSettings').scrollIntoView({block:'start'});});
el('downloadDiagnostics').addEventListener('click',()=>{
 if(!statusSnapshot)return;
 const report=makeDiagnosticReport(statusSnapshot,lastDiagnostic,statusObservedAt,diagnosticObservedAt);
 const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));
 const a=document.createElement('a');a.href=url;a.download='daum-diagnose-'+report.createdAt.slice(0,10)+'.json';
 a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
 el('diagnosticReportState').textContent='Diagnosebericht erstellt. Vor Weitergabe prüfen.';
});
async function refreshBle(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
  const data=await response.json(), ble=data.ble;
  statusSnapshot=data;statusObservedAt=new Date().toISOString();
  el('downloadDiagnostics').disabled=false;
  el('deviceUptime').textContent=Number.isFinite(data.uptimeSeconds)?Math.floor(data.uptimeSeconds/3600)+' h '+Math.floor(data.uptimeSeconds%3600/60)+' min':'—';
  window.renderConnections(data);
  const kib=n=>Math.round(n/1024)+' KiB';
  el('resourceDiagnostics').textContent='Heap: '+kib(data.heapFree)+' frei · Minimum '+kib(data.heapMin)+' · größter Block '+kib(data.heapLargest)+' · Verlauf '+data.historySamples+'/'+data.historyCapacity+' ('+kib(data.historyBytes)+') · Asset-Antworten seit Start: CSS '+data.assetCssRequests+', JS '+data.assetJsRequests+' ('+kib(data.assetPayloadBytes)+')';
  el('wifiCurrent').textContent=data.wifiSsid||'—';
  if(wifiChanging && wifiAccepted && ['connected','failed','storage_error','cancelled'].includes(data.wifiSetupState)){
   const messages={connected:'WLAN verbunden.',failed:'WLAN-Wechsel fehlgeschlagen. Bisherige Verbindung wiederhergestellt.',storage_error:'Speichern fehlgeschlagen. Bisherige Verbindung wiederhergestellt.',cancelled:'WLAN-Wechsel abgebrochen, Zustand geändert.'};
   el('wifiChangeState').textContent=messages[data.wifiSetupState];
   wifiChanging=false;el('wifiRescan').disabled=false;wifiManualToggle();
  }

  renderUpdate(data.update);
  if(el('deviceName')) el('deviceName').textContent=data.deviceName || '—';
  el('settingState').textContent=data.settingState;
  el('cockpitReset').disabled=requestingReset||restartingDongle||uploading||!data.canResetCockpit;
  el('dongleRestart').disabled=requestingReset||restartingDongle||uploading||!data.canRestartDongle;
  if(!requestingReset)el('cockpitResetState').textContent=data.cockpitResetState || el('cockpitResetState').textContent;
  el('cockpitResetReason').textContent=data.cockpitResetReason || '';
  el('dongleRestartReason').textContent=data.dongleRestartReason || 'Neustart ohne Löschen der Einstellungen.';
  if(el('chipTemp')) el('chipTemp').textContent=data.chipTemp===null?'—':data.chipTemp.toFixed(1)+' °C';
  el('bleBadge').textContent=ble.advertising?'Verbindungsbereit':'Nicht sichtbar';
  el('bleBadge').classList.toggle('good',ble.advertising);
  el('bleClients').textContent=ble.connected+' von '+ble.capacity+' verbunden';
  el('bleControl').textContent=ble.controlled?'Via App gesteuert':'Keine App hat die FTMS-Steuerung';
  const limits=data.ftmsLimits;
  el('ftmsLimits').textContent=limits.effectiveMaxW===null?'FTMS-Steuerung derzeit nicht verfügbar':
   'FTMS-Maximum '+limits.effectiveMaxW+' W · '+(limits.profileLimitW===null?(limits.retainedLimitW===null?'Personenlimit unbekannt':'letztes bestätigtes Limit '+limits.retainedLimitW+' W (Lesefehler)'):limits.profileLimitW===0?'Kein Personenlimit':'Personenlimit '+limits.profileLimitW+' W')+
   (Number.isInteger(limits.temporaryLimitW)?' · Temporär quittiert: '+(limits.temporaryLimitW===0?'kein Limit':limits.temporaryLimitW+' W'):'')+
   ' · Simulationsmasse '+limits.systemMassKg+' kg'+(limits.fallbackMass?' (Ersatzwert)':' (Körpergewicht + Fahrrad)');
  for(const [id,key,unit] of [['cfgWatts','watts',' W'],['cfgRpm','rpm',' U/min'],['cfgPulse','pulse',' bpm'],['cfgSpeed','speed',' km/h']])
   el(id).textContent=data[key]===null?'—':data[key]+unit;
  const serial=data.serial;
  const daumIcon=data.fresh?'🟢':serial.active?'🟡':'🔴';
  const bluetoothCount=Number(ble.connected)||0;
  const rssi=data.wifiRssiDbm;
  const level=!Number.isFinite(rssi)?0:rssi>=-55?4:rssi>=-67?3:rssi>=-75?2:1;
  const summary=el('connectionSummary');
  summary.textContent=daumIcon+' Daum '+(data.fresh?'verbunden':serial.active?'wartet auf Daten':'getrennt')+'  ·  '+(bluetoothCount?'🟢':'⚪')+' Bluetooth '+bluetoothCount+' verbunden  ·  WLAN ';
  const bars=document.createElement('span'); bars.className='wifiBars';
  bars.setAttribute('aria-label',level?level+' von 4 Signalbalken':'Signal unbekannt');
  for(let i=0;i<4;i++){const bar=document.createElement('i');if(i<level)bar.className='filled';bars.append(bar);}
  summary.append(bars,Number.isFinite(rssi)?' '+rssi+' dBm':' unbekannt');
  const nav=globalThis.performance?.getEntriesByType('navigation')[0];
  if(nav && nav.responseEnd>0){
   const assets=performance.getEntriesByType('resource').filter(r=>r.name.includes('/assets/'));
   const hits=assets.filter(r=>r.transferSize===0&&r.decodedBodySize>0).length;
   const complete=nav.domContentLoadedEventEnd>0?' · Anzeige geladen: '+Math.round(nav.domContentLoadedEventEnd-nav.startTime)+' ms':'';
   el('webTiming').textContent='HTML-Abruf: '+Math.round(nav.responseEnd-nav.startTime)+' ms · bis erste Antwort: '+Math.round(nav.responseStart-nav.startTime)+' ms · Server: '+(nav.serverTiming?.find(t=>t.name==='build')?.duration??'—')+' ms'+complete+' · Cache: '+hits+'/'+assets.length+' · WLAN-Powersave: '+(data.wifiPowerSave===0?'aus':data.wifiPowerSave==null?'—':'an');
  }
  el('serialRetryForm').querySelector('button').disabled=data.fresh || ble.controlled;
  el('serialState').textContent=data.fresh?(data.invalidFields?'Einzelne Messwerte ungültig':'Cockpit-Daten aktuell'):
   !serial.enabled?'RS232-Abfrage gestoppt':!serial.active?'RS232 wartet auf erneuten Verbindungsversuch':
   !serial.discovered?'Cockpit-Adresse noch nicht erkannt':'Keine frischen RS232-Daten';
  el('serialError').textContent=serial.errors?serial.error+' · '+serial.errors+' Fehler seit Start':'Noch kein RS232-Fehler erfasst';
  el('serialFrame').textContent=serial.frame || 'Kein fehlerhafter Frame gespeichert';
  const peers=el('blePeers'), peerList=JSON.stringify(ble.peers);
  if(peerList!==lastPeerList){
   lastPeerList=peerList; peers.replaceChildren();
   for(const peer of ble.peers){
   const row=document.createElement('p'), label=document.createElement('span');
   label.textContent=peer.address+(peer.controlling?' · FTMS-Steuerung':' · verbunden')+' ';
   const form=document.createElement('form'); form.method='post'; form.action='/control/action';
   for(const [name,value] of Object.entries({token:el('bleToken').value,action:'ble-disconnect',handle:peer.handle,address:peer.address})){
    const input=document.createElement('input'); input.type='hidden'; input.name=name; input.value=value; form.append(input);
   }
   const button=document.createElement('button'); button.textContent='Verbindung trennen'; form.append(button);
    row.append(label); peers.append(row,form);
   }
  }
  const list=el('bleEvents'); list.replaceChildren();
  for(const event of ble.history){
   const item=document.createElement('li');
   const when=event.epoch?new Date(event.epoch*1000).toLocaleString('de-AT',{timeZone:'Europe/Vienna'}):
    'Seit Start +'+event.uptimeSeconds+' s (Uhrzeit nicht synchronisiert)';
   item.textContent=when+' · '+event.text+' (Code '+event.reason+')'; list.append(item);
  }
  if(!ble.history.length){const item=document.createElement('li');item.textContent='Noch keine Trennung seit Neustart.';list.append(item);}
  if(ble.dropped){const item=document.createElement('li');item.textContent='Verlorene Ereignisse: '+ble.dropped;list.append(item);}
  el('bleHistory').textContent='Verbunden seit Start: '+ble.connects+' · Getrennt: '+ble.disconnects;
 }catch(e){
  window.renderConnections(null);
  console.error('Statusabfrage',e);
  statusSnapshot=null;statusObservedAt=null;el('downloadDiagnostics').disabled=true;
  el('cockpitReset').disabled=true; el('dongleRestart').disabled=true;
  renderUpdate(null);
  el('bleBadge').textContent='Status unbekannt'; el('bleBadge').classList.remove('good');
  el('bleClients').textContent='Status unbekannt'; el('bleHistory').textContent='Keine aktuellen Diagnosedaten';
  el('bleControl').textContent='Steuerstatus unbekannt'; el('blePeers').replaceChildren(); lastPeerList='';
  for(const id of ['cfgWatts','cfgRpm','cfgPulse','cfgSpeed']) el(id).textContent='—';
  el('resourceDiagnostics').textContent='Keine aktuellen Systemwerte';el('deviceUptime').textContent='—';el('chipTemp').textContent='—';
  el('serialState').textContent='Statusabfrage fehlgeschlagen: '+(e.message||'Keine gültige Antwort');
  el('connectionSummary').textContent='⚪ Daum unbekannt · ⚪ Bluetooth unbekannt · ⚪ WLAN-Status unbekannt (Webverbindung unterbrochen)';
 }
}
el('browserTime').addEventListener('click',()=>{
 const now=new Date(), pad=n=>String(n).padStart(2,'0');
 el('clockDate').value=now.getFullYear()+'-'+pad(now.getMonth()+1)+'-'+pad(now.getDate());
 el('clockTime').value=pad(now.getHours())+':'+pad(now.getMinutes())+':'+pad(now.getSeconds());
});
async function tickBle(){if(!document.hidden && !uploading) await refreshBle(); setTimeout(tickBle,2000);}
tickBle();
// BEGIN person layout
// The 12 bytes at offset 8 match the Set_Person parameters on this cockpit.
// Keep the original frame available for verification against the manual.
function decodePersonProfile(bytes){
 if(bytes.length!==96) throw Error('Unexpected person data length');
 return Array.from(bytes.slice(8,20));
}
function decodePersonWeightKg(raw){return Number.isInteger(raw)&&raw>=10&&raw<=250?25+raw/2:NaN;}
function personQuantity(value,unit){
 if(!Number.isFinite(value) || value<0 || value>1e8) return '—';
 return new Intl.NumberFormat('de-AT',{maximumFractionDigits:2}).format(value)+' '+unit;
}
function personDuration(seconds){
 return Math.floor(seconds/60)+':'+String(seconds%60).padStart(2,'0');
}
function decodePersonFields(bytes,program){
 const p=decodePersonProfile(bytes), v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 const u16=i=>v.getUint16(i,true), f32=i=>v.getFloat32(i,true);
 const gender=['Männlich','Weiblich','Unbekannt'][p[1]] || 'Unbekannt';
 const programName=program ? [program.mark || String(program.number),program.name].filter(Boolean).join(' · ') : '—';
 const limit=(n,unit)=>n ? personQuantity(n,unit) : 'Kein Limit';
 return [
  ['Gespeicherter Programmcode (vorläufig)',programName],['Alter',p[0] ? personQuantity(p[0],'Jahre') : 'Nicht gesetzt'],
  ['Geschlecht',gender],['Körpergröße',personQuantity(p[2],'cm')],
  ['Gewicht',personQuantity(decodePersonWeightKg(p[3]),'kg')],['Körperfett',personQuantity(p[4]/2,'%')],
  ['Trainingseinstufung',['Anfänger','Durchschnittlich','Fortgeschritten','Sehr gut trainiert'][p[5]] || 'Unbekannt'],
  ['Trainingstage pro Woche',p[6]],['Leistungsgrenze',limit(p[7]*5,'W')],
  ['Pulsgrenze',limit(p[8],'bpm')],['Zeitgrenze',p[9] ? p[9]+' (Daum-Wert)' : 'Kein Limit'],
  ['Distanzgrenze',p[10] ? p[10]+' (Daum-Wert)' : 'Kein Limit'],['Kaloriengrenze',limit(p[11],'kcal')],
  ['Cardio-Zielpuls',bytes[6] ? personQuantity(bytes[6],'bpm') : 'Nicht gesetzt'],
  ['Persönliche Drehzahl',bytes[7] ? personQuantity(bytes[7],'U/min') : 'Nicht gesetzt'],
  ['Letzter Geschwindigkeitsmittelwert',personQuantity(f32(22)/10,'km/h')],
  ['Letzte Höchstgeschwindigkeit',personQuantity(f32(26),'km/h')],
  ['Letzte Zeit (angenommen)',personDuration(u16(30)*10)],['Letzte Distanz',personQuantity(f32(32)/1000,'km')],
  ['Letzte Drehzahl',personQuantity(bytes[36],'U/min')],
  ['Letzter Durchschnittspuls',bytes[38] ? personQuantity(bytes[38],'bpm') : '—'],
  ['Letzter Maximalpuls',bytes[39] ? personQuantity(bytes[39],'bpm') : '—'],
  ['Letzte physische Arbeit',personQuantity(f32(40),'kJ')],['Letzte reale Arbeit',personQuantity(f32(44),'kJ')],
  ['BMI (vorläufig)',personQuantity(u16(48)/10,'kg/m²')],
  ['Gesamtdistanz (vorläufig)',personQuantity(f32(54)/1000,'km')],
  ['Gesamte physische Arbeit',personQuantity(f32(58),'kJ')],['Gesamte reale Arbeit',personQuantity(f32(62),'kJ')]
 ];
}
function personUnitCheck(bytes){
 if(bytes.length!==96) return 'Unvollständige Daten.';
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 const seconds=v.getUint16(30,true)*10, metres=v.getFloat32(32,true), speed=v.getFloat32(22,true)/10;
 if(!seconds || !Number.isFinite(metres) || !Number.isFinite(speed) || metres<0 || speed<0)
  return 'Einheiten anhand dieser Werte nicht prüfbar.';
 return Math.abs(metres*3.6/seconds-speed)<=Math.max(0.5,speed*0.02)
  ? 'Zeit, Distanz und Durchschnittstempo sind rechnerisch konsistent.'
  : 'Zeit, Distanz und Durchschnittstempo passen mit der angenommenen Skalierung nicht zusammen.';
}
function decodePersonTechnical(bytes){
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
 return [['Status',bytes[0]],['Therapiecode',bytes[2]],['Programmschritt',v.getUint16(4,true)],
  ['Auszeichnungscode',bytes[20]],
  ['Letzte Durchschnittsleistung (Daum-Wert)',bytes[37]],['Fitnessnote (Daum-Wert)',bytes[50]],
  ['Gesamtzeit (Daum-Wert)',v.getUint16(52,true)],['Maximalleistung (Daum-Wert)',bytes[67]],
  ['Coaching-Startwoche (Daum-Wert)',v.getUint16(68,true)],['Coaching-Woche (Daum-Wert)',v.getUint16(70,true)],
  ['Coaching-Trainingsart',bytes[72]],['Coaching-Einheit',bytes[73]],['Coaching-Fortschritt (Daum-Wert)',bytes[74]],
  ['Coaching endlos',bytes[75]],['Coaching-Zufallsdaten',v.getUint32(76,true)],
  ['Coaching-Wochendaten',Array.from({length:5},(_,i)=>v.getUint16(80+2*i,true)).join(' ')],
  ['Coaching-Programm',bytes[90]],['Coaching-Zeit (Daum-Wert)',bytes[91]],['Coaching-Korrektur',v.getInt8(92)],
  ['Lmax-Temperatur (Daum-Wert)',bytes[94]]];
}
// END person layout
const helpTopics={
 profile:['Personenwerte','Alter, Geschlecht, Größe, Gewicht und Körperfett dienen dem persönlichen Trainingsprofil. Die Trainingshäufigkeit und Selbsteinstufung beeinflussen das Coaching. Leistungs-, Puls-, Zeit-, Distanz- und Kaloriengrenzen begrenzen die jeweiligen Vorgaben. Die Schnittstelle überträgt Gewicht in 0,5-kg-Schritten, Körperfett in halben Prozentpunkten und Leistung in 5-W-Schritten. Zeit- und Distanzgrenze werden bis zur Prüfung als Daum-Werte behandelt. Trainingslimits im Bereich Training werden nicht dauerhaft gespeichert. Die persönliche Drehzahl wird nur gelesen.'],
 program:['Programmkennzeichen','Die Cockpit-Anzeige verwendet Kennzeichen wie C für Cardio, A für RPM und L für Steigung. Mehrere Programme können dasselbe Kennzeichen haben. Die RS232-Nummer identifiziert das Programm eindeutig. Die Anleitung beschreibt die Programmauswahl auf den Seiten 24–26.']
};
document.addEventListener('click',event=>{
 const button=event.target.closest('[data-help]');
 if(!button) return;
 const topic=helpTopics[button.dataset.help]; if(!topic) return;
 el('helpTitle').textContent=topic[0]; el('helpText').textContent=topic[1]; el('helpDialog').showModal();
});
el('closeHelp').addEventListener('click',()=>el('helpDialog').close());
let lastAutoPerson=null, clockAttempted=false, readPending=false;
let clockStamp=null, clockSource='', lastDiagnostic=null;
async function requestRead(action){
 if(readPending) return false;
 readPending=true;
 try{
  const body=new URLSearchParams(new FormData(el('readPersonForm')));
  body.set('action',action);
  const response=await fetch('/control/action',{method:'POST',body});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error(await response.text());
  return true;
 }catch(error){
  el('personReadState').textContent=error.message || 'Lesen fehlgeschlagen.';
  return false;
 }finally{readPending=false;}
}
el('readPerson').addEventListener('click',async()=>{
 el('personReadState').textContent='Personendaten werden gelesen …';
 await requestRead('person-read');
 await refreshDiagnostics();
});
document.addEventListener('click',event=>{
 const close=event.target.closest('[data-close]');
 if(close) close.closest('dialog').close();

});
el('editClock').addEventListener('click',()=>{
 const d=lastDiagnostic;
 if(d && d.date && d.time){
  const parts=d.date.split('.');
  if(parts.length===3) el('clockDate').value=parts[2]+'-'+parts[1]+'-'+parts[0];
  el('clockTime').value=d.time;
 }
 el('clockDialog').showModal();
});
function renderClock(){
 if(!clockStamp) return;
 const now=new Date(clockStamp.valueOf()+Date.now()-clockStamp.observedAt);
 el('cockpitClock').textContent=now.toLocaleTimeString('de-AT');
 el('cockpitDate').textContent=now.toLocaleDateString('de-AT')+' · seit letzter Abfrage fortgeschrieben';
}
setInterval(renderClock,1000);
function renderPerson(d){
 const slot=Number(d.person);
 el('activePerson').textContent=d.person===null?'Keine Cockpit-Verbindung':
  slot===0?'Gast':(document.querySelector('[data-person-label="'+slot+'"]')?.textContent || 'Person '+slot);
 if(d.personData && d.personMask===63){
  el('personReadState').textContent='Profil von Platz '+slot+' aus dem Cockpit gelesen.';
 }else el('personReadState').textContent=d.busy?'Cockpit-Daten werden gelesen …':
  d.readReason || (lastAutoPerson===slot?'Unvollständige Cockpit-Antwort. Erneut lesen.':'Personendaten noch nicht gelesen.');
 el('readPerson').disabled=!!d.readReason || d.person===null;
}
// Read once on entering configuration and when the cockpit person changes.
// Never issue writes automatically. A failed read can be retried manually.
async function autoRead(d){
 if(el('updateSection').open||el('wifiChange').open||wifiChanging||uploading) return;
 if(d.busy || d.readReason || readPending || d.person===null) return;
 if(!clockAttempted){
  clockAttempted=true;
  if(!d.time || !d.date) await requestRead('diagnostics-read');
  return;
 }
 if(d.person>=1 && d.person<=4 && lastAutoPerson!==d.person){
  lastAutoPerson=d.person;
  // Refresh even if an earlier snapshot is still cached.
  await requestRead('person-read');
 }
}
let personTestSubmitting=false;
function renderPersonTest(d){
 const slots=[1,2,3,4].filter(slot=>(d.personTestMask||0)&(1<<slot));
 el('personTestProfiles').textContent=slots.length?'Vorgemerkt: '+slots.map(slot=>'Person '+slot).join(', '):'Keine Profile vorgemerkt.';
 const select=el('personTestTarget'), selected=select.value;
 const targets=slots.filter(slot=>slot!==d.person);
 select.replaceChildren();
 if(!targets.length){const option=document.createElement('option');option.textContent='Noch kein anderes Profil vorgemerkt';select.append(option);}
 for(const slot of targets){
  const option=document.createElement('option'); option.value=String(slot); option.textContent='Person '+slot; select.append(option);
 }
 if(targets.map(String).includes(selected)) select.value=selected;
 select.disabled=!d.personTestSwitch||!targets.length||personTestSubmitting;
 el('personTestCapture').disabled=!d.personTestCapture||personTestSubmitting;
 el('personTestSwitch').disabled=select.disabled||!el('personTestConfirm').checked;
 el('personTestState').textContent=d.personTestState||'';
 renderPersonProbe(d);
}
async function personTestAction(action){
 if(personTestSubmitting||!lastDiagnostic) return;
 personTestSubmitting=true;
 const body=new URLSearchParams(new FormData(el('readPersonForm')));
 body.set('action',action); body.set('person',String(lastDiagnostic.person));
 if(action==='person-test-switch'){
  body.set('target',el('personTestTarget').value); body.set('confirm',el('personTestConfirm').checked?'yes':'no');
  el('personTestConfirm').checked=false;
 }
 renderPersonTest(lastDiagnostic);
 try{
  const response=await fetch('/control/action',{method:'POST',body,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok) throw Error(await response.text());
  await refreshDiagnostics();
 }catch(error){el('personTestState').textContent=error.message||'Test fehlgeschlagen.';}
 finally{personTestSubmitting=false;}
}
el('personTestCapture').addEventListener('click',()=>personTestAction('person-test-capture'));
el('personTestSwitch').addEventListener('click',()=>personTestAction('person-test-switch'));
el('personTestConfirm').addEventListener('change',()=>{if(lastDiagnostic) renderPersonTest(lastDiagnostic);});
let probeSubmitting=false, probeInputKey='';
function probeBytes(raw){
 return raw ? raw.split(' ').map(v=>parseInt(v,16)) : [];
}
function probeFields(raw){
 const fields=probeBytes(raw);
 if(fields.length!==12||fields.some(x=>!Number.isInteger(x)))return [];
 const bytes=new Uint8Array(96);bytes.set(fields,8);
 return decodePersonFields(bytes,null).slice(1,13);
}
function renderPersonProbe(d){
 const p=d.personProbe||{}, busy=probeSubmitting||p.busy||d.busy;
 const original=probeBytes(p.original),input=el('probeHeight'),key=p.armed?p.slot+':'+p.original:'';
 if(key!==probeInputKey){probeInputKey=key;input.value=key?String(probeBytes(p.modified)[2]):'';}
 const height=Number(input.value),editable=!!p.armed&&!p.sent;
 el('probeBackup').disabled=busy||!p.canBackup;
 el('probeHeightLabel').hidden=!editable;
 input.disabled=busy||!editable;
 el('probeSend').disabled=busy||!p.canSend||!editable||!Number.isInteger(height)||height<100||height>220||height===original[2];
 el('probeSend').textContent=p.armed&&d.person!==p.slot?'Zu Person '+p.slot+' wechseln':'Änderung senden';
 el('probeRead').disabled=busy||!p.armed||d.person!==p.slot;
 el('probeRestore').disabled=busy||!p.canRestore;
 el('probeDiscard').disabled=busy||!p.armed||p.sent;
 el('probeState').textContent=p.restored?'Originalprofil bestätigt. Cockpit kontrollieren.':
  p.armed?'Person '+p.slot+' · Originalgröße '+original[2]+' cm. '+(p.sent?(d.personTestState||''):'Größe ändern und senden.'):(busy?d.personTestState||'Profil wird gelesen …':'');
 const values=el('probeValues'); values.replaceChildren();
 function row(label,value){
  const line=document.createElement('p');line.textContent=label+': '+value;values.append(line);
 }
 if(p.sent)row('Gesendet',probeBytes(p.modified)[2]+' cm');
 if(p.observed)row('Direkt zurückgelesen',probeBytes(p.observed)[2]+' cm');
 const raw=busy&&p.sent&&!p.restored?null:(p.current||p.observed||(!p.sent?p.original:null));
 if(busy&&p.sent)row('Status','Rücklesung läuft …');
 if(raw){
  const title=document.createElement('h3');
  title.textContent=p.current?'Neu geladene Personendaten':p.observed?'Zuletzt zurückgelesene Personendaten':'Originalprofil';
  values.append(title);
  for(const [label,value] of probeFields(raw))row(label,value);
  if(p.observed&&p.observed!==p.original&&p.observed!==p.modified)row('Hinweis','Weitere Abweichungen erkannt. Cockpit prüfen.');
 }
}
async function probeAction(action){
 if(probeSubmitting||!lastDiagnostic)return;
 const d=lastDiagnostic,p=d.personProbe||{};
 if(action==='person-probe-backup'&&!window.confirm('Ungenutzten Platz 3 oder 4 verwenden? Originalwerte außerhalb des Dongles dokumentieren.'))return;
 if(action==='person-probe-restore'&&!window.confirm('Originalprofil auf Person '+p.slot+' wiederherstellen?'))return;
 const height=el('probeHeight').value;
 if(action==='person-probe-send'&&el('probeSend').disabled)return;
 probeSubmitting=true;renderPersonProbe(d);
 const body=new URLSearchParams(new FormData(el('readPersonForm')));
 body.set('action',action);body.set('person',String(d.person));body.set('target',String(p.slot||0));body.set('confirm','yes');
 if(action==='person-probe-send')body.set('height',height);
 try{
  const response=await fetch('/control/action',{method:'POST',body,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error(await response.text());
  el('probeFeedback').textContent='';
  await refreshDiagnostics();
 }catch(e){el('probeFeedback').textContent=e.message||'Keine Antwort. Originalcockpit prüfen.';}
 finally{probeSubmitting=false;if(lastDiagnostic)renderPersonProbe(lastDiagnostic);}
}
for(const [id,action] of [['probeBackup','person-probe-backup'],['probeSend','person-probe-send'],['probeRestore','person-probe-restore'],['probeDiscard','person-probe-discard'],['probeRead','person-read']])
 el(id).addEventListener('click',()=>probeAction(action));
el('probeHeight').addEventListener('input',()=>{if(lastDiagnostic)renderPersonProbe(lastDiagnostic);});
let diagnosticsInFlight=false;
async function refreshDiagnostics(){
 if(diagnosticsInFlight) return;
 diagnosticsInFlight=true;
 try{
  const response=await fetch('/api/diagnostics',{cache:'no-store'});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
  const d=await response.json();
  const wasNativeBlocked=lastDiagnostic?.nativeSlopeBlocked;
  lastDiagnostic=d;diagnosticObservedAt=new Date().toISOString();
  el('cockpitCapabilities').textContent=(d.runLength?d.runLength+' Byte · ':'')+(d.writesSupported?'Classic-Schreibbefehle verfügbar':'Nur Lesemodus bis zur Erkennung eines unterstützten Cockpits mit gültigen Steuerdaten');
  el('gearEstimate').textContent=d.gearSpeedDeci?'Geschwindigkeit aus Gang und Trittfrequenz (Schätzung): '+(d.gearSpeedDeci/10).toLocaleString('de-AT',{minimumFractionDigits:1,maximumFractionDigits:1})+' km/h':'';
  el('clockSyncState').textContent=d.clockSyncState || '';
  el('clockBatteryWarning').hidden=!d.clockBatteryHint;
  el('clockNtp').disabled=!d.internetClockReady;
  el('gearSet').disabled=!d.gearAvailable;
  el('nativeSlopeSet').disabled=!d.nativeAvailable;
  el('nativeBikeSet').disabled=!d.nativeAvailable;
  el('nativeState').textContent=d.nativeState;
  el('nativeReply').textContent=d.nativeReply?'RX '+d.nativeReply:'—';
  el('nativeLock').textContent=d.nativeSlopeBlocked?'FTMS-Steuerung gesperrt. 0 % übertragen und Freigabe bestätigen.':'Keine native Steigungssperre.';
  el('nativeUnlock').disabled=!d.nativeAvailable || !d.nativeSlopeBlocked || !d.nativeZeroAnswered;
  el('nativeReset').disabled=!d.nativeAvailable || !d.nativeSlopeBlocked;
  el('nativeWarning').hidden=!d.nativeSlopeBlocked;
  if(d.nativeSlopeBlocked && !wasNativeBlocked) el('nativeSettings').open=true;
  if(d.time && d.date && clockSource!==d.date+' '+d.time){
   clockSource=d.date+' '+d.time;
   const [day,month,year]=d.date.split('.').map(Number);
   const [hour,minute,second]=d.time.split(':').map(Number);
   clockStamp=new Date(year,month-1,day,hour,minute,second);
   clockStamp.observedAt=Date.now(); renderClock();
  }
  renderPerson(d);
  renderPersonTest(d);
  await autoRead(d);
  const labels=[
   ['Cockpit-Version',d.version],['Seriennummer (Hex)',d.serial || null],
   ['Cockpit-Typ',d.cockpitName+' · '+(d.cockpitTypeRaw>=0?'0x'+d.cockpitTypeRaw.toString(16).padStart(2,'0'):'—')],
   ['Sprache',d.language===null?null:(['Deutsch','Englisch','Französisch','Italienisch'][d.language] || d.language)],
   ['Uhrzeit',d.time || null],['Datum',d.date || null]];
  const container=el('diagnosticValues'); container.replaceChildren();
  for(const [label,value] of labels){
   const card=document.createElement('div'); card.className='card metric';
   const title=document.createElement('div'); title.className='label'; title.textContent=label;
   const val=document.createElement('div'); val.className='value'; val.textContent=value??'—';
   card.append(title,val); container.append(card);
  }
  el('diagnosticState').textContent=d.busy?'Abfrage läuft …':d.attempted.some(Boolean)?
   '— bedeutet nicht verfügbar oder ungültige Antwort.':'Noch nicht abgefragt.';
  el('personRaw').textContent=d.personBlock || '—';
  const details=el('personDetails'), history=el('personHistory'), technical=el('personTechnical');
  for(const container of [details,history,technical]) container.replaceChildren();
  if(d.personData && d.personMask===63){
   const bytes=Uint8Array.from(d.personData.split(' ').map(x=>parseInt(x,16)));
   el('personBytes').textContent=d.personData;
   const fields=decodePersonFields(bytes,d.personProgram);
   el('personUnitState').textContent=personUnitCheck(bytes);
   function addCard(container,label,value){
    const card=document.createElement('div'); card.className='card metric';
    const title=document.createElement('div'); title.className='label'; title.textContent=label;
    const val=document.createElement('div'); val.className='value'; val.textContent=value??'—';
    card.append(title,val); container.append(card);
   }
   fields.forEach(([label,value],i)=>addCard(i<15?details:history,label,value));
   for(const [label,value] of decodePersonTechnical(bytes)) addCard(technical,label,value);
  } else { el('personUnitState').textContent=''; el('personBytes').textContent='—'; details.textContent=d.busy?'Abfrage läuft …':'Keine vollständigen Personendaten verfügbar.'; }
 }catch(e){lastDiagnostic=null;for(const id of ['probeBackup','probeSend','probeRead','probeRestore','probeDiscard'])el(id).disabled=true;el('personTestCapture').disabled=true;el('personTestSwitch').disabled=true;diagnosticObservedAt=null;el('gearSet').disabled=true;el('nativeSlopeSet').disabled=true;el('nativeBikeSet').disabled=true;el('nativeReset').disabled=true;el('nativeUnlock').disabled=true;el('diagnosticState').textContent='Diagnose fehlgeschlagen: '+(e.message||'Keine gültige Antwort'); console.error('Cockpit-Diagnose',e);}
 finally{diagnosticsInFlight=false;}
}
async function tickDiagnostics(){if(!document.hidden && !uploading && !el('wifiChange').open && !wifiChanging) await refreshDiagnostics();setTimeout(tickDiagnostics,5000);}
tickDiagnostics();

// BEGIN update flow
function updateToken(){return el('firmwareForm').querySelector('[name=token]').value;}
async function updateCommand(action){
 const r=await fetch('/control/update/'+action,{method:'POST',headers:{'X-CSRF-Token':updateToken()}});
 if(r.status===401){location.assign('/login');throw Error('Anmeldung abgelaufen.');}
 return {ok:r.ok,text:await r.text()};
}
async function readUpdateStatus(){
 const r=await fetch('/api/status',{cache:'no-store'});
 if(r.status===401){location.assign('/login');throw Error('Anmeldung abgelaufen.');}
 if(!r.ok)throw Error('Update-Status nicht erreichbar.');
 const d=(await r.json()).update;
 if(!d)throw Error('Update-Status fehlt.');
 renderUpdate(d);
 return d;
}
// An explicit update click takes precedence over idle app connections.
// BLE termination is asynchronous; wait for the real server-side idle state.
async function ensureUpdatePreparation(message){
 el(message).textContent='Trenne Bluetooth für die Installation …';
 const prepared=await updateCommand('prepare');
 if(!prepared.ok)throw Error(prepared.text||'Installation derzeit nicht möglich.');
 try{
  for(let i=0;i<20;i++){
   const d=await readUpdateStatus();
   if(!d.prepared||!d.canPrepare)throw Error(d.message||'Installation konnte nicht gestartet werden.');
   if(d.ready)return;
   await new Promise(resolve=>setTimeout(resolve,500));
  }
  throw Error('Bluetooth-Verbindungen konnten nicht rechtzeitig getrennt werden.');
 }catch(e){try{await updateCommand('cancel');}catch(_){} throw e;}
}
async function cancelPreparationQuietly(){
 try{await updateCommand('cancel');}catch(_){}
}
const updateSleep=ms=>new Promise(resolve=>setTimeout(resolve,ms));
function updateProgress(id,percentage){
 const bar=el(id);bar.hidden=false;
 if(Number.isFinite(percentage))bar.value=Math.min(100,Math.max(0,percentage));
 else bar.removeAttribute('value');
}
async function updateHealth(){
 const controller=new AbortController();
 const timeout=setTimeout(()=>controller.abort(),3000);
 try{
  const r=await fetch('/update-health',{cache:'no-store',signal:controller.signal});
  if(!r.ok)throw Error('Gerätestatus nicht erreichbar.');
  const d=await r.json();
  versionParts(d.version);
  if(typeof d.boot!=='string'||!/^[a-f0-9]{24}$/.test(d.boot))throw Error('Gerätestatus ungültig.');
  return d;
 }finally{clearTimeout(timeout);}
}
async function sendRestart(action){
 const body=new URLSearchParams(new FormData(el('restartForm')));
 body.set('action',action); body.set('confirm','yes');
 const response=await fetch('/control/action',{method:'POST',body});
 if(response.status!==202)throw Error(await response.text());
}
el('cockpitReset').addEventListener('click',async()=>{
 if(requestingReset||restartingDongle||uploading||!confirm('Training beendet? Daum-Cockpit jetzt per Software neu starten?'))return;
 requestingReset=true; el('cockpitReset').disabled=true; el('dongleRestart').disabled=true;
 try{
  await sendRestart('cockpit-reset');
  el('cockpitResetState').textContent='Neustart angefordert, warte auf Cockpit …';
  lastAutoPerson=null; clockAttempted=false;
 }catch(e){el('cockpitResetState').textContent=e.message||'Neustart nicht bestätigt.';}
 finally{requestingReset=false; await refreshBle();}
});
el('dongleRestart').addEventListener('click',async()=>{
 if(requestingReset||restartingDongle||uploading||!confirm('Training beendet? Dongle neu starten? WLAN und Bluetooth werden kurz getrennt.'))return;
 restartingDongle=true; el('cockpitReset').disabled=true; el('dongleRestart').disabled=true;
 const status=el('dongleRestartState');
 try{
  const previous=await updateHealth();
  await sendRestart('dongle-restart');
  status.textContent='Warte auf Neustart …';
  for(let i=0;i<30;i++){
   await updateSleep(2000);
   let current;
   try{current=await updateHealth();}catch(_){continue;}
   if(current.boot!==previous.boot){
    status.textContent='Neustart bestätigt. Webinterface wird neu geladen …';
    await updateSleep(1000); location.reload(); return;
   }
  }
  status.textContent='Neustart nicht bestätigt. Verbindung prüfen.';
 }catch(e){status.textContent=e.message||'Neustart nicht bestätigt.';}
 finally{restartingDongle=false; await refreshBle();}
});
async function waitForUpdateRestart(previous,expected,acknowledged,message,bar){
 updateProgress(bar);
 el(message).textContent='Warte auf Neustart und prüfe Firmware-Version … Gerät nicht ausschalten.';
 const deadline=Date.now()+90000;
 for(let i=0;i<45&&Date.now()<deadline;i++){
  await updateSleep(2000);
  let current;
  try{current=await updateHealth();}catch(_){continue;}
  if(current.boot===previous.boot)continue;
  if(expected&&current.version!==expected){
   updateUncertain=true;el(bar).hidden=true;
   el(message).textContent='Dongle neu gestartet, aber Version '+current.version+' statt '+expected+'. Update bitte prüfen.';
   return false;
  }
  if(!expected&&!acknowledged){
   updateUncertain=true;el(bar).hidden=true;
   el(message).textContent='Dongle neu gestartet. Version '+current.version+' läuft, der Upload wurde jedoch nicht bestätigt. Bitte prüfen.';
   return false;
  }
  const result='Update erfolgreich. Version '+current.version+' läuft.';
  updateProgress(bar,100);
  el(message).textContent=result+' Webinterface wird neu geladen …';
  try{sessionStorage.setItem('daumUpdateResult',result);}catch(_){}
  await updateSleep(2000);
  updateReloading=true;location.reload();
  return true;
 }
 updateUncertain=true;el(bar).hidden=true;
 el(message).textContent='Neustart noch nicht bestätigt. Gerät eingeschaltet lassen, Verbindung und Version prüfen. Kein erneutes Update starten, solange der Status unklar ist.';
 return false;
}
async function uploadSelectedFirmware(file){
 const xhr=new XMLHttpRequest(),form=new FormData();
 form.append('firmware',file,file.name);
 xhr.open('POST','/control/firmware');
 xhr.setRequestHeader('X-CSRF-Token',updateToken());
 xhr.timeout=180000;
 updateProgress('uploadProgress',0);
 el('uploadState').textContent='Datei wird übertragen … Gerät nicht ausschalten.';
 xhr.upload.onprogress=e=>{
  if(e.lengthComputable){const percent=Math.floor(100*e.loaded/e.total);updateProgress('uploadProgress',percent);el('uploadState').textContent='Datei wird übertragen: '+percent+' %';}
 };
 xhr.upload.onload=()=>{
  updateProgress('uploadProgress');
  el('uploadState').textContent='Datei übertragen. Firmware wird geprüft …';
 };
 return new Promise(resolve=>{
  xhr.onload=()=>resolve({acknowledged:xhr.status===200,rejected:xhr.status!==200,message:xhr.responseText});
  xhr.onerror=xhr.ontimeout=xhr.onabort=()=>resolve({acknowledged:false,rejected:false});
  xhr.send(form);
 });
}
el('firmwareForm').addEventListener('submit',async event=>{
 event.preventDefault();
 const file=el('firmwareFile').files[0];
 if(!file || uploading || checkingUpdate || updateUncertain || !updateInfo?.canPrepare) return;
 if(!confirm('Training beendet? Ausgewählte Firmware jetzt installieren?'))return;
 uploading=true; renderUpdate(updateInfo);
 let previous,submitted=false,prepared=false;
 try{
  previous=await updateHealth();
  await ensureUpdatePreparation('uploadState');prepared=true;
  submitted=true;
  const r=await uploadSelectedFirmware(file);
  if(r.rejected){
   el('uploadProgress').hidden=true;
   el('uploadState').textContent=r.message||'Upload fehlgeschlagen.';
   await cancelPreparationQuietly();
  }else await waitForUpdateRestart(previous,null,r.acknowledged,'uploadState','uploadProgress');
 }catch(e){
  if(submitted&&previous)await waitForUpdateRestart(previous,null,false,'uploadState','uploadProgress');
  else{el('uploadProgress').hidden=true;el('uploadState').textContent=e.message||'Installation konnte nicht gestartet werden.';if(prepared)await cancelPreparationQuietly();}
 }finally{if(!updateReloading){uploading=false;renderUpdate(null);refreshBle();}}
});
// Read public metadata from the browser, never via the ESP32 control loop.
function versionParts(value){
 if(typeof value!=='string'||!/^\d{1,10}\.\d{1,10}\.\d{1,10}$/.test(value))throw Error('Ungültige Versionsinformation.');
 const parts=value.split('.').map(Number);
 if(parts.some(n=>n>4294967295))throw Error('Ungültige Versionsinformation.');
 return parts;
}
function compareVersions(remote,local){
 const r=versionParts(remote), l=versionParts(local);
 for(let i=0;i<3;i++)if(r[i]!==l[i])return r[i]>l[i]?1:-1;
 return 0;
}
async function checkOnlineUpdate(){
 if(checkingUpdate||uploading||updateUncertain)return;
 checkingUpdate=true;
 availableUpdateVersion=null;
 el('onlineProgress').hidden=true;
 el('updateInstall').hidden=true;
 el('updateState').textContent='Suche nach neuer Version …';
 renderUpdate(updateInfo);
 const controller=new AbortController();
 const timeout=setTimeout(()=>controller.abort(),10000);
 try{
  const response=await fetch('https://50watt.github.io/daum-ble/build.json',{
   cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer',signal:controller.signal
  });
  if(!response.ok)throw Error('Update-Server nicht erreichbar.');
  const {version}=await response.json();
  const newer=compareVersions(version,el('installedFirmwareVersion').textContent.trim())>0;
  el('updateState').textContent=newer?'Neue Version verfügbar: '+version:'Kein Update verfügbar. Veröffentlicht ist '+version+'.';
  availableUpdateVersion=newer?version:null;
  el('updateInstall').hidden=!newer;
 }catch(e){el('updateState').textContent='Update-Suche fehlgeschlagen. Internetverbindung prüfen und erneut versuchen.';}
 finally{clearTimeout(timeout);checkingUpdate=false;renderUpdate(updateInfo);}
}
async function checkRollbackVersions(){
 if(checkingUpdate||uploading||updateUncertain)return;
 checkingUpdate=true;
 const select=el('rollbackVersion');
 select.replaceChildren();select.value='';
 el('rollbackState').textContent='Suche freigegebene ältere Versionen …';
 renderUpdate(updateInfo);
 const controller=new AbortController();
 const timeout=setTimeout(()=>controller.abort(),10000);
 try{
  const response=await fetch('https://50watt.github.io/daum-ble/versions.json',{
   cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer',signal:controller.signal
  });
  if(!response.ok)throw Error();
  const catalog=await response.json();
  if(!Array.isArray(catalog.versions))throw Error();
  const current=el('installedFirmwareVersion').textContent.trim();
  const older=catalog.versions.filter(e=>e.rollback===true&&typeof e.version==='string'&&
   /^(?:0|[1-9]\d{0,4})\.(?:0|[1-9]\d{0,4})\.(?:0|[1-9]\d{0,4})$/.test(e.version)&&compareVersions(e.version,current)<0);
  for(const entry of older){
   const option=document.createElement('option');
   option.value=entry.version;option.textContent=entry.version;select.append(option);
  }
  if(older.length)select.value=older[0].version;
  el('rollbackState').textContent=older.length?'Ältere Version auswählen.':'Keine freigegebene ältere Version verfügbar.';
 }catch(e){select.replaceChildren();select.value='';el('rollbackState').textContent='Versionssuche fehlgeschlagen.';}
 finally{clearTimeout(timeout);checkingUpdate=false;renderUpdate(updateInfo);}
}
// Read newline-delimited progress incrementally from the install response.
// A terminal error is not an HTTP error once chunked headers have been sent.
async function readInstallProgress(response,job){
 if(!response.body)throw Error('Fortschrittsverbindung nicht verfügbar.');
 const reader=response.body.getReader(),decoder=new TextDecoder();
 let pending='',terminal=null;
 function consume(line){
  if(!line.trim())return;
  const d=JSON.parse(line);
  if(d.phase==='start'||d.phase==='restarting'){
   versionParts(d.version);if(d.version!==job.version)throw Error('Unerwartete Firmware-Version.');
  }
  if(d.phase==='start'){
   updateProgress(job.bar);
   el(job.message).textContent='Lade Firmware '+job.version+' …';
  }else if(d.phase==='download'){
   if(!Number.isFinite(d.written)||!Number.isFinite(d.total)||d.total<=0||d.written<0||d.written>d.total)throw Error('Ungültiger Fortschritt.');
   const percent=Math.floor(100*d.written/d.total);
   updateProgress(job.bar,percent);
   el(job.message).textContent='Firmware wird heruntergeladen und geschrieben: '+percent+' %';
  }else if(d.phase==='verifying'){
   updateProgress(job.bar);
   el(job.message).textContent='Firmware wird geprüft (SHA-256) …';
  }else if(d.phase==='error'||d.phase==='restarting')terminal=d;
 }
 try{
  while(!terminal){
   const {done,value}=await reader.read();
   pending+=done?decoder.decode():decoder.decode(value,{stream:true});
   const lines=pending.split('\n');pending=lines.pop();
   for(const line of lines){consume(line);if(terminal)break;}
   if(done){if(!terminal&&pending.trim())consume(pending);break;}
   if(pending.length>4096)throw Error('Ungültige Fortschrittsdaten.');
  }
 }finally{reader.releaseLock();}
 if(!terminal)throw Error('Fortschrittsverbindung unterbrochen.');
 return terminal;
}
async function githubUpdateInstall(downgrade=false){
 const version=downgrade?el('rollbackVersion').value:availableUpdateVersion;
 if(uploading||checkingUpdate||updateUncertain||!updateInfo?.canPrepare||!version||
    (!downgrade&&el('updateInstall').hidden))return;
 if(downgrade&&compareVersions(version,el('installedFirmwareVersion').textContent.trim())>=0)return;
 const job={version,bar:downgrade?'rollbackProgress':'onlineProgress',message:downgrade?'rollbackState':'updateState'};
 uploading=true; renderUpdate(updateInfo);
 let previous,submitted=false,prepared=false;
 try{
  previous=await updateHealth();
  await ensureUpdatePreparation(job.message);prepared=true;
  updateProgress(job.bar);
  el(job.message).textContent='Firmware-Informationen werden geprüft … Gerät nicht ausschalten.';
  const controller=new AbortController();
  const timeout=setTimeout(()=>controller.abort(),180000);
  let terminal;
  try{
   submitted=true;
   const r=await fetch('/control/update/install?progress=1&version='+encodeURIComponent(job.version)+(downgrade?'&downgrade=1':''),{method:'POST',headers:{'X-CSRF-Token':updateToken()},signal:controller.signal});
   if(!r.ok)terminal={phase:'error',message:await r.text()};
   else terminal=await readInstallProgress(r,job);
  }finally{clearTimeout(timeout);}
  if(terminal.phase==='error'){
   el(job.bar).hidden=true;
   el(job.message).textContent=terminal.message||'Update fehlgeschlagen.';
   await cancelPreparationQuietly();
  }else{
   if(!downgrade)el('updateInstall').hidden=true;
   await waitForUpdateRestart(previous,job.version,true,job.message,job.bar);
  }
 }catch(e){
  if(submitted&&previous)await waitForUpdateRestart(previous,job.version,false,job.message,job.bar);
  else{el(job.bar).hidden=true;el(job.message).textContent=e.message||'Installation konnte nicht gestartet werden.';if(prepared)await cancelPreparationQuietly();}
 }finally{if(!updateReloading){uploading=false;renderUpdate(null);refreshBle();}}
}
el('updateCheck').addEventListener('click',checkOnlineUpdate);
el('updateInstall').addEventListener('click',()=>{if(confirm('Training beendet? Firmware jetzt von GitHub installieren?'))githubUpdateInstall();});
el('rollbackCheck').addEventListener('click',checkRollbackVersions);
el('rollbackVersion').addEventListener('change',()=>renderUpdate(updateInfo));
el('rollbackInstall').addEventListener('click',()=>{
 const version=el('rollbackVersion').value;
 if(version&&confirm('Training beendet? Ältere Firmware '+version+' installieren? Neuere Einstellungen können möglicherweise nicht gelesen werden.'))githubUpdateInstall(true);
});
// END update flow
)JS";
const String& configScriptVersion() {
    static const String version=assetVersion(configScript,sizeof(configScript)-1);
    return version;
}
String configScriptUrl() { return assetUrl("config.js",configScriptVersion()); }
void configScriptAsset() {
    sendWebAsset("application/javascript; charset=utf-8",configScript,sizeof(configScript)-1,configScriptVersion());
}
