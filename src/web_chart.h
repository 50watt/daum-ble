#pragma once
// Shared read-only chart for the training and Fitness+ pages.
static const char chartScript[] PROGMEM=R"JS(
(()=>{
const el=id=>document.getElementById(id);
const samples=[], minute=60000, maxWindow=60*minute, maxSamples=1800;
const curves=[
 {key:'watts',toggle:'showWatts',axis:'left',color:'--accent'},
 {key:'pulse',toggle:'showPulse',axis:'right',color:'--pulse-line'},
 {key:'rpm',toggle:'showRpm',axis:'right',color:'--green'}
];
let boot='',generation=-1,cursor=0, references=null;
function chartTickStep(span,width,labelWidth=60){
 const base=({5:1,15:3,30:5,60:10})[span/minute]*minute;
 const capacity=Math.max(1,Math.floor(width/Math.max(1,labelWidth)));
 return base*Math.max(1,Math.ceil(span/base/capacity));
}
function referenceLines(refs){
 return [{key:'watts',axis:'left',color:'--accent',label:refs?.wattsLabel,value:refs?.watts},{key:'watts',axis:'left',color:'--limit-line',label:refs?.wattLimitLabel||'Wattgrenze',value:refs?.wattLimit,dash:[3,3]},{key:'pulse',axis:'right',color:'--pulse-line',label:refs?.pulseLabel,value:refs?.pulse}].filter(r=>Number.isFinite(r.value)&&r.value>0);
}
function mergeHistory(data){
 if(data.boot!==boot || data.generation!==generation || data.start!==cursor) samples.length=0;
 boot=data.boot;generation=data.generation;cursor=data.next;
 for(const [seconds,watts,pulse,rpm] of data.points) samples.push({at:seconds*1000,watts,pulse,rpm});
 const last=samples.length?samples[samples.length-1].at:0;
 while(samples.length>maxSamples || (samples.length && samples[0].at<last-maxWindow)) samples.shift();
}
function chartDomain(now){
 const elapsed=Math.max(0,now);
 const span=([5,15,30,60].find(m=>elapsed<=m*minute)||60)*minute;
 const start=Math.max(0,elapsed-span);
 return {start,end:start+span,span};
}
function drawChart(now=samples.length?samples[samples.length-1].at:0){
 const canvas=el('trainingChart'),ctx=canvas.getContext('2d');
 if(!ctx) return;
 const width=canvas.clientWidth,height=canvas.clientHeight;
 if(width<100 || height<100) return;
 const dpr=Math.min(3,window.devicePixelRatio||1);
 const bw=Math.round(width*dpr),bh=Math.round(height*dpr);
 if(canvas.width!==bw)canvas.width=bw;if(canvas.height!==bh)canvas.height=bh;
 ctx.setTransform(bw/width,0,0,bh/height,0,0);
 ctx.clearRect(0,0,width,height);
 const style=getComputedStyle(canvas), color=k=>style.getPropertyValue(k).trim();
 const left=40,right=width-40,top=28,bottom=height-45;
 if(right<=left) return;
 const domain=chartDomain(now);
 const visible=curves.filter(c=>el(c.toggle).checked);
 const refs=referenceLines(references).filter(r=>visible.some(c=>c.key===r.key));
 const t=p=>p.at;
 const maxFor=(axis,min)=>{
  let max=min;
  for(const r of refs)if(r.axis===axis)max=Math.max(max,r.value);
  for(const p of samples) if(t(p)>=domain.start && t(p)<=domain.end)
   for(const c of visible) if(c.axis===axis && p[c.key]!==null) max=Math.max(max,p[c.key]);
  return Math.ceil(max/100)*100;
 };
 const leftMax=maxFor('left',100),rightMax=maxFor('right',200);
 const y=(v,max)=>bottom-v/max*(bottom-top),x=v=>left+(v-domain.start)/domain.span*(right-left);
 ctx.font='12px system-ui'; ctx.lineWidth=1; ctx.strokeStyle=color('--line'); ctx.fillStyle=color('--muted');
 const leftTitle='Leistung (W)',rightTitle='Puls (bpm) / Kadenz (U/min)';
 const wide=width>=380;
 ctx.textAlign='left';ctx.fillText(leftTitle,4,14);
 ctx.textAlign='right';ctx.fillText(wide?rightTitle:'bpm / U/min',width-2,14);
 for(let i=0;i<=4;i++){
  const yy=y(i,4);
  ctx.beginPath();ctx.moveTo(left,yy);ctx.lineTo(right,yy);ctx.stroke();
  ctx.textAlign='right';ctx.fillText(String(leftMax*i/4),left-5,yy+4);
  ctx.textAlign='left';ctx.fillText(String(rightMax*i/4),right+5,yy+4);
 }
 const labelWidth=ctx.measureText?.(String(Math.round(domain.end/minute)))?.width||46;
 const step=chartTickStep(domain.span,right-left,Math.ceil(labelWidth*1.6)+8);
 for(let at=Math.ceil(domain.start/step)*step;at<=domain.end;at+=step){
  const xx=x(at);ctx.beginPath();ctx.moveTo(xx,top);ctx.lineTo(xx,bottom);ctx.stroke();
  ctx.textAlign=xx-left<18?'left':right-xx<18?'right':'center';
  ctx.fillText(String(Math.round(at/minute)),xx,bottom+17);
 }
 ctx.textAlign='center';ctx.fillText('Zeit (min)',(left+right)/2,height-5);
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
 for(const r of refs){
  ctx.strokeStyle=color(r.color);ctx.lineWidth=1.5;ctx.setLineDash(r.dash||[6,4]);
  const yy=y(r.value,r.axis==='left'?leftMax:rightMax);
  ctx.beginPath();ctx.moveTo(left,yy);ctx.lineTo(right,yy);ctx.stroke();ctx.setLineDash([]);
 }
 ctx.restore();
 const note=el('chartReferences');
 if(note){note.hidden=!refs.length;note.textContent=refs.map(r=>r.label+': '+r.value+(r.axis==='left'?' W':' bpm')).join(' · ')+(refs.length?' (aktuelle Referenzen, kein historischer Verlauf)':'');}
}
window.setTrainingReferences=next=>{if(JSON.stringify(next)===JSON.stringify(references))return;references=next;drawChart();};

const details=el('chartDetails'),clearButton=el('chartClear');
let chartPerson=null,clearing=false,clearEpoch=0;
window.setChartPerson=person=>{chartPerson=person;if(clearButton)clearButton.disabled=clearing||person===null||generation<0;};
if(clearButton)clearButton.addEventListener('click',async()=>{
 if(clearing||chartPerson===null||generation<0||!confirm('Trainingsverlauf im Dongle löschen? Das Cockpit- und Watch-Training laufen weiter.'))return;
 clearing=true;++clearEpoch;clearButton.disabled=true;
 try{
  const params=new URLSearchParams({token:clearButton.dataset.token,action:'history-clear',confirm:'yes',person:chartPerson,generation});
  const response=await fetch('/control/action',{method:'POST',body:params,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error(await response.text());
  samples.length=0;generation=-1;cursor=0;drawChart();
  el('chartClearState').textContent='Verlauf gelöscht.';
 }catch(e){el('chartClearState').textContent=e.message||'Verlauf konnte nicht gelöscht werden.';}
 finally{clearing=false;window.setChartPerson(chartPerson);schedule(0);}
});
let timer,inFlight=false;
const visible=()=>!document.hidden && (!details || details.open);
function schedule(delay){clearTimeout(timer); if(visible()) timer=setTimeout(refresh,delay);}
async function refresh(){
 if(inFlight || !visible()) return;
 inFlight=true;
 const epoch=clearEpoch;
 let delay=2000;
 try{
  const query=new URLSearchParams({boot,generation:String(generation),cursor:String(cursor)});
  const response=await fetch('/api/history?'+query,{cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok) throw Error();
  const data=await response.json();
  if(clearing||epoch!==clearEpoch)return;
  mergeHistory(data);
  window.setChartPerson(chartPerson);
  drawChart();
  el('chartRange').textContent=data.more?'Trainingsverlauf wird geladen …':samples.length?'Bis zu 60 Minuten · im Dongle (RAM)':'Noch keine Trainingsdaten';
  if(data.more) delay=700;
 }catch(e){el('chartRange').textContent='Verlauf nicht erreichbar · letzter Stand';}
 finally{inFlight=false;schedule(delay);}
}
for(const c of curves) el(c.toggle).addEventListener('change',()=>drawChart());
window.addEventListener('resize',()=>drawChart());
if(typeof ResizeObserver==='function')new ResizeObserver(()=>drawChart()).observe(el('trainingChart'));
document.addEventListener('visibilitychange',()=>{if(visible()){drawChart();schedule(0);}else clearTimeout(timer);});
window.addEventListener('pageshow',()=>schedule(0));
if(details) details.addEventListener('toggle',()=>{if(visible()){drawChart();schedule(0);}else clearTimeout(timer);});
drawChart();schedule(200);
})();
)JS";
const String& chartScriptVersion() {
    static const String version=assetVersion(chartScript,sizeof(chartScript)-1);
    return version;
}
String chartScriptUrl() { return assetUrl("chart.js",chartScriptVersion()); }
void chartScriptAsset() {
    sendWebAsset("application/javascript; charset=utf-8",chartScript,sizeof(chartScript)-1,chartScriptVersion());
}
