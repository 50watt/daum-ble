#pragma once
// Internal module included within the application namespace.
#include "web_settings.h"
void configPage() {
    if (!controlAuthorized()) return;
    const uint32_t pageStarted=millis();
    if (!controlToken.length()) controlToken=randomHex(16);
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    String page=dashboardStart(true);
    page.reserve(24000);
    page+=F(R"HTML(<h2 class="section">Live-Daten</h2>
<div class="metrics">
<div class="card metric"><div class="label">Leistung</div><div class="value" id="cfgWatts">—</div></div>
<div class="card metric"><div class="label">Trittfrequenz</div><div class="value" id="cfgRpm">—</div></div>
<div class="card metric"><div class="label">Puls</div><div class="value" id="cfgPulse">—</div></div>
<div class="card metric"><div class="label">Geschwindigkeit</div><div class="value" id="cfgSpeed">—</div></div>
</div><p class="hint" id="serialState">RS232-Status wird geladen …</p>
<details class="card"><summary>RS232-Diagnose</summary><p id="serialError">—</p><pre id="serialFrame">—</pre>
<form method="post" action="/control/action" id="serialRetryForm">
)HTML");
    page+=tokenField;
    page+=F(R"HTML(<button name="action" value="serial-retry">RS232 neu verbinden</button></form></details>
<h2 class="section">Verbindungen</h2><section class="card"><p id="connectionSummary" role="status">◌ Daum · ◌ Bluetooth · ◌ WLAN</p><p class="hint" id="webTiming"></p></section><h2 class="section">Bluetooth</h2>
<section class="card"><span class="badge" id="bleBadge">Status wird geladen</span>
<p><span id="deviceName">—</span> · <span id="bleClients">—</span> Verbindungen</p>
<p class="hint">Dienste 1818 (Cycling Power), 1826 (FTMS) und 180D (Herzfrequenz)</p>
<p>ESP32-Chiptemperatur · <strong id="chipTemp">—</strong></p>
<p class="hint">Interner Sensor, kein Raumthermometer.</p>
<p id="bleControl">Steuerstatus wird geladen …</p><p class="hint" id="ftmsLimits">Leistungsbereich wird gelesen …</p>
<div id="blePeers"></div>
<input type="hidden" id="bleToken" value=")HTML");
    page+=controlToken;
    page+=F(R"HTML(">
<p class="hint">Getrennte Geräte können sich erneut verbinden. Die aktuelle Last bleibt am Cockpit unverändert.</p>
<p class="hint" id="bleHistory">Verbindungsstatus wird geladen …</p>
<details><summary>Letzte Bluetooth-Trennungen</summary><ul id="bleEvents"><li>—</li></ul></details></section>
)HTML");
    page+=F("<h2 class='section'>Wartung</h2><section class='card'>"
            "<form id='restartForm' method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<button type='button' class='secondary' id='cockpitReset' disabled>Daum-Cockpit neu starten</button>"
            "<p class='hint' id='cockpitResetReason'></p><p class='hint' id='cockpitResetState' role='status'></p>"
            "<button type='button' class='secondary' id='dongleRestart' disabled>Dongle neu starten</button>"
            "<p class='hint' id='dongleRestartReason'>Neustart ohne Löschen der Einstellungen.</p><p class='hint' id='dongleRestartState' role='status'></p>"
            "</form></section>");
    appendDeviceSettings(page,tokenField);
    page+=F("<h2 class='section'>Cockpit-Diagnose</h2><section class='card'>"
            "<p class='muted'>Zusatzdaten werden im Stillstand ohne aktive Laststeuerung abgefragt.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<button name='action' value='diagnostics'>Cockpit-Daten lesen</button></form>"
            "<div class='metrics' id='diagnosticValues'></div><p class='hint' id='diagnosticState'></p>"
            "<p class='hint' id='cockpitCapabilities'></p><p class='hint' id='gearEstimate'></p>"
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
            "<details><summary>Details der gewählten Person</summary>"
            "<p class='hint'>Personenprofil und letzte Trainingswerte. Einige Einheiten sind vorläufig.</p><button type='button' class='secondary' data-help='profile'>Details zu den Werten</button>"
            " <form id='readPersonForm' method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<button name='action' value='person-data'>Personendaten lesen</button></form>"
            "<p class='hint' id='personUnitState'></p><h3>Person und Training</h3><button type='button' class='secondary' data-help='program'>Programmkennzeichen erklärt</button><div class='metrics' id='personDetails'></div><h3>Letztes Training und Gesamtwerte</h3><div class='metrics' id='personHistory'></div><details><summary>Technische Rohdaten</summary>"
            "<div class='metrics' id='personTechnical'></div><p class='hint'>Für die Prüfung der Schnittstelle.</p><pre id='personBytes'>—</pre></details></details>"
            "<details><summary>Personendaten als Rohblock</summary>"
            "<p class='hint'>Jeweils einen 16-Byte-Block der aktuell gewählten Person lesen. Die Feldaufteilung ist noch nicht am 8008 verifiziert.</p>"
            "<form method='post' action='/control/action'>");
    page+=tokenField;
    page+=F("<label>Datenbereich<select name='blockOp'><option value='116'>Person</option>"
            "<option value='117'>Gewichts- und Fettverlauf</option></select></label>"
            "<label>Blocknummer<input type='number' name='block' min='0' max='15' value='0' required></label>"
            "<button name='action' value='person-block'>Block lesen</button></form>"
            "<pre id='personRaw'>—</pre></details></section>");
    page+=F("<h2 class='section'>Einstellungen</h2><details class='card'><summary>Web-Passwort ändern</summary>"
            "<form method='post' action='/control/password'>");
    page+=tokenField;
    page+=F("<label>Neues Passwort<input type='password' name='password' minlength='8' maxlength='64' autocomplete='new-password' required></label>"
            "<label>Wiederholen<input type='password' name='confirmation' minlength='8' maxlength='64' autocomplete='new-password' required></label>"
            "<button>Passwort ändern</button></form></details>"
            "<details class='card settings'><summary>WLAN ändern</summary>");
    if (portalActive) {
        page+="<p class='secret'>Setup-Hotspot: "+portalName+"<br>Passwort: "+portalPassword+"</p>";
        page+=F("<p class='muted'>Mit dem Hotspot verbinden und http://192.168.4.1/ öffnen.</p>"
                "<form method='post' action='/control/action'>");
        page+=tokenField;
        page+=F("<button class='secondary' name='action' value='wifi-close'>Hotspot schließen</button></form>");
    } else {
        page+=F("<p class='muted'>Öffnet den Setup-Hotspot für höchstens zehn Minuten.</p>"
                "<form method='post' action='/control/action'>");
        page+=tokenField;
        page+=F("<button name='action' value='wifi-setup'>WLAN-Setup öffnen</button></form>");
    }
    page+=F("</details><details class='card settings' id='updateSection'><summary>Firmware-Update</summary>"
            "<p>Installierte Version: <strong id='installedFirmwareVersion'>");
    page+=kFirmwareVersion;
    page+=F(R"HTML(</strong></p>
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
<p class="muted">Nur für die Installation das Training beenden und aufhören zu treten. Bluetooth wird dann automatisch getrennt.</p></details>
<dialog id="helpDialog"><h2 id="helpTitle"></h2><p id="helpText"></p>
<p><a href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=14" target="_blank" rel="noopener">8008 TRS Bedienungsanleitung</a></p>
<p><a href="https://daum-electronic.de/wp-content/uploads/2022/02/interface_2003_offiz191203.pdf#page=7" target="_blank" rel="noopener">RS232-Schnittstellenbeschreibung</a></p>
<button type="button" class="secondary" id="closeHelp">Schließen</button></dialog>
)HTML");
    // Keep the large script in flash: a single HTML String may exceed the
    // largest contiguous heap block when STA and BLE are both running.
    static const char configScript[] PROGMEM=R"HTML(<script>
const el=id=>document.getElementById(id);
let uploading=false, checkingUpdate=false, lastPeerList="", updateInfo=null;
let restartingDongle=false, requestingReset=false;
let availableUpdateVersion=null,updateReloading=false,updateUncertain=false;
function renderUpdate(d){
 updateInfo=d;
 const message=d?d.message:'Verbindungsstatus wird geladen …';
 el('updateReady').textContent=message;
 el('updateReady').hidden=el('updateInstall').hidden;
 el('manualUpdateReady').textContent=message;
 el('updateCheck').disabled=uploading||checkingUpdate||updateUncertain;
 el('updateInstall').disabled=uploading||checkingUpdate||updateUncertain||!d||!d.canPrepare;
 el('uploadButton').disabled=uploading||checkingUpdate||updateUncertain||!d||!d.canPrepare;
}

async function refreshBle(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
  const data=await response.json(), ble=data.ble;
  renderUpdate(data.update);
  if(el('deviceName')) el('deviceName').textContent=data.deviceName || '—';
  el('settingState').textContent=data.settingState;
  if(el('personWriteState')) el('personWriteState').textContent=data.profileWriteState;
  el('cockpitReset').disabled=requestingReset||restartingDongle||uploading||!data.canResetCockpit;
  el('dongleRestart').disabled=requestingReset||restartingDongle||uploading||!data.canRestartDongle;
  if(!requestingReset)el('cockpitResetState').textContent=data.cockpitResetState || el('cockpitResetState').textContent;
  el('cockpitResetReason').textContent=data.cockpitResetReason || '';
  el('dongleRestartReason').textContent=data.dongleRestartReason || 'Neustart ohne Löschen der Einstellungen.';
  if(el('chipTemp')) el('chipTemp').textContent=data.chipTemp===null?'—':data.chipTemp.toFixed(1)+' °C';
  el('bleBadge').textContent=ble.advertising?'Advertising aktiv':'Advertising aus';
  el('bleBadge').classList.toggle('good',ble.advertising);
  el('bleClients').textContent=ble.connected+' / '+ble.capacity;
  el('bleControl').textContent=ble.webControlled?'Fitness+-Steuerung aktiv':ble.controlled?'Via App gesteuert':'Keine App hat die FTMS-Steuerung';
  const limits=data.ftmsLimits;
  el('ftmsLimits').textContent=limits.effectiveMaxW===null?'FTMS-Steuerung derzeit nicht verfügbar':
   'FTMS-Maximum '+limits.effectiveMaxW+' W · '+(limits.profileLimitW===null?(limits.retainedLimitW===null?'Personenlimit unbekannt':'letztes bestätigtes Limit '+limits.retainedLimitW+' W (Lesefehler)'):limits.profileLimitW===0?'Kein Personenlimit':'Personenlimit '+limits.profileLimitW+' W')+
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
  if(nav && nav.responseEnd>0) el('webTiming').textContent='Seitenabruf: '+Math.round(nav.responseEnd-nav.startTime)+' ms · bis erste Antwort: '+Math.round(nav.responseStart-nav.startTime)+' ms · Server: '+(nav.serverTiming?.find(t=>t.name==='build')?.duration??'—')+' ms';
  el('serialRetryForm').querySelector('button').disabled=data.fresh || ble.controlled || ble.webControlled;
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
  console.error('Statusabfrage',e);
  el('cockpitReset').disabled=true; el('dongleRestart').disabled=true;
  renderUpdate(null);
  el('bleBadge').textContent='Status unbekannt'; el('bleBadge').classList.remove('good');
  el('bleClients').textContent='—'; el('bleHistory').textContent='Keine aktuellen Diagnosedaten';
  el('bleControl').textContent='Steuerstatus unbekannt'; el('blePeers').replaceChildren(); lastPeerList='';
  for(const id of ['cfgWatts','cfgRpm','cfgPulse','cfgSpeed']) el(id).textContent='—';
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
  ['Persönliche Drehzahl',bytes[7]],['Auszeichnungscode',bytes[20]],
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
 profile:['Personenwerte','Alter, Geschlecht, Größe, Gewicht und Körperfett dienen dem persönlichen Trainingsprofil. Die Trainingshäufigkeit und Selbsteinstufung beeinflussen das Coaching. Leistungs-, Puls-, Zeit-, Distanz- und Kaloriengrenzen begrenzen die jeweiligen Vorgaben. Die Schnittstelle überträgt Gewicht in 0,5-kg-Schritten, Körperfett in halben Prozentpunkten und Leistung in 5-W-Schritten. Zeit- und Distanzgrenze werden bis zur Prüfung als Daum-Werte behandelt. Das Profil wird bei Übertragung vollständig geschrieben.'],
 program:['Programmkennzeichen','Die Cockpit-Anzeige verwendet Kennzeichen wie C für Cardio, A für RPM und L für Steigung. Mehrere Programme können dasselbe Kennzeichen haben. Die RS232-Nummer identifiziert das Programm eindeutig. Die Anleitung beschreibt die Programmauswahl auf den Seiten 24–26.']
};
document.addEventListener('click',event=>{
 const button=event.target.closest('[data-help]');
 if(!button) return;
 const topic=helpTopics[button.dataset.help]; if(!topic) return;
 el('helpTitle').textContent=topic[0]; el('helpText').textContent=topic[1]; el('helpDialog').showModal();
});
el('closeHelp').addEventListener('click',()=>el('helpDialog').close());
let currentPerson=null, lastAutoPerson=null, clockAttempted=false, readPending=false;
let clockStamp=null, clockSource='', lastDiagnostic=null, profileSubmitForm=null, profilePosting=false, profileAttempt=null;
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
el('readPersonForm').addEventListener('submit',async event=>{
 event.preventDefault();
 await requestRead('person-read');
 await refreshDiagnostics();
});
el('editActivePerson').addEventListener('click',()=>{
 const button=document.querySelector('[data-edit-person="'+currentPerson+'"]');
 if(button) button.click();
});
el('readPerson').addEventListener('click',async()=>{
 el('personReadState').textContent='Personendaten werden gelesen …';
 await requestRead('person-read');
 await refreshDiagnostics();
});
document.addEventListener('click',event=>{
 const close=event.target.closest('[data-close]');
 if(close) close.closest('dialog').close();
 const edit=event.target.closest('[data-edit-person]');
 if(edit){
  const slot=Number(edit.dataset.editPerson);
  el('personDialog'+slot).showModal();
  const dialog=el('personDialog'+slot), matching=lastDiagnostic && lastDiagnostic.person===slot && lastDiagnostic.personMask===63;
  dialog.querySelector('.profileForm').hidden=!matching;
  if(matching) dialog.querySelector('[data-read-profile]').click();
  else dialog.querySelector('[data-profile-state]').textContent=
   'Diese Person zuerst am Cockpit auswählen und die Daten lesen.';
 }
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
 el('cockpitDate').textContent=now.toLocaleDateString('de-AT')+' · zuletzt gelesene Cockpit-Zeit';
}
setInterval(renderClock,1000);
function renderPerson(d){
 currentPerson=d.person;
 const slot=Number(d.person);
 el('activePerson').textContent=d.person===null?'Keine Cockpit-Verbindung':
  slot===0?'Gast':(document.querySelector('[data-edit-person="'+slot+'"]')?.parentElement.querySelector('span').textContent.split(' · Platz ')[0] || 'Person '+slot);
 el('editActivePerson').disabled=!!d.busy || !(slot>=1 && slot<=4 && d.personMask===63);
 const summary=el('personSummary'); summary.replaceChildren();
 if(d.personData && d.personMask===63){
  const bytes=Uint8Array.from(d.personData.split(' ').map(x=>parseInt(x,16)));
  const fields=decodePersonFields(bytes,d.personProgram);
  for(const [label,value] of fields.slice(0,7)){
   const card=document.createElement('div'); card.className='card metric';
   const title=document.createElement('div'); title.className='label'; title.textContent=label;
   const val=document.createElement('div'); val.className='value'; val.textContent=value;
   card.append(title,val); summary.append(card);
  }
  el('personReadState').textContent='Profil von Platz '+slot+' aus dem Cockpit gelesen.';
 }else el('personReadState').textContent=d.busy?'Cockpit-Daten werden gelesen …':
  d.readReason || (lastAutoPerson===slot?'Unvollständige Cockpit-Antwort. Erneut lesen.':'Personendaten noch nicht gelesen.');
 el('readPerson').disabled=!!d.readReason || d.person===null;
}
// Read once on entering configuration and when the cockpit person changes.
// Never issue writes automatically. A failed read can be retried manually.
async function autoRead(d){
 if(el('updateSection').open||uploading) return;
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
for(const form of document.querySelectorAll('.profileForm')){
 form.addEventListener('invalid',event=>{
  const label=event.target.closest('label');
  form.querySelector('[data-profile-state]').textContent='Bitte prüfen: '+(label?.firstChild?.textContent || event.target.name)+'. '+event.target.validationMessage;
 },true);
 form.addEventListener('submit',async event=>{
  event.preventDefault();
  if(profilePosting||profileSubmitForm)return;
  const state=form.querySelector('[data-profile-state]'), submit=form.querySelector('[value=profile-apply]'),
        read=form.querySelector('[data-read-profile]');
  const body=new URLSearchParams(new FormData(form));
  body.set('action','profile-apply');
  profilePosting=true; submit.disabled=true; read.disabled=true;
  state.textContent='Übertragung wird angefordert …';
  try{
   const response=await fetch('/control/action',{method:'POST',body});
   if(response.status===401){location.assign('/login'); return;}
   if(response.status!==202)throw Error(await response.text());
   profileAttempt=Number(response.headers.get('X-Profile-Attempt'));
   profileSubmitForm=form;
   state.textContent='Übertragung vorgemerkt, warte auf Cockpit …';
   await refreshDiagnostics();
  }catch(error){
   state.textContent=error.message||'Übertragung fehlgeschlagen. Neu lesen.';
   read.disabled=false;
  }finally{profilePosting=false;}
 });
 form.querySelector('[data-read-profile]').addEventListener('click',async()=>{
  const state=form.querySelector('[data-profile-state]'), submit=form.querySelector('[value=profile-apply]');
  submit.disabled=true;
  try{
   const response=await fetch('/api/diagnostics',{cache:'no-store'});
   if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
   const d=await response.json();
   if(d.busy || d.person!==Number(form.dataset.slot) || d.personMask!==63 || !d.personData)
    throw Error('Bitte zuerst die passende Person auswählen und ihre Daten lesen.');
   const bytes=Uint8Array.from(d.personData.split(' ').map(x=>parseInt(x,16)));
   const values=decodePersonProfile(bytes);
   values[3]=decodePersonWeightKg(values[3]); values[4]/=2; values[7]*=5;
   if(!Number.isFinite(values[3])) throw Error('Ungültiger Gewichts-Rohwert.');
   for(let i=0;i<values.length;i++) form.elements.namedItem('p'+i).value=String(values[i]);
   form.elements.namedItem('snapshot').value=Array.from(bytes.slice(8,20),b=>b.toString(16).toUpperCase().padStart(2,'0')).join(' ');
   state.textContent='Gelesene Werte übernommen. Änderungen prüfen und bewusst übertragen.';
   submit.disabled=false;
  }catch(e){state.textContent=e.message || 'Personendaten nicht verfügbar.';}
 });
}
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
  lastDiagnostic=d;
  if(el('profileTrace')) el('profileTrace').textContent=d.profileTrace||'Noch kein Schreibversuch.';
  if(profileSubmitForm && d.profileAttempt!==profileAttempt && !profilePosting && d.profileAttempt>profileAttempt){
   profileSubmitForm.querySelector('[data-profile-state]').textContent='Ein neuer Schreibversuch wurde gestartet. Personendaten neu lesen.';
   profileSubmitForm.querySelector('[data-read-profile]').disabled=false;
   profileSubmitForm.elements.namedItem('snapshot').value=''; profileSubmitForm=null;
  }
  if(profileSubmitForm && d.profileAttempt===profileAttempt){
   const form=profileSubmitForm;
   form.querySelector('[data-profile-state]').textContent=d.profileWriteState||'Warte auf Cockpit …';
   if(!d.profileWriteBusy){
    profileSubmitForm=null;
    form.elements.namedItem('snapshot').value='';
    form.querySelector('[data-read-profile]').disabled=false;
   }
  }
  el('cockpitCapabilities').textContent=(d.runLength?d.runLength+' Byte · ':'')+(d.writesSupported?'Classic-Schreibbefehle verfügbar':'Nur Lesemodus bis zur Erkennung eines unterstützten Cockpits mit gültigen Steuerdaten');
  el('gearEstimate').textContent=d.gearSpeedDeci?'Geschwindigkeit aus Gang und Trittfrequenz (Schätzung): '+(d.gearSpeedDeci/10).toLocaleString('de-AT',{minimumFractionDigits:1,maximumFractionDigits:1})+' km/h':'';
  el('gearSet').disabled=!d.gearAvailable;
  el('nativeSlopeSet').disabled=!d.nativeAvailable;
  el('nativeBikeSet').disabled=!d.nativeAvailable;
  el('nativeState').textContent=d.nativeState;
  el('nativeReply').textContent=d.nativeReply?'RX '+d.nativeReply:'—';
  el('nativeLock').textContent=d.nativeSlopeBlocked?'FTMS-Steuerung gesperrt. 0 % übertragen und Freigabe bestätigen.':'Keine native Steigungssperre.';
  el('nativeUnlock').disabled=!d.nativeAvailable || !d.nativeSlopeBlocked || !d.nativeZeroAnswered;
  el('nativeReset').disabled=!d.nativeAvailable || !d.nativeSlopeBlocked;
  if(d.nativeSlopeBlocked && !wasNativeBlocked) el('nativeSettings').open=true;
  if(d.time && d.date && clockSource!==d.date+' '+d.time){
   clockSource=d.date+' '+d.time;
   const [day,month,year]=d.date.split('.').map(Number);
   const [hour,minute,second]=d.time.split(':').map(Number);
   clockStamp=new Date(year,month-1,day,hour,minute,second);
   clockStamp.observedAt=Date.now(); renderClock();
  }
  renderPerson(d);
  await autoRead(d);
  const labels=[
   ['Cockpit-Version',d.version],['Seriennummer (Hex)',d.serial || null],
   ['Cockpit-Typ',d.cockpitName+' · '+(d.cockpitTypeRaw>=0?'0x'+d.cockpitTypeRaw.toString(16).padStart(2,'0'):'—')],['Cockpit-Temperatur',d.temperature===null?null:d.temperature+' °C'],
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
   fields.forEach(([label,value],i)=>addCard(i<13?details:history,label,value));
   for(const [label,value] of decodePersonTechnical(bytes)) addCard(technical,label,value);
  } else { el('personUnitState').textContent=''; el('personBytes').textContent='—'; details.textContent=d.busy?'Abfrage läuft …':'Keine vollständigen Personendaten verfügbar.'; }
 }catch(e){el('gearSet').disabled=true;el('nativeSlopeSet').disabled=true;el('nativeBikeSet').disabled=true;el('nativeReset').disabled=true;el('nativeUnlock').disabled=true;el('diagnosticState').textContent='Diagnose fehlgeschlagen: '+(e.message||'Keine gültige Antwort'); console.error('Cockpit-Diagnose',e);}
 finally{diagnosticsInFlight=false;}
}
async function tickDiagnostics(){if(!document.hidden && !uploading) await refreshDiagnostics();setTimeout(tickDiagnostics,5000);}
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
   versionParts(d.version);job.version=d.version;
  }
  if(d.phase==='start'){
   updateProgress('onlineProgress');
   el('updateState').textContent='Lade Firmware '+job.version+' …';
  }else if(d.phase==='download'){
   if(!Number.isFinite(d.written)||!Number.isFinite(d.total)||d.total<=0||d.written<0||d.written>d.total)throw Error('Ungültiger Fortschritt.');
   const percent=Math.floor(100*d.written/d.total);
   updateProgress('onlineProgress',percent);
   el('updateState').textContent='Firmware wird heruntergeladen und geschrieben: '+percent+' %';
  }else if(d.phase==='verifying'){
   updateProgress('onlineProgress');
   el('updateState').textContent='Firmware wird geprüft (SHA-256) …';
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
async function githubUpdateInstall(){
 if(uploading||checkingUpdate||updateUncertain||!updateInfo?.canPrepare||el('updateInstall').hidden)return;
 uploading=true; renderUpdate(updateInfo);
 let previous,submitted=false,prepared=false,job={version:availableUpdateVersion};
 try{
  previous=await updateHealth();
  await ensureUpdatePreparation('updateState');prepared=true;
  updateProgress('onlineProgress');
  el('updateState').textContent='Firmware-Informationen werden geprüft … Gerät nicht ausschalten.';
  const controller=new AbortController();
  const timeout=setTimeout(()=>controller.abort(),180000);
  let terminal;
  try{
   submitted=true;
   const r=await fetch('/control/update/install?progress=1',{method:'POST',headers:{'X-CSRF-Token':updateToken()},signal:controller.signal});
   if(!r.ok)terminal={phase:'error',message:await r.text()};
   else terminal=await readInstallProgress(r,job);
  }finally{clearTimeout(timeout);}
  if(terminal.phase==='error'){
   el('onlineProgress').hidden=true;
   el('updateState').textContent=terminal.message||'Update fehlgeschlagen.';
   await cancelPreparationQuietly();
  }else{
   el('updateInstall').hidden=true;
   await waitForUpdateRestart(previous,job.version,true,'updateState','onlineProgress');
  }
 }catch(e){
  if(submitted&&previous)await waitForUpdateRestart(previous,job.version,false,'updateState','onlineProgress');
  else{el('onlineProgress').hidden=true;el('updateState').textContent=e.message||'Installation konnte nicht gestartet werden.';if(prepared)await cancelPreparationQuietly();}
 }finally{if(!updateReloading){uploading=false;renderUpdate(null);refreshBle();}}
}
el('updateCheck').addEventListener('click',checkOnlineUpdate);
el('updateInstall').addEventListener('click',()=>{if(confirm('Training beendet? Firmware jetzt von GitHub installieren?'))githubUpdateInstall();});
// END update flow
</script>)HTML";
    String suffix;
    dashboardEnd(suffix);
    // Fixed Content-Length makes a truncated transport detectable. No
    // concatenation or temporary RAM String for the flash-resident script.
    const size_t scriptBytes=sizeof(configScript)-1;
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.setContentLength(page.length()+scriptBytes+suffix.length());
    portalWeb.send(200,"text/html; charset=utf-8",page);
    page=String();
    portalWeb.sendContent_P(configScript,scriptBytes);
    portalWeb.sendContent(suffix);
}

