#pragma once
// Internal module included within the application namespace.
String programMark(unsigned n) {
    const char* mark=daumProgramMark(n);
    return *mark ? String(mark) : String(n);
}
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
<p class="hint">Wechsel im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.</p></form></section>
<script>
const el=id=>document.getElementById(id);
const select=el('programSelect');
function describeProgram(){
 const option=select.selectedOptions[0];
 el('programMark').textContent=option.dataset.mark;
 el('programDescription').textContent=option.dataset.description;
}
select.addEventListener('change',describeProgram); describeProgram();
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
  el('programSelect').form.querySelector('button').disabled=!data.canSelectProgram;
 }catch(e){
  chartSample(null);
  for(const id of ['liveWatts','liveRpm','livePulse','liveSpeed','liveGear','liveDistance','liveTime','livePerson','liveEnergy','liveRealEnergy','currentProgram']) el(id).textContent='—';
  el('liveState').textContent='Webverbindung unterbrochen';
  el('controlSource').textContent='Steuerstatus unbekannt';
  select.form.querySelector('button').disabled=true;
 }
}
async function tick(){if(!document.hidden) await refreshLive(); setTimeout(tick,2000);}
tick();
</script>)HTML");
    dashboardEnd(page);
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Cache-Control","no-store");
    portalWeb.sendHeader("Server-Timing","build;dur="+String(uint32_t(millis()-pageStarted)));
    portalWeb.send(200,"text/html; charset=utf-8",page);
}

