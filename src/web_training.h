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
</div>
<form id="trainingLimitsForm" method="post" action="/control/action">
)HTML");
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    page+=tokenField;
    page+=F(R"HTML(<input type="hidden" name="slot"><input type="hidden" name="activeProgram">
<div class="programOptions limitOptions">
<label>Wattgrenze (W)<input name="watts" id="wattLimitValue" type="number" min="0" max="800" step="5" inputmode="numeric" placeholder="—" required disabled><span class="hint" id="wattLimitLabel">Profil wird gelesen</span></label>
<label>Pulsgrenze (bpm)<input name="pulse" id="pulseLimitValue" type="number" min="0" max="199" inputmode="numeric" placeholder="—" required disabled><span class="hint" id="pulseLimitLabel">Profil wird gelesen</span></label>
</div>
<button name="action" value="training-limits" id="trainingLimitsSet" disabled>Temporäre Limits übertragen</button>
<p class="hint" id="trainingLimitsState" role="status">0 = kein Limit · nur im Stillstand</p>
</form>
<p class="hint" id="programOptionHint">Programm wird gelesen …</p><p class="hint" id="manualFitnessLink" hidden><a href="/fitness">Leistung in Fitness+ einstellen</a></p>
<p class="hint" id="controlSource"></p>
<details id="pulseSettings" hidden><summary>Zielpuls einstellen</summary>
<form method="post" action="/control/action" id="trainingPulseForm">
)HTML");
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
    page+=F(R"HTML(</select></label>
<div class="programPreview">
<strong id="previewName"></strong><p id="previewFacts"></p><p class="hint" id="previewAudience"></p><p id="programDescription"></p>
<div id="previewGraph" hidden><canvas id="programProfileChart" width="320" height="135" style="width:100%;height:auto;max-width:480px;display:block" role="img" aria-label="Schematische Leistungsvorschau in Watt über Minuten"></canvas><p class="hint"><span id="previewGraphNote">Grobe Vorschau aus dem TRS-Pro-Herstellerdiagramm, keine exakten Cockpit-Sollwerte.</span></p></div>
<a id="previewSource" href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=24" target="_blank" rel="noopener">Programm und Originaldiagramm in der Anleitung</a>
</div>
<button name="action" value="program" id="programSwitch" disabled>Programm übernehmen</button>
<p class="hint" id="programChangeHint">Wechsel nur im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.</p>
</form></details>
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
const select=el('programSelect'),group=el('programGroup'),pf=el('trainingPulseForm'),lf=el('trainingLimitsForm');
const field=(form,name)=>form.elements.namedItem(name);
const groups=Array.from(select.children).map(n=>n.cloneNode(true));
const catalogue=new Map(groups.flatMap(g=>Array.from(g.children).map(o=>[Number(o.value),o])));
let trainingContext=null, latestStatus=null, selecting=false, limitDirty=false, limitPosting=false, limitAttempt=null, limitError='';
const limitW=field(lf,'watts'),limitP=field(lf,'pulse');
// Facts from TRS 8008 manual pp. 32–47. Short independent summaries.
// [facts, target audience, character, printed manual page]
const programDetails={
 0:['25–800 W, frei einstellbar','','Last manuell wählen.',25],
 1:['32 Min. · max. 400 W','','WHO-Stufenprüfung: Beginn bei 25 W, alle zwei Minuten +25 W.',32],
 2:['24 Min. · max. 400 W','Trainierte Personen','Stufenprüfung nach BAL, in 50-W-Schritten.',32],
 3:['33 Min. · max. 110 W','Wenig Trainingserfahrung','Niedrige Intervalle mit Erholungsphasen und Ausrollen.',32],
 4:['35 Min. · max. 160 W','Wenig Trainingserfahrung','Mittlere, wiederkehrende Belastungen mit Erholungsabschnitten.',32],
 5:['38 Min. · max. 210 W','Gute Trainingserfahrung','Intensive Belastungswechsel, anschließend Ausrollen.',32],
 6:['19 Min. · max. 115 W','Untrainierte Erwachsene bis 35 Jahre','Ansteigende Last, kurze Entlastung und abschließender Rückgang.',33],
 7:['43 Min. · max. 175 W','Trainierte Personen','Pyramidenförmige Belastungsphasen mit Erholung.',33],
 8:['45 Min. · max. 225 W','Trainierte Personen','Höhere Pyramiden mit längeren steigenden Lastphasen.',33],
 9:['23 Min. · max. 180 W','Trainierte Personen','Wiederholte steile Belastungsanstiege und rasche Entlastungen. Zum Schluss geht die Leistung in eine flachere Passage über.',33],
 10:['30 Min. · max. 270 W','Trainierte Personen','Wechsel aus steilen Berganstiegen und Abstiegen, zum Ende geringere Last.',33],
 11:['40 Min. · max. 300 W','Trainierte Personen','Längere Bergsimulation mit ausgeprägten Lastspitzen und ruhigerem Schlussabschnitt.',33],
 12:['25 Min. · max. 110 W','Hersteller: untrainierte Frauen bis 40 Jahre','Langsame Steigerung mit kurzen Entlastungen.',34],
 13:['22 Min. · max. 90 W','Hersteller: untrainierte Frauen bis 60 Jahre','Leicht ansteigendes, eher gleichmäßiges Profil.',34],
 14:['18 Min. · max. 125 W','Hersteller: Jugendliche bis 14 Jahre','Kurze wechselnde Belastung zur Einführung ins Ergometertraining.',34],
 15:['23 Min. · max. 130 W','Hersteller: untrainierte Männer bis 70 Jahre','Moderater Anstieg mit anschließenden Belastungs- und Erholungsphasen.',34],
 16:['34 Min. · max. 125 W','Hersteller: trainierte Frauen bis 30 Jahre','Moderate, länger anhaltende Belastung.',35],
 17:['53 Min. · max. 100 W','Hersteller: trainierte Frauen bis 50 Jahre','Langes, überwiegend gleichmäßiges Wattprofil.',35],
 18:['20 Min. · max. 100 W','Kurze Trainingseinheit','Kompakte Einheit mit niedrigen Lastwechseln.',35],
 19:['30 Min. · max. 180 W','Trainierte Personen','Kurzes Profil mit mehreren intensiveren Belastungsphasen.',35],
 20:['70 Min. · max. 400 W','Leistungssport','Fahrtspiel mit raschen Lastwechseln, auch im Sekundenraster.',40],
 21:['84 Min. · max. 500 W','Hochleistungssport','Wettkampfnahes Fahrtspiel mit häufigen Belastungsspitzen.',40],
 22:['100 Min. · max. 600 W','Hochleistungssport','Sehr anspruchsvolles Fahrtspiel mit extremen Lastwechseln.',40],
 23:['134 Min. · max. 360 W','Leistungssport','Simulation eines Mannschaftszeitfahrens, geringste Last der drei Varianten.',40],
 24:['134 Min. · max. 420 W','Leistungssport','Mannschaftszeitfahren mit mittlerer Last.',40],
 25:['134 Min. · max. 500 W','Leistungssport','Mannschaftszeitfahren mit höchster Last.',40],
 26:['80 Min. · max. 450 W','Leistungssport','Ausdauerprüfung mit hohen kurzen Belastungsspitzen.',41],
 27:['80 Min. · max. 500 W','Leistungssport','Mittlere Variante des wettkampfnahen Ausdauertests.',41],
 28:['80 Min. · max. 550 W','Leistungssport','Schwerste Variante des wettkampfnahen Ausdauertests.',41],
 29:['20 Min. · max. 130 bpm','Wenig Trainingserfahrung','Kurzes pulsgeführtes Ausdauerprogramm.',36],
 30:['30 Min. · max. 130 bpm','Wenig Trainingserfahrung','Pulsgeführtes Training mit überwiegend gleichmäßiger Belastung.',36],
 31:['60 Min. · max. 140 bpm','Trainingserfahrung','Längere Grundlagenausdauer auf niedrigem Herzfrequenzniveau.',36],
 32:['50 Min. · max. 160 bpm','Trainingserfahrung','Grundlagenausdauer mit höheren Pulsspitzen.',36],
 33:['35 Min. · max. 140 bpm','Wenig Trainingserfahrung','Grundlagenintervalle mit überwacht vorgegebenem Puls.',36],
 34:['60 Min. · max. 160 bpm','Trainingserfahrung','Pulsintervalle im mittleren Belastungsbereich.',37],
 35:['70 Min. · max. 170 bpm','Erfahrene Sportler','Intensives, wettkampfnahes Pulsintervall.',37],
 36:['60 Min. · max. 150 bpm','','Puls-Stufentest mit 10 Minuten je Belastungsstufe.',37],
 37:['25 Min. · max. 120 bpm','Senioren (Hersteller)','Pulsgeführte Grundlagenausdauer auf niedrigerem Niveau.',37],
 38:['40 Min. · max. 130 bpm','Senioren (Hersteller)','Längere pulsgeführte Ausdauerbelastung.',37],
 39:['180 km · 0–1500 m Höhenprofil','','Simulierte Ironman-Strecke. Last abhängig vom Streckenprofil und Gang.',42],
 40:['180 km · 350–570 m Höhenprofil','','Abwechslungsreiche Triathlonstrecke.',42],
 41:['180 km · 20–580 m Höhenprofil','','Anspruchsvolle Triathlonstrecke mit wechselnden Steigungen.',42],
 42:['10 Min. · max. 100 W','Nach leichter Belastung','Kurzes Ausrollen.',39],
 43:['15 Min. · max. 100 W','Nach mittlerer bis hoher Belastung','Mittellanges Ausrollen.',39],
 44:['20 Min. · max. 150 W','Erfahrene Sportler','Längeres Ausrollen nach hoher Belastung.',39],
 45:['60–400 W · +20 W je Stufe','Weniger erfahrene Sportler (Hersteller)','Conconi-Test zur Einschätzung der Leistungsfähigkeit. Maximale Belastung vermeiden ohne sportärztliche Abklärung.',46],
 46:['120–700 W · +20 W je Stufe','Leistungsfähige Sportler','Höhere Startlast beim Conconi-Test. Sportärztliche Abklärung vor Maximaltest.',46],
 47:['Zielpuls einstellbar','','Das Cockpit beginnt mit 25 W, steigert um 5 W je 15 Sekunden bis zum Zielpuls und regelt danach die Last.',25],
 48:['Solldrehzahl am Cockpit','','Drehzahlgeführtes Training.',25],
 49:['Steigung am Cockpit','','Drehzahlabhängige Last.',25],
 77:['Individuelles Wattprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25],
 78:['Individuelles Pulsprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25],
 79:['Individuelles Geschwindigkeitsprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25]
};
// Approximate anchor points from the corresponding 8008 TRS Pro diagrams (manual pp. 10–12).
// Only used for visual orientation; never sent to transport or presented as exact steps.
const programProfiles={
 1:Array.from({length:16},(_,i)=>[[i*2,(i+1)*25],[(i+1)*2,(i+1)*25]]).flat(),
 7:[[0,50],[8,90],[18,150],[20,175],[22,100],[24,150],[40,90],[43,90]],
 8:[[0,50],[10,100],[16,200],[18,200],[22,180],[25,200],[40,90],[45,90]],
 10:[[0,100],[3,80],[7,150],[10,270],[11,150],[12,270],[15,170],[25,170],[29,100],[30,100]],
 11:[[0,100],[8,175],[17,250],[22,300],[26,250],[29,125],[39,125],[40,125]],
 12:[[0,30],[10,90],[20,90],[24,50],[25,50]],
 13:[[0,30],[10,80],[20,80],[22,80]],
 14:[[0,50],[5,90],[8,110],[12,120],[17,70],[18,70]],
 15:[[0,30],[5,100],[9,100],[11,120],[20,95],[23,60]],
 16:[[0,50],[10,120],[14,120],[20,100],[28,120],[34,60]],
 26:[[0,0],[10,250],[40,250],[45,450],[50,250],[80,250]],
 27:[[0,0],[10,300],[40,300],[45,500],[50,300],[80,300]],
 28:[[0,0],[10,350],[40,350],[45,550],[50,350],[80,350]],
 42:[[0,50],[2,100],[9,20],[10,20]],
 43:[[0,50],[3,100],[8,75],[12,0],[15,0]],
 44:[[0,50],[5,150],[10,100],[20,0]]
};
// Digitized from the original 8008 TRS manual graph, program 9 (user-provided image).
// Time axis in minutes, power rounded to 5 W; documented duration 23 min.
// The plotted curve ends near minute 22, so do not extrapolate its final segment.
const digitizedProgramProfiles={
 9:{duration:23,points:[[0,50],[1,50],[2,70],[3,70],[4,120],[6,120],[7,180],[8,50],[10,150],[13,150],[14,170],[15,170],[16,100],[17,140],[18,140],[19,160],[20,160],[21,100],[22,100]]}
};
function detailsFor(n) {
 if(programDetails[n])return programDetails[n];
 if(n>=52&&n<=72)return ['Tour de France 1997 · Etappe '+(n-51),'Wettkampfprofil','Streckenabhängige Last, kein festes Watt-Zeit-Profil.',n===52?43:n<=62?44:45];
 return ['','','',25];
}
function drawProgramPreview(n) {
 const digitized=digitizedProgramProfiles[n],points=digitized?.points||programProfiles[n],canvas=el('programProfileChart');
 el('previewGraph').hidden=!points;
 el('previewGraphNote').textContent=n===1?'Stufenprofil gemäß Herstelleranleitung.':digitized?'Originaldiagramm 8008 TRS digitalisiert (Näherung auf 5 W, keine exakten Cockpit-Sollwerte).':'Grobe Vorschau nach dem TRS-Pro-Herstellerdiagramm, keine exakten Cockpit-Sollwerte.';
 if(!points||!canvas.getContext)return;
 const ctx=canvas.getContext('2d');if(!ctx)return;
 const w=canvas.width,h=canvas.height,left=38,right=w-12,top=12,bottom=h-23;
 const max=Math.ceil(Math.max(...points.map(p=>p[1]))/100)*100;
 const end=digitized?.duration||points.at(-1)[0],x=v=>left+v/end*(right-left),y=v=>bottom-v/max*(bottom-top);
 const style=getComputedStyle(canvas),color=k=>style.getPropertyValue(k).trim();
 ctx.clearRect(0,0,w,h);ctx.font='11px system-ui';ctx.fillStyle=color('--muted');ctx.strokeStyle=color('--line');
 ctx.textAlign='right';for(const val of [0,max/2,max]){ctx.beginPath();ctx.moveTo(left,y(val));ctx.lineTo(right,y(val));ctx.stroke();ctx.fillText(String(val),left-5,y(val)+4);}
 ctx.textAlign='left';ctx.fillText('W',3,10);ctx.fillText('0',left,h-5);
 if(digitized){ctx.textAlign='center';for(let t=5;t<=end-5;t+=5){ctx.beginPath();ctx.moveTo(x(t),top);ctx.lineTo(x(t),bottom);ctx.stroke();ctx.fillText(String(t),x(t),h-5);}}
 ctx.textAlign='right';ctx.fillText(end+' min',right,h-5);
 ctx.beginPath();points.forEach(([t,v],i)=>i?ctx.lineTo(x(t),y(v)):ctx.moveTo(x(t),y(v)));
 ctx.strokeStyle=color('--accent');ctx.lineWidth=2;ctx.stroke();
}
function describeProgram(){
 const o=select.selectedOptions[0];
 const n=Number(o?.value),d=detailsFor(n);
 el('previewName').textContent=o?.textContent||'';
 el('previewFacts').textContent=o?d[0]:'';
 el('previewAudience').textContent=o?d[1]:'';
 el('programDescription').textContent=o?(d[2]||o.dataset.description):'';
 el('previewSource').href='https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page='+(d[3]+3);
 if(el('previewGraph').dataset.program!==String(n)){el('previewGraph').dataset.program=String(n);drawProgramPreview(n);}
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
function validLimitFields(){
 const w=Number(limitW.value),p=Number(limitP.value);
 return limitW.value!==''&&limitP.value!==''&&Number.isInteger(w)&&Number.isInteger(p)&&
  (w===0||(w>=25&&w<=800&&w%5===0))&&(p===0||(p>=80&&p<=199));
}
function renderLimits(data,run,t={}){
 const w=data?.ftmsLimits?.temporaryLimitW,p=t.temporaryPulseLimit;
 const knownW=Number.isInteger(w),knownP=Number.isInteger(p);
 const waiting=limitAttempt!==null&&data?.profileAttempt===limitAttempt&&data?.profileWriteBusy;
 if(limitAttempt!==null&&Number.isInteger(data?.profileAttempt)&&data.profileAttempt>limitAttempt){
  limitError='Ein neuerer Cockpit-Vorgang wurde gestartet. Werte am Cockpit prüfen.';limitAttempt=null;
 }
 if(limitAttempt!==null&&data?.profileAttempt===limitAttempt&&!data?.profileWriteBusy&&!limitPosting){
  limitError=data.profileWriteState||'Cockpit prüfen.';
  if(knownW&&knownP&&limitError.startsWith('Trainingslimits quittiert'))limitDirty=false;
  limitAttempt=null;
 }
 if(!limitDirty&&!limitPosting&&limitAttempt===null){
  limitW.value=run?(knownW?w:t.profileLimitW??''):'';
  limitP.value=run?(knownP?p:t.profileLimitBpm??''):'';
 }
 el('wattLimitLabel').textContent=knownW?'Zuletzt quittiert: '+limitValue(w,'W'):'Profil: '+limitValue(t.profileLimitW,'W');
 el('pulseLimitLabel').textContent=knownP?'Zuletzt quittiert: '+limitValue(p,'bpm'):'Profil: '+limitValue(t.profileLimitBpm,'bpm');
 const allowed=!!run&&run.person>=1&&!!data?.canSetPersonControl&&!data?.profileWriteBusy&&!limitPosting&&limitAttempt===null;
 limitW.disabled=limitP.disabled=!allowed;
 el('trainingLimitsSet').disabled=!allowed||!validLimitFields();
 el('trainingLimitsState').textContent=limitPosting||waiting||limitAttempt!==null?'Limits werden übertragen …':limitError||(!run?'Keine aktuellen Cockpit-Daten.':!allowed?'Nur im Stillstand ohne aktive Steuerung.':'0 = kein Limit · nur temporär, Wirkung am Cockpit prüfen.');
}
for(const input of [limitW,limitP])input.addEventListener('input',()=>{limitDirty=true;limitError='';renderLimits(latestStatus,latestStatus?.run,latestStatus?.training);});
lf.addEventListener('submit',async e=>{
 e.preventDefault();
 if(el('trainingLimitsSet').disabled||!validLimitFields())return;
 const context=trainingContext;
 const params=new URLSearchParams(new FormData(lf));params.set('action','training-limits');
 limitPosting=true;limitError='';renderLimits(latestStatus,latestStatus?.run,latestStatus?.training);
 try{
  const response=await fetch('/control/action',{method:'POST',body:params,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error(await response.text());
  if(context!==trainingContext)return;
  const id=response.headers.get('X-Profile-Attempt');
  if(id===null||!Number.isInteger(Number(id)))throw Error('Keine Vorgangsnummer erhalten. Cockpit prüfen.');
  limitAttempt=Number(id);
 }catch(e){if(context===trainingContext)limitError=e.message||'Keine Antwort. Cockpit prüfen.';}
 finally{limitPosting=false;renderLimits(latestStatus,latestStatus?.run,latestStatus?.training);}
});
function renderProgram(data){
 const run=data?.fresh?data.run:null,t=data?.training||{},n=run?.program,o=catalogue.get(n);
 const context=run?run.person+':'+n:null;
 if(context!==trainingContext){
  trainingContext=context;selecting=false;group.value='all';filterPrograms('all',n);
  pf.reset();field(pf,'slot').value=run?.person??'';field(pf,'activeProgram').value=n??'';
  limitDirty=false;limitAttempt=null;limitError='';lf.reset();field(lf,'slot').value=run?.person??'';field(lf,'activeProgram').value=n??'';
  el('pulseSettings').open=false;
 }
 if(!selecting&&run&&catalogue.has(n))select.value=String(n);
 latestStatus=data;describeProgram();
 // Browsing is read-only and available while riding; only Apply is gated.
 el('programGroup').disabled=false;select.disabled=false;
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
 renderLimits(data,run,t);
 el('pulseSettings').hidden=!cardio;
 el('trainingPulseSet').disabled=!cardio||!run||run.person<1||!data?.canSetPersonControl;
 el('trainingPulseState').textContent=cardio?(t.pulseState||''):'';
 const input=field(pf,'pulse');
 if(!input.value&&cardio&&Number.isFinite(pulseAck?t.lastPulseAck:t.profileCardioBpm)) input.value=pulseAck?t.lastPulseAck:t.profileCardioBpm;
 el('programOptionHint').textContent=!run?'Keine aktuellen Cockpit-Daten.':
  cardio?'Zielpuls und temporäre Grenzen im Stillstand einstellbar.':
  manual?'Leistung über Cockpit, kompatible App oder Fitness+ einstellen.':
  rpm?'Drehzahl am Cockpit einstellen. Profilwert nur lesbar.':'Weitere Programmeinstellungen am Cockpit bedienen.';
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
