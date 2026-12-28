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
    page.reserve(20000);
    page+=F(R"HTML(<h2 class="section">Live-Training</h2>
<div class="metrics" aria-live="off">
<div class="card metric"><div class="label">Leistung</div><div class="value"><span id="liveWatts">—</span> W</div></div>
<div class="card metric"><div class="label">Trittfrequenz</div><div class="value"><span id="liveRpm">—</span> U/min</div></div>
<div class="card metric"><div class="label">Puls</div><div class="value"><span id="livePulse">—</span> bpm</div></div>
<div class="card metric"><div class="label">Geschwindigkeit</div><div class="value"><span id="liveSpeed">—</span> km/h</div></div>
<div class="card metric"><div class="label">Distanz</div><div class="value" id="liveDistance">—</div></div>
<div class="card metric"><div class="label">Trainingszeit</div><div class="value" id="liveTime">—</div></div>
<div class="card metric"><div class="label">Gang</div><div class="value" id="liveGear">—</div></div>
<div class="card metric"><div class="label">Person</div><div class="value" id="livePerson">—</div></div>
<div class="card metric"><div class="label">Arbeit</div><div class="value" id="liveEnergy">—</div></div>
<div class="card metric"><div class="label">Reale Arbeit</div><div class="value" id="liveRealEnergy">—</div></div>
</div>
<section class="card" style="margin-top:12px">
<h2>Trainingsverlauf</h2>
<div style="display:flex;gap:12px 20px;flex-wrap:wrap" aria-label="Messkurven auswählen">
<label class="check" style="color:var(--accent)"><input id="showWatts" type="checkbox" checked> Leistung (W)</label>
<label class="check" style="color:var(--pulse-line)"><input id="showPulse" type="checkbox" checked> Puls (bpm)</label>
<label class="check" style="color:var(--green)"><input id="showRpm" type="checkbox" checked> Trittfrequenz (U/min)</label>
</div>
<canvas id="trainingChart" width="640" height="240" style="width:100%;height:240px;display:block" role="img" aria-label="Trainingsverlauf mit Leistung links, Puls und Trittfrequenz rechts"></canvas>
<p class="hint" id="chartRange">Trainingsverlauf wird geladen …</p>
</section>
<p class="hint" id="controlSource">Steuerstatus wird geladen …</p><p class="hint" id="liveState">Live-Daten werden geladen …</p>
<h2 class="section">Trainingsprogramm</h2><section class="card">
<p>Aktuell: <strong id="currentProgram">—</strong></p>
<p class="hint" id="programState" role="status"></p>
<form method="post" action="/control/action">
)HTML");
    page+="<input type='hidden' name='token' value='"+controlToken+"'>";
    page+=F("<label>Trainingsprogramm auswählen<select name='program' id='programSelect' required>");
    for (unsigned n=0;n<80;++n) {
        if (!selectableDaumProgram(n)) continue;
        const auto program=daumProgram(n);
        page+="<option value='"+String(n)+"' data-mark='"+programMark(n)+"' data-description='"+program.description+"'";
        if (st.fresh && st.program==n) page+=" selected";
        page+=">"+String(programMark(n))+" · "+program.name+"</option>";
    }
    page+=F("</select></label><p><strong id='programMark'></strong> <span id='programDescription'></span></p>"
            "<button name='action' value='program'");
    if (!st.fresh || st.pedalling || st.busy) page+=" disabled";
    page+=F(R"HTML(>Trainingsprogramm wechseln</button>
<p class="hint"><a href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=24" target="_blank" rel="noopener">Programmübersicht in der Daum-Anleitung</a></p>
<p class="hint">Wechsel im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.</p></form>
<details><summary>Temporäre Trainingsvorgaben</summary>
<p class="hint">Programm zuerst auswählen. Vorgaben werden nicht im Personenprofil gespeichert. Wirkung am Cockpit prüfen. Kein automatischer Trainingsstart.</p>
<form method="post" action="/control/action" id="trainingPulseForm">
)HTML");
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    page+=tokenField;
    page+=F(R"HTML(<input type="hidden" name="slot"><input type="hidden" name="activeProgram">
<label>Zielpuls (bpm)<input type="number" name="pulse" min="80" max="199" required></label>
<button name="action" value="training-pulse" id="trainingPulseSet" disabled>Pulswert übertragen</button>
</form><p class="hint" id="trainingPulseState" role="status"></p>
<p class="hint">Watt- und Pulsgrenze für ein neues Training unter <a href="/fitness">Fitness+</a> einstellen.</p>
</details></section>
)HTML");
    page+="<script src='"+trainingScriptUrl()+"'></script><script src='"+chartScriptUrl()+"'></script>";

    dashboardEnd(page);
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.send(200,"text/html; charset=utf-8",page);
}


static const char trainingScript[] PROGMEM=R"JS(
const el=id=>document.getElementById(id);
const select=el('programSelect');
function describeProgram(){
 const option=select.selectedOptions[0];
 el('programMark').textContent=option.dataset.mark;
 el('programDescription').textContent=option.dataset.description;
}
select.addEventListener('change',describeProgram); describeProgram();
// The target-pulse command remains separate from the Fitness+ limit setup.
const pf=el('trainingPulseForm');
const field=(form,name)=>form.elements.namedItem(name);
let trainingContext=null;
function updateTrainingControls(data){
 const context=data?.fresh&&data.run&&data.run.person>=1&&data.run.person<=4 ?
    {person:data.run.person,program:data.run.program}:null;
 if(!context||!trainingContext||context.person!==trainingContext.person||context.program!==trainingContext.program){
  pf.reset();
  if(context){field(pf,'slot').value=context.person;field(pf,'activeProgram').value=context.program;}
 }
 trainingContext=context;
 el('trainingPulseSet').disabled=!context||!data?.canSetPersonControl;
 el('trainingPulseState').textContent=data?.personControlState||'';
}

async function refreshLive(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
  const data=await response.json(), run=data.run;
  el('controlSource').textContent=data.ble.webControlled?'Fitness+-Steuerung aktiv':data.ble.controlled?'Via App gesteuert':'Keine App hat die FTMS-Steuerung';
  for(const [id,key] of [['liveWatts','watts'],['liveRpm','rpm'],['livePulse','pulse'],['liveSpeed','speed']])
   el(id).textContent=data[key]===null?'—':data[key];
  el('liveGear').textContent=run?(run.gear??'—'):'—';
  el('liveDistance').textContent=run?(run.distance/10).toFixed(1)+' km':'—';
  el('liveTime').textContent=run?Math.floor(run.seconds/60)+':'+String(run.seconds%60).padStart(2,'0'):'—';
  el('livePerson').textContent=run?(run.person===0?'Gast':(data.personLabel || 'Person '+run.person)):'—';
  el('liveEnergy').textContent=run?(run.energy/10).toFixed(1)+' kJ':'—';
  el('liveRealEnergy').textContent=run && run.realEnergy!==null?(run.realEnergy/10).toFixed(1)+' kJ':'—';
  el('liveState').textContent=data.fresh?(data.invalidFields?'Einzelne Messwerte ungültig':'Cockpit-Daten aktuell'):'Keine frischen Cockpit-Daten';
  el('currentProgram').textContent=run && data.programName?(data.programMark ? data.programMark+' · ' : '')+data.programName:'—';
  el('programState').textContent=data.programState;
  updateTrainingControls(data);
  el('programSelect').form.querySelector('button').disabled=!data.canSelectProgram;
 }catch(e){
  updateTrainingControls(null);
  for(const id of ['liveWatts','liveRpm','livePulse','liveSpeed','liveGear','liveDistance','liveTime','livePerson','liveEnergy','liveRealEnergy','currentProgram']) el(id).textContent='—';
  el('liveState').textContent='Webverbindung unterbrochen';
  el('controlSource').textContent='Steuerstatus unbekannt';
  select.form.querySelector('button').disabled=true;
 }
}
async function tick(){if(!document.hidden) await refreshLive(); setTimeout(tick,2000);}
tick();
)JS";
const String& trainingScriptVersion() {
    static const String version=assetVersion(trainingScript,sizeof(trainingScript)-1);
    return version;
}
String trainingScriptUrl() { return assetUrl("training.js",trainingScriptVersion()); }
void trainingScriptAsset() {
    sendWebAsset("application/javascript; charset=utf-8",trainingScript,sizeof(trainingScript)-1,trainingScriptVersion());
}
