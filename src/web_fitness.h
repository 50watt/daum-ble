#pragma once
// Authenticated LAN-only training panel. The page never writes merely by loading.
void fitnessAction() {
    if (!controlAuthorized()) return;
    if (!controlToken.length() || portalWeb.arg("token")!=controlToken) {
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    const String action=portalWeb.arg("action");
    bool ok=false, preview=false;
    daum::FitnessProfile calculated{};
    if (action=="status") { fitnessReadDefaults(); ok=true; }
    else if (action=="manual") ok=fitnessSelectManualProgram();
    else if (action=="training-start") {
        unsigned person=0,watts=0,pulse=0;
        ok=parseUnsignedArg("person",person,daum::maxPerson) &&
            parseUnsignedArg("limitWatts",watts,daum::maxPowerW) &&
            parseUnsignedArg("limitPulse",pulse,daum::maxPulseBpm) &&
            fitnessStartTraining(person,watts,pulse);
    }
    else if (action=="stage") {
        unsigned n=0, person=0;
        ok=parseUnsignedArg("person",person,daum::maxPerson) &&
            parseUnsignedArg("stage",n,3) && fitnessTarget(person,int(n),0);
    } else if (action=="minus" || action=="plus" || action=="minus15" || action=="plus15") {
        unsigned base=0, person=0, program=0;
        const int adjustment=action=="minus" ? -5 : action=="plus" ? 5 : action=="minus15" ? -15 : 15;
        ok=parseUnsignedArg("person",person,daum::maxPerson) &&
            parseUnsignedArg("program",program,daum::maxProgram) &&
            parseUnsignedArg("base",base,daum::maxPowerW) &&
            queueWebPowerAdjustment(person,program,base,adjustment);
    } else if (action=="calculate" || action=="save") {
        const auto st=webFitnessStatus();
        unsigned person=0, ftp=0;
        if (st.canSave && parseUnsignedArg("person",person,daum::maxPerson) &&
            int(person)==st.person && parseUnsignedArg("ftp",ftp,daum::maxPowerW)) {
            if (action=="calculate") {
                calculated=daum::fitnessFromFtp(ftp,st.maximum);
                preview=ok=daum::validFitnessProfile(calculated);
            } else {
                daum::FitnessProfile p{};
                p.ftp=uint16_t(ftp);
                ok=true;
                for (unsigned i=0;i<4;++i) {
                    unsigned w=0;
                    const String key="w"+String(i);
                    if (!parseUnsignedArg(key.c_str(),w,daum::maxPowerW)) ok=false;
                    p.watts[i]=uint16_t(w);
                }
                ok=ok && saveFitnessProfile(person,p);
            }
        }
    }
    const auto st=webFitnessStatus();
    const auto control=webControlStatus();
    loadProfiles();
    const auto profile=st.person>=0 ? fitnessProfiles[st.person] : daum::FitnessProfile{};
    String label="—";
    if (st.person==0) label="Gast";
    else if (st.person>0) label=personNames[st.person-1].length() ?
        personNames[st.person-1] : "Person "+String(st.person);
    String body=F("{\"ok\":"); body+=ok ? "true" : "false";
    body+=F(",\"available\":"); body+=st.available ? "true" : "false";
    body+=F(",\"program\":"); body+=control.fresh ? String(control.program) : "null";
    body+=F(",\"programName\":"); body+=jsonString(control.fresh ? daumProgram(control.program).name : "");
    body+=F(",\"programState\":"); body+=jsonString(control.state);
    body+=F(",\"canSelectManual\":"); body+=fitnessCanSelectManualProgram() ? "true" : "false";
    body+=F(",\"busy\":"); body+=st.busy ? "true" : "false";
    body+=F(",\"canSave\":"); body+=st.canSave ? "true" : "false";
    body+=F(",\"person\":"); body+=String(st.person);
    body+=F(",\"name\":"); body+=jsonString(label);
    body+=F(",\"actual\":"); body+=String(st.actual);
    body+=F(",\"rpm\":"); body+=String(st.rpm);
    body+=F(",\"pulse\":"); body+=String(st.pulse);
    const auto live=webLiveStatus();
    body+=F(",\"pulseAssessment\":"); body+=jsonString(live.fresh && live.run.valid(InvalidPulse) ? daumPulseStateLabel(live.pulse,live.run.pulseState) : "");
    body+=F(",\"adjustmentBase\":"); body+=String(st.adjustmentBase);
    body+=F(",\"confirmed\":"); body+=String(st.confirmed);
    body+=F(",\"requested\":"); body+=String(st.requested);
    body+=F(",\"maximum\":"); body+=String(st.maximum);
    const int wattLimit=webDisplayWattLimit(), cardioAck=webLastCardioPowerAck();
    const int cardioTarget=webDisplayCardioTarget();
    body+=F(",\"cardioTarget\":"); body+=cardioTarget>=0 ? String(cardioTarget) : "null";
    body+=F(",\"cardioTargetAck\":"); body+=webLastPulseAck()>=0 ? "true" : "false";
    body+=F(",\"adjustmentAck\":"); body+=cardioAck>=0 ? String(cardioAck) : "null";
    body+=F(",\"wattLimitW\":"); body+=wattLimit>=0 ? String(wattLimit) : "null";
    body+=F(",\"wattLimitTemporary\":"); body+=wattLimit>=0 && webTemporaryLimitW()>=0 ? "true" : "false";

    body+=F(",\"ftp\":"); body+=String(profile.ftp);
    body+=F(",\"startBusy\":"); body+=fitnessStartBusy() ? "true" : "false";
    body+=F(",\"startReason\":"); body+=jsonString(fitnessStartReason());
    body+=F(",\"startResult\":"); body+=jsonString(fitnessStartResult());
    body+=F(",\"defaultWatts\":"); body+=String(fitnessDefaultWatts());
    body+=F(",\"defaultPulse\":"); body+=String(fitnessDefaultPulse());
    body+=F(",\"configured\":"); body+=daum::validFitnessProfile(profile) ? "true" : "false";
    body+=F(",\"watts\":[");
    for (unsigned i=0;i<4;++i) { if (i) body+=","; body+=String(profile.watts[i]); }
    body+="]";
    if (preview) {
        body+=F(",\"preview\":[");
        for (unsigned i=0;i<4;++i) { if (i) body+=","; body+=String(calculated.watts[i]); }
        body+="]";
    }
    appendPersonSwitchJson(body);
    body+=F(",\"message\":");
    body+=jsonString(action=="training-start" ? (ok ? fitnessStartResult() : (*fitnessStartReason() ? fitnessStartReason() : "Ungültige Limits oder Person geändert.")) : action=="manual" ? (ok ? "Programmwechsel angefordert. Warte auf Cockpit." :
        "Programmwechsel nur im Stillstand möglich.") :
        (ok ? st.message : "Aktion nicht möglich. Person, Programm, Wattgrenze und laufenden Cockpit-Vorgang prüfen."));
    const auto serial=webSerialStatus();
    auto* bleServer=NimBLEDevice::getServer();
    body+=F(",\"connection\":{\"fresh\":"); body+=serial.fresh ? "true" : "false";
    body+=F(",\"serial\":{\"active\":"); body+=serial.active ? "true" : "false";
    body+=F("},\"ble\":{\"connected\":"); body+=String(bleServer->getConnectedCount());
    body+=F(",\"capacity\":"); body+=String(kMaxBlePeers);
    body+=F(",\"advertising\":"); body+=NimBLEDevice::getAdvertising()->isAdvertising() ? "true" : "false";
    body+=F("},\"wifiRssiDbm\":"); body+=WiFi.status()==WL_CONNECTED ? String(WiFi.RSSI()) : "null";
    body+="}}";
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.send(ok ? 200 : 409,"application/json; charset=utf-8",body);
}

void fitnessPage() {
    if (!controlAuthorized()) return;
    const uint32_t pageStarted=millis();
    if (!controlToken.length()) controlToken=randomHex(16);
    String page;
    page.reserve(18000);
    page=F(R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="color-scheme" content="dark light">
<title>Fitness+ · Daum Connect</title>
<style>
*{box-sizing:border-box}:root{--accent:#8bc0ff;--pulse-line:#ff8297;--limit-line:#f4bd65;--green:#73dda9;--line:#53657b;--muted:#b4c0ce}body{margin:0 auto;padding:12px;max-width:540px;font:16px system-ui;background:#131c28;color:#f5f7fb}
a{color:#9bc9ff}header{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
h1{font-size:1.28rem;margin:0}p{margin:8px 0}.muted{color:#b4c0ce;font-size:.85rem}
.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:12px 0}
.metric{background:#243244;border-radius:12px;padding:10px;text-align:center}.metric strong{display:block;font-size:1.45rem;font-variant-numeric:tabular-nums}
.stages[hidden]{display:none}.stages{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
button,input{font:inherit;border:0;border-radius:10px;min-height:44px;padding:8px}
button{color:#fff;background:#364d69;cursor:pointer;font-weight:650}button:disabled{opacity:.42;cursor:not-allowed}
.stage{display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:76px;color:#fff;gap:3px}
.stage strong{font-size:1.55rem;font-variant-numeric:tabular-nums}
.stage small{min-height:1em;font-size:.73rem;font-weight:600;line-height:1.15;text-align:center}
.stage[data-confirmed=true]{outline:3px solid white;outline-offset:-4px}
.stage[data-requested=true]{outline:3px dashed #ffe49a;outline-offset:-4px}
.stage[data-actual=true]:disabled{opacity:.75}
.stage[data-confirmed=true]:disabled,.stage[data-requested=true]:disabled{opacity:1}
#s0{background:#176e50}#s1{background:#806518}#s2{background:#9b4d25}#s3{background:#a22d36}
.row{display:flex;gap:8px;margin-top:8px}.row[hidden]{display:none}.row button{flex:1}.row button[hidden]{display:none}
details{margin-top:12px;background:#243244;padding:12px;border-radius:12px}summary{cursor:pointer;font-weight:650}
.fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}label{display:block;font-size:.85rem;margin-top:8px}
input{display:block;width:100%;margin-top:4px;background:#131c28;color:white;border:1px solid #53657b}
#status:empty,#powerFeedback:empty{display:none}
.adjustments{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;margin-top:8px}
.adjustments button{padding:8px 2px;font-size:.95rem;white-space:nowrap}
.metric.pulse strong{color:var(--pulse-line)}
#trainingSetup [hidden],#trainingSetup[hidden]{display:none!important}
#chartDetails label{display:inline-flex;align-items:center;gap:4px;margin-right:8px}#chartDetails input{display:inline-block;width:16px;min-height:16px;margin:0;padding:0}
@media(max-width:280px){.metrics{grid-template-columns:1fr 1fr}.stage{min-height:70px}}
</style>)HTML");
    connectionHeaderStyle(page);
    page+=F(R"HTML(</head><body>
<header><h1>Fitness+ <button type="button" id="openPersonSwitch" aria-label="Person wechseln"><span class="muted" id="person">—</span><span class="personChevron" aria-hidden="true">⌄</span></button></h1><a href="/">Training</a>
)HTML");
    connectionHeader(page);
    page+=F(R"HTML(</header>
<div class="metrics"><div class="metric"><span class="muted">Ist</span><strong id="actual">—</strong><small>W</small></div>
<div class="metric"><span class="muted">Kadenz</span><strong id="rpm">—</strong><small>U/min</small></div>
<div class="metric pulse"><span class="muted">Puls</span><strong id="pulse">—</strong><small>bpm</small><div class="muted" id="pulseAssessment"></div></div></div>
<div class="row" id="manualRow" hidden><button id="manual" disabled>Manuelles Training (0) wählen</button></div>
<p id="programStatus" class="muted" role="status">Programm wird geladen …</p>

<div class="stages" id="fitnessStages">
<button id="s0" class="stage" disabled><span>Easy</span><strong>—</strong><small></small></button>
<button id="s1" class="stage" disabled><span>Moderate</span><strong>—</strong><small></small></button>
<button id="s2" class="stage" disabled><span>Hard</span><strong>—</strong><small></small></button>
<button id="s3" class="stage" disabled><span>All Out</span><strong>—</strong><small></small></button></div>
<div class="adjustments"><button id="minus15" disabled>−15 W</button><button id="minus" disabled>−5 W</button><button id="plus" disabled>+5 W</button><button id="plus15" disabled>+15 W</button></div>
<p id="powerFeedback" class="muted" role="status"></p>
<p id="status" role="status" class="muted">Lade Cockpit-Daten …</p>
<details id="chartDetails"><summary>Trainingsverlauf</summary>
<label style="color:var(--accent)"><input id="showWatts" type="checkbox" checked> W</label>
<label style="color:var(--pulse-line)"><input id="showPulse" type="checkbox" checked> bpm</label>
<label style="color:var(--green)"><input id="showRpm" type="checkbox" checked> U/min</label>
<canvas id="trainingChart" width="360" height="180" style="width:100%;height:180px;display:block" role="img" aria-label="Leistung, Puls und Trittfrequenz"></canvas>
<p class="muted" id="chartReferences" hidden></p><p class="muted" id="chartRange">Trainingsverlauf wird geladen …</p><button type="button" class="secondary" id="chartClear" disabled>Verlauf löschen</button><p class="muted" id="chartClearState" role="status"></p></details>
<details id="trainingSetup"><summary>Training vorbereiten · temporäre Limits</summary>
<div class="fields">
<label>Watt-Limit (W)<input id="limitWatts" type="number" min="0" max="800" step="5" inputmode="numeric" required></label>
<label>Puls-Limit (bpm)<input id="limitPulse" type="number" min="0" max="199" step="1" inputmode="numeric" required></label>
</div><p class="muted" id="limitHint">0 = kein Limit. Nur für dieses Training.</p>
<div class="row"><button id="start" disabled>Starte Training</button></div>
<p class="muted" id="trainingStartState" role="status"></p>
</details>
<details id="settings"><summary>Persönliche Leistungsstufen</summary>
<label>FTP (W, optional)<input id="ftp" type="number" min="0" max="800" step="1" inputmode="numeric" placeholder="Nicht bekannt"></label>
<p class="muted">55 / 75 / 95 / 115 % der FTP, auf 5 W gerundet. Vorschlag, keine Apple-Vorgabe.</p>
<button id="calculate" disabled>Stufen berechnen</button>
<div class="fields">
<label>Easy (W)<input id="w0" type="number" min="25" max="800" step="5"></label>
<label>Moderate (W)<input id="w1" type="number" min="25" max="800" step="5"></label>
<label>Hard (W)<input id="w2" type="number" min="25" max="800" step="5"></label>
<label>All Out (W)<input id="w3" type="number" min="25" max="800" step="5"></label>
</div><button id="save" disabled>Leistungsstufen speichern</button> <button id="discard" disabled>Verwerfen</button>
<p class="muted">Im Stillstand einstellen. Berechnung und Speichern ändern die Last nicht. All Out ist kein maximaler Sprint. Bei Bedarf niedrigere Werte wählen.</p>
<p class="muted"><a href="https://support.apple.com/de-de/guide/watch/apd4cbc876c7/watchos" target="_blank" rel="noopener">FTP und Leistungsbereiche auf der Apple Watch</a></p>
</details><p class="muted">Leistungsstufen im manuellen Programm 0. In Cardio ist eine manuelle Lastanpassung per ± möglich; die Pulsregelung bleibt aktiv. Keine automatische Wattvorgabe durch das Webinterface.</p>
<p class="muted"><a href="https://github.com/50watt/daum-ble" target="_blank" rel="noopener noreferrer">Daum Connect Bridge</a></p>
)HTML");
    appendPersonSwitchPage(page);
    page+=F("<script>");
    page+="const token='"+controlToken+"';";
    page+=F(R"HTML(
const el=id=>document.getElementById(id);
el('chartClear').dataset.token=token;
const stages=[0,1,2,3], fields=[el('ftp'),...stages.map(i=>el('w'+i))];
let person=-2, dirty=false, busy=false, posting=false, queued=null, state=null, limitDirty=false;
const limitFields=[el('limitWatts'),el('limitPulse')];
// BEGIN fitness start UI
function validLimits(){
 const [w,p]=limitFields.map(f=>f.value===''?NaN:Number(f.value));
 return Number.isInteger(w) && (w===0||(w>=25&&w<=800&&w%5===0)) &&
        Number.isInteger(p) && (p===0||(p>=80&&p<=199));
}
function renderStart(d){
 const guest=d.person===0, ready=d.defaultWatts>=0&&d.defaultPulse>=0;
 el('trainingSetup').hidden=guest||d.person<1;
 if(!limitDirty && !d.startBusy){
  limitFields[0].value=ready?d.defaultWatts:'';
  limitFields[1].value=ready?d.defaultPulse:'';
 }
 limitFields.forEach(f=>{f.disabled=guest||!ready||d.startBusy;f.parentElement.hidden=guest;});
 el('limitHint').hidden=guest;
 el('start').textContent='Starte Training';
 el('start').disabled=dirty||(guest||!!d.startReason||!validLimits());
 el('trainingStartState').textContent=guest?'Gast: keine Personenlimits verfügbar.':
  d.startBusy?d.startResult:(!d.ok?d.message:(d.startReason?d.startReason:d.startResult));
}
// END fitness start UI
limitFields.forEach(f=>f.addEventListener('input',()=>{limitDirty=true;if(state)renderStart(state);}));

function fill(d){el('ftp').value=d.ftp||'';stages.forEach(i=>el('w'+i).value=d.watts[i]||'');}
fields.forEach(f=>f.addEventListener('input',()=>{dirty=true;el('start').disabled=true;el('discard').disabled=false;}));
function disabled(){
 for(const id of ['s0','s1','s2','s3','minus15','minus','plus','plus15','manual','start','calculate','save','discard']) el(id).disabled=true;
}
// BEGIN fitness power feedback
function renderPower(d){
 const valid=n=>Number.isFinite(n)&&n>=0;
 const actual=d?.actual, rpm=d?.rpm, cardio=d?.program===47;
 el('fitnessStages').hidden=cardio;
 const requested=valid(d?.requested)?d.requested:-1;
 const confirmed=valid(d?.confirmed)?d.confirmed:-1;
 const target=requested>=0?requested:confirmed;
 el('actual').textContent=valid(actual)?actual:'—';
 el('rpm').textContent=valid(rpm)?rpm:'—';
 el('pulse').textContent=valid(d?.pulse)&&d.pulse>0?d.pulse:'—';
 el('pulseAssessment').textContent=d?.pulseAssessment||'';
 el('pulseAssessment').style && (el('pulseAssessment').style.color=({'Zu niedrig':'var(--accent)','Im Bereich':'var(--green)','Zu hoch':'var(--pulse-line)','Pulswarnung':'var(--pulse-line)','Leistungsreduktion':'var(--pulse-line)'})[d?.pulseAssessment]||'var(--muted)');
 const onStage=valid(target)&&d?.watts?.includes(target);
 const base=valid(d?.adjustmentBase)?d.adjustmentBase:-1;
 el('powerFeedback').textContent=cardio?(
  requested>=0?'Leistungsänderung angefordert: '+requested+' W':
  valid(d.adjustmentAck)?'Letzter Wattbefehl quittiert: '+d.adjustmentAck+' W · Cardio regelt weiter':
  base>=0?'± ab Ist: '+base+' W · Cardio regelt weiter':'± verfügbar bei eindeutiger aktueller Leistung.'):
  valid(target)&&!onStage?
  (requested>=0?'Soll angenommen: ':'Soll quittiert: ')+target+' W':
  base>=0&&confirmed<0&&requested<0?'± ab Ist: '+base+' W':
  d?.available&&base<0&&requested<0?'± verfügbar bei eindeutiger aktueller Leistung.':'';
 for(const [id,delta] of [['minus15',-15],['minus',-5],['plus',5],['plus15',15]])
  el(id).disabled=!d||d.busy||base<0||base+delta<25||base+delta>d.maximum;
 stages.forEach(i=>{
  const b=el('s'+i),w=d?.watts?.[i];
  const configured=Number.isFinite(w)&&w>0;
  const isRequested=!cardio&&configured&&requested===w;
  const isConfirmed=!cardio&&configured&&confirmed===w&&!isRequested;
  const isActual=configured&&valid(actual)&&actual===w;
  if(d)b.querySelector('strong').textContent=configured?w+' W':'—';
  b.dataset.requested=String(isRequested);
  b.dataset.confirmed=String(isConfirmed);
  b.dataset.actual=String(isActual);
  b.setAttribute('aria-pressed',String(configured&&target===w));
  b.querySelector('small').textContent=[isRequested?'Soll angenommen':isConfirmed?'Soll quittiert':'',isActual?'Ist':''].filter(Boolean).join(' · ');
  b.disabled=!d?.available||d.busy||!configured||w>d.maximum;
 });
}
// END fitness power feedback
// BEGIN fitness context
function renderFitnessContext(d){
 const knownProgram=Number.isInteger(d?.program)&&d.program>=0;
 const showManual=knownProgram&&d.program!==0;
 el('manualRow').hidden=!showManual;
 el('manual').disabled=!showManual||!d.canSelectManual;
 const knownPerson=Number.isInteger(d?.person)&&d.person>=0;
 const fallback=knownPerson?(d.person===0?'Gast':'Person '+d.person):'—';
 const name=knownPerson&&typeof d.name==='string'&&d.name.trim()&&d.name!=='—'?d.name.trim():fallback;
 el('person').textContent=name;
 el('save').textContent=!knownPerson?'Leistungsstufen speichern':
  'Für '+(name===fallback?name:'„'+name+'“')+' speichern';
 const programLabel=!knownProgram?'Keine aktuellen Cockpit-Daten.':
  d.program===0?'Cockpit: Manuelles Programm 0.':'Cockpit: '+d.programName+' (Programm '+d.program+').';
 const programNote=knownProgram&&d.programState&&d.programState!=='Noch kein Wechsel angefordert'?' '+d.programState+'.':'';
 el('programStatus').hidden=knownProgram&&d.program===0;
 el('programStatus').textContent=programLabel+programNote;
}
// END fitness context
function render(d,action){
 if(d.person!==person){person=d.person;dirty=false;limitDirty=false;fill(d);}
 if(action==='calculate'&&d.ok){stages.forEach(i=>el('w'+i).value=d.preview[i]);dirty=true;}
 else if(action==='save'&&d.ok){dirty=false;fill(d);}
 else if(!dirty)fill(d);
 state=d;
 window.renderConnections(d.connection);
 window.renderPersonSwitch?.(d.personSwitch);
 window.setChartPerson?.(d.person>=0?d.person:null);
 window.setTrainingReferences?.({watts:Number.isFinite(d.confirmed)&&d.confirmed>0?d.confirmed:null,wattsLabel:"Soll quittiert",wattLimit:d.wattLimitW,wattLimitLabel:d.wattLimitTemporary?"Wattgrenze (quittiert)":"Wattgrenze (Profil zuletzt gelesen)",pulse:d.program===47?d.cardioTarget:null,pulseLabel:d.cardioTargetAck?"Zielpuls zuletzt quittiert":"Cardio-Profilwert (zuletzt gelesen)"});
 renderFitnessContext(d);
 renderPower(d);
 renderStart(d);
 el('calculate').disabled=!d.canSave;el('save').disabled=!d.canSave;el('discard').disabled=!dirty;
 fields.forEach(f=>f.disabled=!d.canSave);
 el('status').textContent=!d.ok?d.message:action==='calculate'?'Vorschlag berechnet – bei Bedarf anpassen und speichern.':
  action==='save'?'Leistungsstufen gespeichert.':action==='manual'?d.message:d.startBusy?d.startResult:
  d.person<0?'Keine aktuellen Cockpit-Daten.':d.program===47?(d.busy?'Cockpit-Vorgang läuft.':d.message):!d.configured?'Leistungsstufen im Stillstand hinterlegen.':
  dirty?'Änderungen zuerst speichern oder verwerfen.':d.available?d.message:d.busy?'Cockpit-Vorgang läuft.': 'Manuelles Programm 0 und Cockpit-Verbindung prüfen.';
 if(d.ok&&d.message==='Zielleistung quittiert')el('status').textContent='';
}
async function request(action,extra={}){
 if(busy){
  if(action!=='status'&&!posting&&!queued){queued=[action,extra,Date.now()];disabled();}
  return;
 }
 busy=true;posting=action!=='status';if(posting)disabled();
 try{
  const res=await fetch('/fitness/action',{method:'POST',body:new URLSearchParams({token,action,...extra}),cache:'no-store'});
  if(res.status===401){location.assign('/login'); throw Error('Anmeldung abgelaufen');}
  if(![200,409].includes(res.status))throw Error();
  const data=await res.json();
  render(data,action);
 }catch(e){window.renderConnections(null);window.renderPersonSwitch?.(null);window.setChartPerson?.(null);window.setTrainingReferences?.(null);state=null;el('trainingSetup').hidden=false;limitFields.forEach(f=>f.disabled=true);renderFitnessContext(null);renderPower(null);disabled();el('status').textContent='Webverbindung unterbrochen. Last am Cockpit prüfen.';}
 finally{busy=false;posting=false;const next=queued;queued=null;if(state&&next&&Date.now()>=next[2]&&Date.now()-next[2]<=5000)request(next[0],next[1]);}
}
stages.forEach(i=>el('s'+i).onclick=()=>request('stage',{stage:i,person}));
el('manual').onclick=()=>request('manual');
el('start').onclick=()=>{
 if(person>0&&validLimits())request('training-start',{person,limitWatts:el('limitWatts').value,limitPulse:el('limitPulse').value});
};
for(const action of ['minus15','minus','plus','plus15'])el(action).onclick=()=>{
 if(state&&state.adjustmentBase>=0)request(action,{person,program:state.program,base:state.adjustmentBase});
};
el('discard').onclick=()=>{if(state){dirty=false;render(state,'status');}};
el('calculate').onclick=()=>request('calculate',{person,ftp:el('ftp').value||'0'});
el('save').onclick=()=>request('save',{person,ftp:el('ftp').value||'0',...Object.fromEntries(stages.map(i=>['w'+i,el('w'+i).value]))});
// Discard not-yet-sent button actions on backgrounding. Resume with status only.
function refreshOnReturn(){if(!document.hidden)request('status');}
document.addEventListener('visibilitychange',()=>{if(document.hidden)queued=null;else refreshOnReturn();});
window.addEventListener('focus',refreshOnReturn);
window.addEventListener('pageshow',refreshOnReturn);
async function tick(){await request('status');setTimeout(tick,2000);}tick();
</script>)HTML");
    page+="<script src='"+chartScriptUrl()+"'></script></body></html>";
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.send(200,"text/html; charset=utf-8",page);
}
