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
<p class="hint" id="chartRange">Zeit seit Beginn der Anzeige · bis zu 60 Minuten · lokal im Browser</p>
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
<label>Ziel-/Limitpuls (bpm)<input type="number" name="pulse" min="80" max="199" required></label>
<button name="action" value="training-pulse" id="trainingPulseSet" disabled>Pulswert übertragen</button>
</form><p class="hint" id="trainingPulseState" role="status"></p>
<form method="post" action="/control/action" id="trainingLimitsForm">
)HTML");
    page+=tokenField;
    page+=F("<input type='hidden' name='slot'><input type='hidden' name='activeProgram'><input type='hidden' name='snapshot'>"
            "<button type='button' class='secondary' id='trainingLimitsRead' disabled>Limits vom Cockpit lesen</button>"
            "<p class='hint' id='trainingLimitsState' role='status'>0 bedeutet kein Limit. Wirkung der übertragenen Werte noch nicht verifiziert.</p>");
    const char* labels[]={"Leistungsgrenze in W","Pulsgrenze in bpm","Zeitgrenze (Daum-Wert)",
        "Distanzgrenze (Daum-Wert)","Kaloriengrenze in kcal"};
    for (unsigned i=7;i<daum::profileFields;++i) {
        page+="<label>"+String(labels[i-7])+"<input type='number' name='p"+String(i)+"' min='"+String(daum::profileInputMin[i])+
            "' max='"+String(daum::profileInputMax[i])+"' step='"+String(i==7 ? "5" : "1")+"' required></label>";
    }
    page+=F(R"HTML(<button name="action" value="training-limits" id="trainingLimitsSet" disabled>Limits für Training übertragen</button>
</form></details></section>
)HTML");
    page+="<script src='"+trainingScriptUrl()+"'></script>";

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
// The selected person and actual program are bound to each read snapshot.
// No limit transmission is initiated by polling, program changes or page load.
const lf=el('trainingLimitsForm'), pf=el('trainingPulseForm');
const field=(form,name)=>form.elements.namedItem(name);
let trainingContext=null, limitsLoading=false, limitsPosting=false, pendingAttempt=null;
function sameContext(a,b){return !!a&&!!b&&a.person===b.person&&a.program===b.program;}
function snapshotContext(){
 return {person:Number(field(lf,'slot').value),program:Number(field(lf,'activeProgram').value)};
}
function updateTrainingControls(data){
 const context=data?.fresh&&data.run&&data.run.person>=1&&data.run.person<=4 ?
    {person:data.run.person,program:data.run.program}:null;
 if(!sameContext(context,trainingContext)){
  field(lf,'snapshot').value='';
  pf.reset();
  if(context){field(pf,'slot').value=context.person;field(pf,'activeProgram').value=context.program;}
 }
 trainingContext=context;
 const allowed=!!context&&!!data?.canSetPersonControl&&!limitsLoading&&!limitsPosting&&pendingAttempt===null;
 el('trainingPulseSet').disabled=!allowed;
 el('trainingLimitsRead').disabled=!allowed;
 el('trainingLimitsSet').disabled=!allowed||!field(lf,'snapshot').value||!sameContext(context,snapshotContext());
 if(data){
  el('trainingPulseState').textContent=data.personControlState||'';
  if(pendingAttempt!==null&&data.profileAttempt===pendingAttempt){
   el('trainingLimitsState').textContent=data.profileWriteState||'Warte auf Cockpit …';
   if(!data.profileWriteBusy)pendingAttempt=null;
  }else if(pendingAttempt!==null&&data.profileAttempt>pendingAttempt){
   el('trainingLimitsState').textContent='Ein anderer Vorgang wurde gestartet. Limits neu lesen.';
   pendingAttempt=null;
  }
 }
}
async function trainingFetch(url,options){
 const response=await fetch(url,options);
 if(response.status===401){location.assign('/login');throw Error('Anmeldung abgelaufen.');}
 if(!response.ok)throw Error(await response.text());
 return response;
}
el('trainingLimitsRead').addEventListener('click',async()=>{
 if(!trainingContext||limitsLoading||limitsPosting||pendingAttempt!==null)return;
 const expected={...trainingContext};
 limitsLoading=true;field(lf,'snapshot').value='';
 el('trainingLimitsRead').disabled=el('trainingLimitsSet').disabled=el('trainingPulseSet').disabled=true;
 el('trainingLimitsState').textContent='Lese Cockpit-Limits …';
 try{
  const body=new URLSearchParams(new FormData(lf));body.set('action','person-read');
  await trainingFetch('/control/action',{method:'POST',body});
  let d;
  for(let i=0;i<30;i++){
   await new Promise(resolve=>setTimeout(resolve,300));
   d=await (await trainingFetch('/api/diagnostics',{cache:'no-store'})).json();
   if(d.person!==expected.person || d.activeProgram!==expected.program)throw Error('Person oder Programm geändert.');
   if(!d.busy)break;
  }
  if(!d||d.busy||d.personMask!==63||!sameContext(expected,trainingContext))throw Error('Keine vollständigen aktuellen Personendaten.');
  const bytes=d.personData.trim().split(/\s+/);
  if(bytes.length!==96||bytes.some(x=>!/^[0-9a-f]{2}$/i.test(x)))throw Error('Ungültiger Datenblock.');
  const raw=bytes.slice(8,20);
  for(let i=7;i<12;i++)field(lf,'p'+i).value=parseInt(raw[i],16)*(i===7?5:1);
  field(lf,'slot').value=expected.person;field(lf,'activeProgram').value=expected.program;
  field(lf,'snapshot').value=raw.join(' ').toUpperCase();
  el('trainingLimitsState').textContent='Limits gelesen. Änderungen können jetzt temporär übertragen werden.';
 }catch(e){el('trainingLimitsState').textContent=e.message||'Lesen fehlgeschlagen.';}
 finally{limitsLoading=false;await refreshLive();}
});
lf.addEventListener('submit',async event=>{
 event.preventDefault();
 if(limitsPosting||limitsLoading||pendingAttempt!==null||!sameContext(trainingContext,snapshotContext())||!field(lf,'snapshot').value)return;
 const body=new URLSearchParams(new FormData(lf));body.set('action','training-limits');
 limitsPosting=true;field(lf,'snapshot').value='';
 el('trainingLimitsRead').disabled=el('trainingLimitsSet').disabled=el('trainingPulseSet').disabled=true;
 el('trainingLimitsState').textContent='Übertragung angefordert …';
 try{
  const response=await trainingFetch('/control/action',{method:'POST',body});
  if(response.status!==202)throw Error('Übertragung nicht bestätigt.');
  pendingAttempt=Number(response.headers.get('X-Profile-Attempt'));
  el('trainingLimitsState').textContent='Vorgemerkt, warte auf Quittierung …';
 }catch(e){el('trainingLimitsState').textContent=e.message||'Übertragung fehlgeschlagen.';}
 finally{limitsPosting=false;await refreshLive();}
});

// Browser-only history. Timestamps are monotonic; missing values break each line.
const samples=[], minute=60000, maxWindow=60*minute, maxSamples=1801;
const curves=[
 {key:'watts',toggle:'showWatts',axis:'left',color:'--accent'},
 {key:'pulse',toggle:'showPulse',axis:'right',color:'--pulse-line'},
 {key:'rpm',toggle:'showRpm',axis:'right',color:'--green'}
];
let chartStart=null, previousRun=null;
function chartSample(data,now=performance.now()){
 const run=data && data.fresh && data.run ? data.run : null;
 if(run && previousRun && (run.person!==previousRun.person || run.seconds+2<previousRun.seconds)){
  samples.length=0; chartStart=null;
 }
 if(run) previousRun={person:run.person,seconds:run.seconds};
 if(chartStart===null && data && data.fresh) chartStart=now;
 if(chartStart===null){drawChart(now); return;}
 const sample={at:now};
 for(const c of curves) sample[c.key]=data && data.fresh && Number.isFinite(data[c.key]) && data[c.key]>=0 ? data[c.key]:null;
 samples.push(sample);
 while(samples.length>maxSamples || (samples.length && samples[0].at<now-maxWindow)) samples.shift();
 drawChart(now);
}
function chartDomain(now){
 const elapsed=chartStart===null?0:Math.max(0,now-chartStart);
 const span=([5,15,30,60].find(m=>elapsed<=m*minute)||60)*minute;
 const start=Math.max(0,elapsed-span);
 return {start,end:start+span,span};
}
function drawChart(now=performance.now()){
 const canvas=el('trainingChart'),ctx=canvas.getContext('2d');
 if(!ctx) return;
 const width=canvas.clientWidth,height=canvas.clientHeight;
 if(width<100 || height<100) return;
 const dpr=Math.min(2,window.devicePixelRatio||1);
 canvas.width=Math.round(width*dpr); canvas.height=Math.round(height*dpr);
 ctx.setTransform(dpr,0,0,dpr,0,0);
 const style=getComputedStyle(canvas), color=k=>style.getPropertyValue(k).trim();
 const left=40,right=width-40,top=22,bottom=height-28;
 if(right<=left) return;
 const domain=chartDomain(now);
 const visible=curves.filter(c=>el(c.toggle).checked);
 const t=p=>p.at-chartStart;
 const maxFor=(axis,min)=>{
  let max=min;
  for(const p of samples) if(t(p)>=domain.start && t(p)<=domain.end)
   for(const c of visible) if(c.axis===axis && p[c.key]!==null) max=Math.max(max,p[c.key]);
  return Math.ceil(max/100)*100;
 };
 const leftMax=maxFor('left',100),rightMax=maxFor('right',200);
 const y=(v,max)=>bottom-v/max*(bottom-top),x=v=>left+(v-domain.start)/domain.span*(right-left);
 ctx.font='12px system-ui'; ctx.lineWidth=1; ctx.strokeStyle=color('--line'); ctx.fillStyle=color('--muted');
 ctx.textAlign='left'; ctx.fillText('W',4,12);
 ctx.textAlign='right'; ctx.fillText('bpm / U/min',width-2,12);
 for(let i=0;i<=4;i++){
  const yy=y(i,4);
  ctx.beginPath();ctx.moveTo(left,yy);ctx.lineTo(right,yy);ctx.stroke();
  ctx.textAlign='right';ctx.fillText(String(leftMax*i/4),left-5,yy+4);
  ctx.textAlign='left';ctx.fillText(String(rightMax*i/4),right+5,yy+4);
 }
 const step=({5:1,15:3,30:5,60:10})[domain.span/minute]*minute;
 for(let at=Math.ceil(domain.start/step)*step;at<=domain.end;at+=step){
  const xx=x(at);ctx.beginPath();ctx.moveTo(xx,top);ctx.lineTo(xx,bottom);ctx.stroke();
  ctx.textAlign=xx-left<18?'left':right-xx<18?'right':'center';
  ctx.fillText(Math.round(at/minute)+' min',xx,height-5);
 }
 ctx.save();ctx.beginPath();ctx.rect(left,top,right-left,bottom-top);ctx.clip();
 for(const c of visible){
  const max=c.axis==='left'?leftMax:rightMax;
  ctx.strokeStyle=color(c.color);ctx.fillStyle=color(c.color);ctx.lineWidth=2;
  let previous=null;
  ctx.beginPath();
  for(const p of samples){
   const value=p[c.key],at=t(p);
   if(value===null || at<domain.start || at>domain.end){previous=null;continue;}
   const xx=x(at), yy=y(value,max);
   if(previous===null || p.at-previous>5000){ctx.moveTo(xx,yy);ctx.lineTo(xx+.6,yy);}
   else ctx.lineTo(xx,yy);
   previous=p.at;
  }
  ctx.stroke();
 }
 ctx.restore();
}
for(const c of curves) el(c.toggle).addEventListener('change',()=>drawChart());
window.addEventListener('resize',()=>drawChart());
drawChart();
async function refreshLive(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});
  if(response.status===401){location.assign('/login'); return;}
  if(!response.ok) throw Error();
  const data=await response.json(), run=data.run;
  chartSample(data);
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
  chartSample(null);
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
