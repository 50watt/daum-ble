#pragma once
// Internal module included within the application namespace.
String programMark(unsigned n) {
    const char* mark=daumProgramMark(n);
    return *mark ? String(mark) : String(n);
}
String trainingScriptUrl();
void controlPage() {
    if (!controlAuthorized()) return;
    const uint32_t pageStarted=millis();
    if (!controlToken.length()) controlToken=randomHex(16);
    const auto st=webControlStatus();
    String page=dashboardStart(false);
    page.reserve(24000);
    page+=F(R"HTML(<div class="trainingHead"><div><div class="hint">Aktive Person</div><div class="personName" id="livePerson">—</div><div class="hint" id="personSlot"></div></div><span class="badge" id="trainingState">Status unbekannt</span></div>
<section class="card programCard">
<div class="programHead"><div><div class="hint">Aktuelles Programm <span id="currentMark"></span></div><h2 id="currentProgram">—</h2><p class="hint" id="currentDescription"></p></div></div>
<div class="programOptions" id="programOptions">
<div id="pulseOption" hidden><span class="hint" id="pulseOptionLabel">Cardio (Profil)</span><strong id="pulseOptionValue">—</strong><span class="hint" id="pulseOptionNote"></span></div>
<div id="rpmOption" hidden><span class="hint">Drehzahl (Profil)</span><strong id="rpmOptionValue">—</strong></div>
<div id="wattOption" hidden><span class="hint">Sollleistung quittiert</span><strong id="wattOptionValue">—</strong></div>
<div><span class="hint" id="wattLimitLabel">Wattgrenze (Profil)</span><strong id="wattLimitValue">—</strong></div>
<div><span class="hint">Pulsgrenze (Profil)</span><strong id="pulseLimitValue">—</strong></div>
</div>
<p class="hint" id="programOptionHint">Programm wird gelesen …</p><p class="hint" id="manualFitnessLink" hidden><a href="/fitness">Leistung und Trainingslimits in Fitness+ einstellen</a></p>
<p class="hint" id="controlSource"></p>
<details id="pulseSettings" hidden><summary>Zielpuls einstellen</summary>
<form method="post" action="/control/action" id="trainingPulseForm">
)HTML");
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    page+=tokenField;
    page+=F(R"HTML(<input type="hidden" name="slot"><input type="hidden" name="activeProgram">
<label>Zielpuls (bpm)<input type="number" name="pulse" min="80" max="199" inputmode="numeric" required></label>
<button name="action" value="training-pulse" id="trainingPulseSet" disabled>Pulswert übertragen</button>
</form><p class="hint" id="trainingPulseState" role="status"></p><p class="hint">Nur im Stillstand. Quittierung ist keine Messung des aktiven Zielpulses.</p>
</details>
<details id="programChooser"><summary>Programm wechseln</summary>
<form method="post" action="/control/action" id="programForm">
)HTML");
    page+=tokenField;
    page+=F("<label>Kategorie<select id='programGroup'><option value='all'>Alle Programme</option>");
    for (unsigned g=0;g<unsigned(DaumProgramGroup::Count);++g)
        page+="<option value='"+String(g)+"'>"+daumProgramGroupLabel(DaumProgramGroup(g))+"</option>";
    page+=F("</select></label><label>Trainingsprogramm<select name='program' id='programSelect' required>");
    for (unsigned g=0;g<unsigned(DaumProgramGroup::Count);++g) {
        page+="<optgroup label='"+String(daumProgramGroupLabel(DaumProgramGroup(g)))+"' data-group='"+String(g)+"'>";
        for (unsigned n=0;n<80;++n) {
            if (!selectableDaumProgram(n) || unsigned(daumProgramGroup(n))!=g) continue;
            const auto program=daumProgram(n);
            page+="<option value='"+String(n)+"' data-mark='"+programMark(n)+"' data-description='"+program.description+"' data-focus='"+daumProgramFocus(n)+"'";
            if (st.fresh && st.program==n) page+=" selected";
            page+=String(">")+program.name+" ("+programMark(n)+")</option>";
        }
        page+=F("</optgroup>");
    }
    page+=F(R"HTML(</select></label><p class="hint" id="programDescription"></p>
<button name="action" value="program" id="programSwitch" disabled>Programm übernehmen</button>
<p class="hint" id="programChangeHint">Wechsel nur im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.</p>
<p class="hint"><a href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=24" target="_blank" rel="noopener">Programmübersicht in der Daum-Anleitung</a></p></form></details>
<p class="hint" id="programState" role="status"></p>
</section>
<div class="metrics trainingMetrics" aria-live="off" id="trainingMetrics">
<div class="card metric" id="metricWatts"><div class="label">Leistung</div><div class="value"><span id="liveWatts">—</span> <small>W</small></div></div>
<div class="card metric" id="metricRpm"><div class="label">Kadenz</div><div class="value"><span id="liveRpm">—</span> <small>U/min</small></div></div>
<div class="card metric" id="metricPulse"><div class="label">Puls</div><div class="value"><span id="livePulse">—</span> <small>bpm</small></div></div>
</div>
<div class="trainingSecondary" id="trainingSecondary">
<div class="card metric"><div class="label">Trainingszeit</div><div class="value" id="liveTime">—</div></div>
<div class="card metric"><div class="label">Distanz</div><div class="value" id="liveDistance">—</div></div>
<div class="card metric" id="metricSpeed"><div class="label">Geschwindigkeit</div><div class="value"><span id="liveSpeed">—</span> <small>km/h</small></div></div>
<div class="card metric" id="metricGear" hidden><div class="label">Gang</div><div class="value" id="liveGear">—</div></div>
</div>
<section class="card" style="margin-top:12px">
<h2>Trainingsverlauf</h2>
<div style="display:flex;gap:12px 20px;flex-wrap:wrap" aria-label="Messkurven auswählen">
<label class="check" style="color:var(--accent)"><input id="showWatts" type="checkbox" checked> Leistung (W)</label>
<label class="check" style="color:var(--pulse-line)"><input id="showPulse" type="checkbox" checked> Puls (bpm)</label>
<label class="check" style="color:var(--green)"><input id="showRpm" type="checkbox" checked> Kadenz (U/min)</label>
</div>
<canvas id="trainingChart" width="640" height="240" style="width:100%;height:240px;display:block" role="img" aria-label="Trainingsverlauf mit Leistung links, Puls und Trittfrequenz rechts"></canvas>
<p class="hint" id="chartReferences" hidden></p>
<p class="hint" id="chartRange">Trainingsverlauf wird geladen …</p>
</section>
<details class="card trainingMore"><summary>Weitere Messwerte</summary><div class="trainingSecondary">
<div class="metric"><div class="label">Arbeit</div><div class="value" id="liveEnergy">—</div></div>
<div class="metric"><div class="label">Reale Arbeit</div><div class="value" id="liveRealEnergy">—</div></div>
<div class="metric"><div class="label">Gang</div><div class="value" id="liveGearMore">—</div></div>
</div></details><p class="hint" id="liveState" role="status">Live-Daten werden geladen …</p>
)HTML");
    page+="<script src='"+trainingScriptUrl()+"'></script><script src='"+chartScriptUrl()+"'></script>";
    dashboardEnd(page);
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.send(200,"text/html; charset=utf-8",page);
}

static const char trainingScript[] PROGMEM=R"JS(
const el=id=>document.getElementById(id);
const select=el('programSelect'),group=el('programGroup'),pf=el('trainingPulseForm');
const field=(form,name)=>form.elements.namedItem(name);
const groups=Array.from(select.children).map(n=>n.cloneNode(true));
const catalogue=new Map(groups.flatMap(g=>Array.from(g.children).map(o=>[Number(o.value),o])));
let trainingContext=null, latestStatus=null, selecting=false;
function describeProgram(){
 const o=select.selectedOptions[0];
 el('programDescription').textContent=o?.dataset.description||'';
 el('programSwitch').disabled=!latestStatus?.canSelectProgram||!o||Number(o.value)===latestStatus.run?.program;
}
function filterPrograms(value,preferred){
 select.replaceChildren(...groups.filter(g=>value==='all'||g.dataset.group===value).map(g=>g.cloneNode(true)));
 if(preferred!=null&&Array.from(select.options).some(o=>Number(o.value)===preferred))select.value=String(preferred);
 describeProgram();
}
group.addEventListener('change',()=>{selecting=true;filterPrograms(group.value,latestStatus?.run?.program);});
select.addEventListener('change',()=>{selecting=true;describeProgram();});
function valueWithUnit(n,unit){return Number.isFinite(n)?n+' '+unit:'—';}
function limitValue(n,unit){return n===0?'Kein Limit':valueWithUnit(n,unit);}
function renderProgram(data){
 const run=data?.fresh?data.run:null,t=data?.training||{},n=run?.program,o=catalogue.get(n);
 const context=run?run.person+':'+n:null;
 if(context!==trainingContext){
  trainingContext=context;selecting=false;group.value='all';filterPrograms('all',n);
  pf.reset();field(pf,'slot').value=run?.person??'';field(pf,'activeProgram').value=n??'';
  el('pulseSettings').open=false;
 }
 if(!selecting&&run&&catalogue.has(n))select.value=String(n);
 latestStatus=data;describeProgram();
 el('programGroup').disabled=!data?.canSelectProgram;select.disabled=!data?.canSelectProgram;
 el('programChangeHint').textContent=!run?'Keine aktuellen Cockpit-Daten.':!t.stationary?'Zum Programmwechsel zuerst aufhören zu treten.':!data.canSelectProgram?'Cockpit-Vorgang läuft oder Schreibzugriff nicht verfügbar.':'Wechsel im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.';
 el('currentMark').textContent=run&&data.programMark?'· '+data.programMark:'';
 el('currentProgram').textContent=run?(data.programName||'Programm '+n):'—';
 el('currentDescription').textContent=run?o?.dataset.description||'':'';
 const cardio=n===47, rpm=n===48||n===50||n===51, manual=n===0;
 el('manualFitnessLink').hidden=!manual;
 el('pulseOption').hidden=!cardio;el('rpmOption').hidden=!rpm;el('wattOption').hidden=!(manual&&Number.isFinite(t.confirmedW));
 const pulseAck=cardio&&Number.isFinite(t.lastPulseAck);
 el('pulseOptionLabel').textContent=pulseAck?'Zielpuls zuletzt quittiert':'Cardio-Zielpuls (Profil)';
 el('pulseOptionValue').textContent=valueWithUnit(pulseAck?t.lastPulseAck:t.profileCardioBpm,'bpm');
 el('pulseOptionNote').textContent=pulseAck?'Aktuellen Wert am Cockpit prüfen.':'Profilwert, kein aktiver Sollwert bestätigt.';
 el('rpmOptionValue').textContent=valueWithUnit(t.profileRpm,'U/min');
 el('wattOptionValue').textContent=valueWithUnit(t.confirmedW,'W');
 const temp=data?.ftmsLimits?.temporaryLimitW;
 const tempKnown=manual&&Number.isFinite(temp);
 el('wattLimitLabel').textContent=tempKnown?'Watt-Limit quittiert':'Wattgrenze (Profil)';
 el('wattLimitValue').textContent=limitValue(tempKnown?temp:t.profileLimitW,'W');
 el('pulseLimitValue').textContent=limitValue(t.profileLimitBpm,'bpm');
 el('pulseSettings').hidden=!cardio;
 el('trainingPulseSet').disabled=!cardio||!run||run.person<1||!data?.canSetPersonControl;
 el('trainingPulseState').textContent=cardio?(t.pulseState||''):'';
 const input=field(pf,'pulse');
 if(!input.value&&cardio&&Number.isFinite(pulseAck?t.lastPulseAck:t.profileCardioBpm)) input.value=pulseAck?t.lastPulseAck:t.profileCardioBpm;
 el('programOptionHint').textContent=!run?'Keine aktuellen Cockpit-Daten.':
  cardio?'Zielpuls im Stillstand änderbar. Grenzwerte sind Profilwerte, keine Rücklesung temporärer Limits.':
  manual?'Leistung über Cockpit, kompatible App oder Fitness+ einstellen. Temporäre Limits über Fitness+.':
  rpm?'Drehzahl am Cockpit einstellen. Profilwert nur lesbar.':'Programmeinstellungen am Cockpit bedienen. Profilgrenzen sind gespeicherte Vorgaben.';
 const focus=run?o?.dataset.focus:'';
 const primary=el('trainingMetrics'),secondary=el('trainingSecondary'),speed=el('metricSpeed'),gear=el('metricGear');
 if(focus==='speed'){
  if(speed.parentElement!==primary)primary.prepend(speed);
  gear.hidden=false;
 }else{
  if(speed.parentElement!==secondary)secondary.insertBefore(speed,gear);
  gear.hidden=true;
 }
 const keys={watts:'Watts',rpm:'Rpm',pulse:'Pulse',speed:'Speed'};
 for(const [key,name] of Object.entries(keys)) {
  const tile=el('metric'+name),active=focus===key;tile.dataset.focus=String(active);
  tile.style.order=active?'-1':'0';
 }
 window.setTrainingReferences?.(run?{watts:manual?t.confirmedW:null,wattsLabel:'Soll quittiert',pulse:cardio?(pulseAck?t.lastPulseAck:t.profileCardioBpm):null,pulseLabel:pulseAck?'Zielpuls zuletzt quittiert':'Cardio-Profilwert'}:null);
}
function renderLive(data){
 const run=data?.fresh?data.run:null;
 window.renderConnections(data);
 renderProgram(data);
 const t=data?.training;
 el('livePerson').textContent=run?(run.person===0?'Gast':(data.personLabel||'Person '+run.person)):'—';
 el('personSlot').textContent=run&&run.person>0?'Person '+run.person:'';
 el('trainingState').textContent=!run?'Status unbekannt':t?.stationary===true?'Stillstand':(data.invalidFields&2)?'Bewegungsstatus unklar':'Nicht im Stillstand';
 el('trainingState').classList.toggle('good',!!run);
 el('controlSource').textContent=!run?'Steuerstatus unbekannt':data.ble.webControlled?'Fitness+-Steuerung aktiv':data.ble.controlled?'Via App gesteuert':'Cockpit-Steuerung';
 for(const [id,key] of [['liveWatts','watts'],['liveRpm','rpm'],['livePulse','pulse'],['liveSpeed','speed']])el(id).textContent=run?(data[key]??'—'):'—';
 el('liveGear').textContent=el('liveGearMore').textContent=run?(run.gear??'—'):'—';
 el('liveDistance').textContent=run?(run.distance/10).toFixed(1)+' km':'—';
 el('liveTime').textContent=run?Math.floor(run.seconds/60)+':'+String(run.seconds%60).padStart(2,'0'):'—';
 el('liveEnergy').textContent=run?(run.energy/10).toFixed(1)+' kJ':'—';
 el('liveRealEnergy').textContent=run&&run.realEnergy!=null?(run.realEnergy/10).toFixed(1)+' kJ':'—';
 el('liveState').textContent=run?(data.invalidFields?'Einzelne Messwerte ungültig':''):(data?'Keine frischen Cockpit-Daten':'Webverbindung unterbrochen');
 el('programState').textContent=run&&data.programState!=='Noch kein Wechsel angefordert'?(data.programState||''):'';
}
let pending=false,liveExpiry;
async function refreshLive(){
 if(pending||document.hidden)return;
 pending=true;
 const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),4500);
 try{
  const response=await fetch('/api/status?training=1',{cache:'no-store',signal:controller.signal});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error();
  renderLive(await response.json());
  clearTimeout(liveExpiry);liveExpiry=setTimeout(()=>renderLive(null),6500);
 }catch(e){clearTimeout(liveExpiry);renderLive(null);}
 finally{clearTimeout(timeout);pending=false;}
}
document.addEventListener('visibilitychange',()=>{if(!document.hidden){renderLive(null);refreshLive();}});
async function tick(){await refreshLive();setTimeout(tick,2000);}
renderLive(null);tick();
)JS";
const String& trainingScriptVersion() {
    static const String version=assetVersion(trainingScript,sizeof(trainingScript)-1);
    return version;
}
String trainingScriptUrl() { return assetUrl("training.js",trainingScriptVersion()); }
void trainingScriptAsset() {
    sendWebAsset("application/javascript; charset=utf-8",trainingScript,sizeof(trainingScript)-1,trainingScriptVersion());
}
