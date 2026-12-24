#pragma once
// Internal module included within the application namespace.
String programMark(unsigned n) {
    const char* mark=daumProgramMark(n);
    return *mark ? String(mark) : String(n);
}
void controlPage() {
    if (!controlAuthorized()) return;
    if (!controlToken.length()) controlToken=randomHex(16);
    const auto st=webControlStatus();
    String page=dashboardStart(false);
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
<div class="label">Leistungsverlauf · letzte 5 Minuten</div>
<canvas id="powerChart" width="640" height="180" style="width:100%;height:auto;display:block" role="img" aria-label="Leistungsverlauf in Watt"></canvas>
<p class="hint">Messwerte seit Öffnen dieser Seite. Der Verlauf wird im Browser gehalten.</p>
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
// Browser-only history. Missing readings leave gaps in the chart.
const powerSamples=[];
function drawPower(value){
 const now=Date.now();
 powerSamples.push([now,Number.isFinite(value)?value:null]);
 while(powerSamples.length && powerSamples[0][0]<now-300000) powerSamples.shift();
 const canvas=el('powerChart'), ctx=canvas.getContext('2d');
 if(!ctx) return;
 const left=45, top=12, right=630, bottom=150;
 const max=Math.max(100,Math.ceil(Math.max(0,...powerSamples.map(p=>p[1]??0))/50)*50);
 ctx.clearRect(0,0,640,180); ctx.font='12px system-ui'; ctx.lineWidth=1;
 ctx.strokeStyle='#cbd5e1'; ctx.fillStyle='#526477';
 for(let i=0;i<=4;i++){
  const y=bottom-(bottom-top)*i/4;
  ctx.beginPath(); ctx.moveTo(left,y); ctx.lineTo(right,y); ctx.stroke();
  ctx.fillText(Math.round(max*i/4)+' W',1,y+4);
 }
 ctx.fillText('−5 min',left,171); ctx.fillText('Jetzt',right-32,171);
 ctx.strokeStyle='#1769d2'; ctx.lineWidth=2; ctx.beginPath();
 let previous=null;
 for(const [at,w] of powerSamples){
  if(w===null){previous=null; continue;}
  const x=right-(now-at)/300000*(right-left), y=bottom-Math.max(0,w)/max*(bottom-top);
  if(previous===null || at-previous>5000) ctx.moveTo(x,y); else ctx.lineTo(x,y);
  previous=at;
 }
 ctx.stroke();
}
async function refreshLive(){
 try{
  const response=await fetch('/api/status',{cache:'no-store'});
  if(!response.ok) throw Error();
  const data=await response.json(), run=data.run;
  drawPower(data.fresh ? data.watts : null);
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
  drawPower(null);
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
    portalWeb.send(200,"text/html; charset=utf-8",page);
}

