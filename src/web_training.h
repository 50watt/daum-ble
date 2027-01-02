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
    const String tokenField="<input type='hidden' name='token' value='"+controlToken+"'>";
    page+=F(R"HTML(<div class="trainingHead"><div><div class="hint">Aktive Person</div><button type="button" id="openPersonSwitch" aria-label="Person wechseln"><span class="personName" id="livePerson">—</span><span class="personChevron" aria-hidden="true">⌄</span></button><div class="hint" id="personSlot"></div></div><span class="badge" id="trainingState">Status unbekannt</span></div>
<p class="hint" id="clockBatteryNotice" role="status" hidden><a href="/config#clockBatteryWarning">Cockpit-Uhr auffällig – Stützbatterie prüfen</a></p>
<div class="row"><button type="button" class="secondary" id="readCockpit" disabled>Cockpit-Daten aktualisieren</button><span class="hint" id="readCockpitState" role="status"></span></div>
<section class="card programCard">
<div class="programHead"><div><div class="hint">Aktuelles Programm <span id="currentMark"></span></div><h2 id="currentProgram">—</h2><p class="hint" id="currentDescription"></p></div></div>
<div class="favoritePrograms" aria-label="Programm-Favoriten">
<strong>Favoriten</strong><div class="favoriteButtons">
<button type="button" class="secondary" id="favorite0" hidden></button><button type="button" class="secondary" id="favorite1" hidden></button><button type="button" class="secondary" id="favorite2" hidden></button><button type="button" class="secondary" id="favorite3" hidden></button><button type="button" class="secondary" id="favorite4" hidden></button><button type="button" class="secondary" id="favorite5" hidden></button>
</div><p class="hint" id="favoriteHint" hidden></p></div><p class="programMessage" id="programState" role="status" hidden></p>
<div class="programOptions" id="programOptions">
<div id="pulseOption" hidden><form method="post" action="/control/action" id="trainingPulseForm">
)HTML");
    page+=tokenField;
    page+=F(R"HTML(<input type="hidden" name="slot"><input type="hidden" name="activeProgram">
<div class="pulseEdit"><label id="pulseOptionLabel">Zielpuls (bpm)<input type="number" id="pulseOptionValue" name="pulse" min="80" max="199" step="1" inputmode="numeric" placeholder="—" required disabled></label>
<button name="action" value="training-pulse" id="trainingPulseSet" disabled>Zielpuls übertragen</button></div>
<p class="hint" id="pulseOptionNote"></p><p class="hint" id="trainingPulseState" role="status"></p></form></div>
<div id="rpmOption" hidden><span class="hint">Drehzahl (Profil)</span><strong id="rpmOptionValue">—</strong></div>
<div id="wattOption" hidden><span class="hint">Sollleistung quittiert</span><strong id="wattOptionValue">—</strong></div>
</div>
<div id="trainingPowerControl" hidden>
<div class="trainingPowerHead"><strong>Leistung ändern</strong><span class="hint" id="trainingPowerBase"></span></div>
<div class="powerAdjustments">
<button type="button" class="secondary" id="powerMinus15" disabled>−15 W</button>
<button type="button" class="secondary" id="powerMinus5" disabled>−5 W</button>
<button type="button" class="secondary" id="powerPlus5" disabled>+5 W</button>
<button type="button" class="secondary" id="powerPlus15" disabled>+15 W</button>
</div><p class="hint" id="trainingPowerState" role="status"></p></div>
<form id="trainingLimitsForm" method="post" action="/control/action">
)HTML");
    page+=tokenField;
    page+=F(R"HTML(<input type="hidden" name="slot"><input type="hidden" name="activeProgram">
<div class="programOptions limitOptions">
<label>Wattgrenze (W)<input name="watts" id="wattLimitValue" type="number" min="0" max="800" step="5" inputmode="numeric" placeholder="—" required disabled><span class="hint" id="wattLimitLabel">Profil wird gelesen</span></label>
<label>Pulsgrenze (bpm)<input name="pulse" id="pulseLimitValue" type="number" min="0" max="199" inputmode="numeric" placeholder="—" required disabled><span class="hint" id="pulseLimitLabel">Profil wird gelesen</span></label>
</div>
<button name="action" value="training-limits" id="trainingLimitsSet" disabled>Temporäre Limits übertragen</button>
<p class="hint" id="trainingLimitsState" role="status">0 = kein Limit · nur temporär</p>
</form>
<p class="hint" id="programOptionHint">Programm wird gelesen …</p><p class="hint" id="manualFitnessLink" hidden><a href="/fitness">Leistung in Fitness+ einstellen</a></p>
<p class="hint" id="controlSource"></p>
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
<div id="previewGraph" hidden><canvas id="programProfileChart" width="320" height="150" style="width:100%;height:clamp(150px,40vw,235px);max-width:560px;display:block" role="img" aria-label="Programmverlauf"></canvas><p class="hint"><span id="previewGraphNote">Digitalisierte Vorschau, keine exakten Cockpit-Sollwerte.</span></p></div>
<a id="previewSource" href="https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page=24" target="_blank" rel="noopener">Programm und Originaldiagramm in der Anleitung</a>
</div>
<div class="row"><button name="action" value="program" id="programSwitch" disabled>Programm übernehmen</button><button type="button" class="secondary" id="favoriteToggle">☆ Als Favorit speichern</button></div>
<p class="hint" id="programChangeHint">Wechsel nur im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.</p>
</form></details>
</section>
<div class="metrics trainingMetrics" aria-live="off" id="trainingMetrics">
<div class="card metric" id="metricWatts"><div class="label">Leistung</div><div class="value"><span id="liveWatts">—</span> <small>W</small></div></div>
<div class="card metric" id="metricRpm"><div class="label">Kadenz</div><div class="value"><span id="liveRpm">—</span> <small>U/min</small></div></div>
<div class="card metric" id="metricPulse"><div class="label">Puls</div><div class="value"><span id="livePulse">—</span> <small>bpm</small></div><div class="hint" id="pulseAssessment"></div><div class="hint" id="pulseDeviation"></div></div>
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
<p class="hint" id="chartRange">Trainingsverlauf wird geladen …</p><button type="button" class="secondary" id="chartClear" disabled>Verlauf löschen</button><p class="hint" id="chartClearState" role="status"></p>
</section>
<details class="card trainingMore"><summary>Weitere Messwerte</summary><div class="trainingSecondary">
<div class="metric"><div class="label">Arbeit</div><div class="value" id="liveEnergy">—</div></div>
<div class="metric"><div class="label">Reale Arbeit</div><div class="value" id="liveRealEnergy">—</div></div>
<div class="metric"><div class="label">Gang</div><div class="value" id="liveGearMore">—</div></div>
</div></details><p class="hint" id="liveState" role="status">Live-Daten werden geladen …</p>
)HTML");
    appendPersonSwitchPage(page);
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
el('chartClear').dataset.token=field(pf,'token').value;
const groups=Array.from(select.children).map(n=>n.cloneNode(true));
const catalogue=new Map(groups.flatMap(g=>Array.from(g.children).map(o=>[Number(o.value),o])));
let trainingContext=null, latestStatus=null, selecting=false, pulseDirty=false, limitDirty=false, limitPulseDirty=false, limitPosting=false, limitAttempt=null, limitError='';
let programPosting=false, programLocalError='';
const favoriteKey='daum.programFavorites.v1';
let favorites=[0,47,9].filter(n=>catalogue.has(n));
try {
 const saved=JSON.parse(window.localStorage.getItem(favoriteKey));
 if(Array.isArray(saved))favorites=[...new Set(saved.filter(n=>Number.isInteger(n)&&catalogue.has(n)))].slice(0,6);
}catch(e){}
function renderFavorites(){
 const run=latestStatus?.fresh?latestStatus.run:null;
 for(let i=0;i<6;i++){
  const id=favorites[i],b=el('favorite'+i),o=catalogue.get(id);
  b.hidden=!o;b.textContent=o?.textContent||'';
  b.disabled=!o||!latestStatus?.canSelectProgram||programPosting||run?.program===id;
  b.classList.toggle('activeFavorite',!!o&&run?.program===id);
  b.setAttribute('aria-pressed',String(!!o&&run?.program===id));
 }
 const hint=el('favoriteHint');
 hint.textContent=!favorites.length?'Favoriten unter „Programm wechseln“ hinzufügen.':latestStatus?.programBlockReason||'';hint.hidden=!hint.textContent;
 const chosen=Number(select.value),has=catalogue.has(chosen),saved=favorites.includes(chosen);
 const b=el('favoriteToggle');b.disabled=!has||(!saved&&favorites.length>=6);
 b.textContent=saved?'★ Favorit entfernen':favorites.length>=6?'Max. 6 Favoriten':'☆ Als Favorit speichern';
}
function renderProgramMessage(data){
 const kind=programLocalError?3:programPosting?1:data?.programResult??0;
 const message=programLocalError||(programPosting?'Programmwechsel wird angefordert …':kind?data?.programState||'':'');
 const o=catalogue.get(data?.programTarget);
 const text=message&&(programLocalError?'Programmwechsel nicht bestätigt: ':'')+message+
    (message&&o&&!programLocalError?' · '+o.textContent:'');
 const b=el('programState');b.hidden=!message;b.textContent=message?text:'';b.dataset.kind=String(kind);
}
async function requestProgram(target){
 const run=latestStatus?.fresh?latestStatus.run:null;
 if(programPosting||!run||!latestStatus?.canSelectProgram||!catalogue.has(target)||target===run.program)return;
 programPosting=true;programLocalError='';renderProgramMessage(latestStatus);describeProgram();
 try{
  const params=new URLSearchParams({token:field(pf,'token').value,action:'program',program:target,person:run.person,from:run.program});
  const response=await fetch('/control/action',{method:'POST',body:params,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(response.status!==202)throw Error(await response.text());
  latestStatus={...latestStatus,canSelectProgram:false,programResult:1,programTarget:target,programState:'Programmwechsel angefordert …'};
 }catch(e){programLocalError=e.message||'Keine Antwort. Cockpit prüfen.';}
 finally{
  programPosting=false;renderProgramMessage(latestStatus);describeProgram();refreshLive();
 }
}
for(let i=0;i<6;i++)el('favorite'+i).addEventListener('click',()=>requestProgram(favorites[i]));
el('favoriteToggle').addEventListener('click',()=>{
 const n=Number(select.value);if(!catalogue.has(n))return;
 if(favorites.includes(n))favorites=favorites.filter(x=>x!==n);
 else if(favorites.length<6)favorites.push(n);
 try{window.localStorage.setItem(favoriteKey,JSON.stringify(favorites));}catch(e){}
 renderFavorites();
});
el('programForm').addEventListener('submit',e=>{e.preventDefault();requestProgram(Number(select.value));});
const limitW=field(lf,'watts'),limitP=field(lf,'pulse'),pulseInput=field(pf,'pulse');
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
 45:['60–400 W · +20 W je Stufe','Weniger erfahrene Sportler (Hersteller)','Conconi-Test zur Einschätzung der Leistungsfähigkeit. Maximale Belastung vermeiden ohne sportärztliche Abklärung.',47],
 46:['120–700 W · +20 W je Stufe','Leistungsfähige Sportler','Höhere Startlast beim Conconi-Test. Sportärztliche Abklärung vor Maximaltest.',47],
 47:['Zielpuls einstellbar','','Das Cockpit beginnt mit 25 W, steigert um 5 W je 15 Sekunden bis zum Zielpuls und regelt danach die Last.',25],
 48:['Solldrehzahl am Cockpit','','Drehzahlgeführtes Training.',25],
 49:['Steigung am Cockpit','','Drehzahlabhängige Last.',25],
 77:['Individuelles Wattprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25],
 78:['Individuelles Pulsprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25],
 79:['Individuelles Geschwindigkeitsprofil','','Verlauf wird am Cockpit gespeichert; nicht über RS232 ausgelesen.',25]
};
// 8008 TRS manual (printed pp. 32–47): calibrated vector vertices, not cockpit commands.
// Time/distance axis is separate from documented duration. Values rounded to 5 W/bpm or 10 m.
const digitizedProgramProfiles={
 1:{"end":32,"unit":"W","xUnit":"min","points":[[0,25],[2,25],[2,50],[4,50],[4,75],[6,75],[6,100],[8,100],[8,125],[10,125],[10,150],[12,150],[12,175],[14,175],[14,200],[16,200],[16,225],[18,225],[18,250],[20,250],[20,275],[22,275],[22,300],[24,300],[24,325],[26,325],[26,350],[28,350],[28,375],[30,375],[30,400],[32,400]]},
 2:{"end":24,"unit":"W","xUnit":"min","points":[[0,55],[0.5,55],[2.3,55],[3.3,100],[5.3,100],[6.3,150],[8.4,150],[9.4,200],[11.5,200],[12.5,250],[14.6,250],[15.6,305],[17.6,305],[18.6,355],[20.6,355],[21.7,400],[23.7,400]]},
 3:{"end":33,"unit":"W","xUnit":"min","points":[[0,30],[1.0,55],[2.0,30],[3.1,80],[4.1,55],[5.1,30],[6.1,55],[7.2,65],[8.1,85],[9.2,105],[12.2,105],[13.3,55],[14.2,105],[17.3,105],[18.3,55],[19.4,110],[22.5,110],[23.4,60],[24.5,115],[27.5,115],[28.6,55],[29.5,50],[30.6,45],[31.5,35],[32.6,30]]},
 4:{"end":36,"unit":"W","xUnit":"min","points":[[0.1,25],[1.1,50],[2.2,30],[3.2,55],[4.2,50],[5.3,65],[6.3,50],[7.3,75],[8.3,95],[9.4,125],[12.4,125],[13.5,50],[14.5,135],[17.6,135],[18.6,55],[19.6,145],[22.8,145],[23.9,65],[24.9,155],[28.0,155],[29.0,50],[30.0,40],[31.1,55],[32.1,75],[33.1,65],[34.1,50],[35.1,25]]},
 5:{"end":38,"unit":"W","xUnit":"min","points":[[0.2,50],[1.2,60],[2.3,100],[3.2,60],[4.2,70],[5.3,110],[6.3,50],[7.2,120],[8.3,100],[9.3,180],[12.3,180],[13.4,60],[14.4,190],[17.4,190],[18.4,70],[19.5,200],[22.5,200],[23.4,80],[24.4,210],[27.4,210],[28.5,50],[29.5,60],[30.5,80],[31.6,100],[32.5,90],[33.5,50],[34.6,50],[35.5,40],[36.5,40],[37.6,30]]},
 6:{"end":19,"unit":"W","xUnit":"min","points":[[0,30],[0.9,55],[1.9,80],[3.9,80],[4.9,105],[6.9,105],[7.9,130],[9.9,130],[10.9,105],[12.9,105],[13.9,80],[15.9,80],[17.0,55],[17.9,30]]},
 7:{"end":43,"unit":"W","xUnit":"min","points":[[0,40],[1.0,50],[1.9,80],[3.0,60],[4.0,70],[4.9,100],[6.0,30],[6.9,90],[8.0,100],[9.0,75],[10.0,75],[11.0,80],[12.1,80],[13.0,100],[14.1,100],[15.0,125],[16.1,125],[17.1,155],[18.1,155],[19.1,170],[20.2,170],[21.1,50],[22.2,75],[23.1,100],[24.2,175],[25.2,175],[26.3,100],[27.2,100],[28.3,80],[29.2,80],[30.3,75],[31.2,75],[32.3,100],[33.3,90],[34.3,30],[35.3,100],[36.4,70],[37.3,60],[38.4,80],[39.3,60],[40.4,80],[41.4,50],[42.4,40]]},
 8:{"end":45,"unit":"W","xUnit":"min","points":[[0,40],[0.9,50],[1.9,95],[2.8,50],[4.0,80],[4.9,105],[5.9,40],[6.9,85],[7.9,115],[9.0,80],[10.0,80],[11.0,105],[11.9,105],[12.9,125],[13.9,145],[15.0,185],[16.0,210],[17.9,210],[18.9,105],[20.0,105],[21.0,235],[23.0,235],[23.9,105],[24.9,105],[26.0,210],[28.0,210],[29.0,185],[29.9,145],[31.1,125],[32.0,105],[33.0,105],[34.0,80],[35.0,80],[35.9,115],[37.1,85],[38.0,40],[39.0,105],[40.0,80],[41.0,50],[42.1,95],[43.1,50],[44.1,40]]},
 9:{"end":23,"unit":"W","xUnit":"min","points":[[0,50],[0.9,50],[2.0,70],[2.9,70],[4.0,120],[5.9,120],[7.0,170],[7.9,50],[9.0,100],[10.0,150],[13.0,150],[14.0,170],[15.0,170],[15.9,100],[17.0,140],[18.0,140],[19.0,160],[20.0,160],[21.1,100],[22.0,100]]},
 10:{"end":30,"unit":"W","xUnit":"min","points":[[0,105],[1.9,105],[2.9,75],[4.0,75],[4.9,140],[6.9,140],[8.0,190],[8.9,140],[9.9,270],[11.0,75],[11.9,190],[13.0,140],[13.9,270],[15.0,75],[15.9,75],[16.9,175],[18.9,175],[20.0,190],[22.0,190],[22.9,175],[25.0,175],[25.9,140],[27.0,140],[27.9,105],[29.0,105]]},
 11:{"end":40,"unit":"W","xUnit":"min","points":[[0.1,85],[2.2,85],[3.1,125],[4.1,125],[5.1,105],[6.1,105],[7.1,180],[8.1,180],[9.2,125],[10.2,125],[11.2,240],[12.2,35],[13.2,105],[14.3,150],[15.3,180],[16.3,105],[17.3,240],[18.3,105],[19.2,270],[20.2,105],[21.2,300],[22.3,105],[23.3,270],[24.3,105],[25.3,240],[26.3,105],[27.3,180],[28.4,35],[29.4,105],[30.4,150],[32.4,150],[33.4,125],[35.3,125],[36.4,105],[37.4,105],[38.4,85],[39.4,85]]},
 12:{"end":25,"unit":"W","xUnit":"min","points":[[0,25],[0.9,25],[2.0,40],[3.0,40],[4.0,60],[5.0,60],[5.9,80],[8.0,80],[9.0,95],[11.0,95],[12.0,80],[14.0,80],[15.0,110],[16.0,110],[17.0,80],[19.0,80],[20.0,95],[22.0,95],[23.0,60],[24.0,40]]},
 13:{"end":22,"unit":"W","xUnit":"min","points":[[0,30],[0.9,30],[1.9,45],[2.9,45],[3.9,60],[5.0,60],[5.9,75],[8.0,75],[9.0,90],[10.9,90],[12.0,75],[13.9,75],[15.0,95],[16.0,95],[16.9,75],[19.0,75],[20.0,60],[21.0,45]]},
 14:{"end":18,"unit":"W","xUnit":"min","points":[[0,30],[0.9,45],[1.9,55],[2.9,80],[3.9,75],[4.9,90],[6.0,80],[7.0,75],[8.0,110],[8.9,90],[9.9,80],[10.9,75],[11.9,120],[12.9,90],[14.0,80],[15.0,75],[16.0,55],[17.0,45]]},
 15:{"end":23,"unit":"W","xUnit":"min","points":[[0.1,30],[1.0,30],[2.1,55],[3.1,85],[4.1,95],[6.1,95],[7.1,85],[9.1,85],[10.1,95],[11.1,120],[12.1,85],[14.1,85],[15.1,95],[17.2,95],[18.1,85],[20.1,85],[21.1,55],[22.2,30]]},
 16:{"end":34,"unit":"W","xUnit":"min","points":[[0,50],[0.9,50],[2.0,75],[3.0,75],[4.0,100],[8.1,100],[9.0,130],[13.0,130],[14.1,100],[18.1,100],[19.1,130],[23.1,130],[24.1,100],[28.1,100],[29.1,75],[32.1,75],[33.2,50]]},
 17:{"end":53,"unit":"W","xUnit":"min","points":[[0,50],[0.9,50],[2.0,75],[3.0,75],[3.9,100],[48.0,100],[49.0,75],[49.9,75],[50.9,50],[52.0,50]]},
 18:{"end":20,"unit":"W","xUnit":"min","points":[[0,25],[1.0,50],[2.0,50],[3.1,75],[4.1,75],[5.1,105],[6.2,105],[7.5,105],[8.7,100],[9.9,75],[11.0,100]]},
 19:{"end":30,"unit":"W","xUnit":"min","points":[[0,50],[1.0,110],[2.0,140],[3.1,140],[4.1,170],[7.3,170],[8.3,140],[9.8,110],[10.9,150],[12.1,155],[13.1,155],[13.9,120],[15.0,115],[15.9,100],[16.9,110],[18.0,120],[18.8,140],[20.0,150],[21.1,160],[22.2,165],[23.3,120],[24.3,100],[25.0,90],[26.0,80],[27.0,70],[28.0,60],[28.9,50],[30.0,50]]},
 20:{"end":70,"unit":"W","xUnit":"min","points":[[0.7,50],[1.7,70],[2.3,70],[3.3,30],[4.0,70],[5.0,95],[6.1,125],[6.7,70],[7.7,70],[8.4,135],[9.4,285],[10.4,125],[11.1,70],[12.1,285],[12.8,125],[13.8,70],[14.5,285],[15.5,125],[16.5,70],[17.2,285],[18.2,125],[18.9,70],[21.6,70],[22.6,285],[23.3,175],[24.3,70],[24.9,285],[26.0,175],[26.7,70],[27.7,285],[28.7,175],[29.4,70],[30.4,285],[31.0,175],[32.0,70],[32.7,95],[34.8,135],[35.4,170],[36.4,175],[39.1,175],[39.8,20],[41.5,20],[42.5,390],[43.2,175],[44.2,70],[45.2,95],[45.9,95],[46.9,70],[47.6,390],[48.6,175],[49.3,70],[50.3,50],[51.3,30],[52.0,70],[53.0,125],[53.7,175],[54.7,285],[55.4,285],[56.4,70],[57.4,50],[58.1,30],[59.1,50],[59.7,70],[60.8,175],[61.4,390],[62.5,390],[63.5,70],[64.2,50],[65.2,30],[65.8,50],[66.8,70],[67.9,70],[68.5,50],[69.6,30]]},
 21:{"end":86,"unit":"W","xUnit":"min","points":[[0.8,130],[1.6,110],[2.5,150],[3.3,110],[4.2,110],[5.5,90],[6.3,130],[7.1,150],[8.0,190],[8.8,215],[9.7,410],[10.5,215],[11.8,110],[12.6,410],[13.5,215],[14.3,160],[15.2,410],[16.0,215],[17.3,215],[18.1,410],[19.0,310],[21.5,310],[22.8,215],[23.6,110],[24.5,110],[25.3,510],[26.2,215],[27.0,215],[27.9,510],[29.1,215],[30.0,215],[30.8,510],[31.7,215],[32.5,215],[33.4,510],[34.6,215],[35.5,215],[36.3,110],[37.2,65],[38.0,410],[38.9,110],[39.7,410],[41.0,110],[41.8,65],[42.7,510],[43.5,460],[44.4,410],[45.2,360],[46.5,310],[47.3,265],[48.2,215],[49.0,160],[49.9,110],[52.8,110],[53.7,410],[54.5,215],[55.4,110],[56.2,420],[57.1,215],[58.3,110],[59.2,430],[60.0,215],[60.9,110],[61.7,460],[62.6,215],[63.4,110],[66.4,110],[67.2,310],[68.9,310],[70.2,65],[71.0,65],[71.9,340],[73.6,340],[74.4,65],[75.7,65],[76.5,310],[78.2,310],[79.1,110],[79.9,90],[80.8,130],[82.0,90],[82.9,70],[83.7,90],[84.6,70],[85.4,65]]},
 22:{"end":101,"unit":"W","xUnit":"min","points":[[0.2,95],[1.2,115],[2.2,145],[2.6,95],[3.6,200],[4.6,175],[5.1,220],[6.1,200],[7.1,200],[7.6,510],[8.6,200],[9.5,200],[10.0,510],[11.0,200],[12.0,200],[12.5,510],[13.5,200],[14.5,200],[15.0,510],[15.9,200],[16.9,95],[17.4,115],[18.4,140],[19.4,115],[19.9,95],[20.9,410],[22.4,410],[23.3,95],[24.3,410],[25.8,410],[26.3,95],[27.2,410],[28.7,410],[29.7,95],[30.7,410],[32.2,410],[33.2,95],[33.6,80],[34.6,55],[36.1,55],[37.1,80],[38.1,95],[38.6,610],[39.6,250],[40.5,200],[41.0,610],[42.0,250],[43.0,200],[43.5,610],[44.5,250],[45.5,200],[46.0,610],[46.9,250],[47.9,200],[48.4,95],[50.9,95],[51.9,355],[59.3,355],[60.2,95],[62.7,95],[63.2,410],[64.2,305],[65.2,410],[65.7,305],[66.6,460],[67.6,200],[68.1,460],[69.1,200],[70.1,510],[70.6,145],[71.6,510],[72.1,145],[73.1,95],[75.5,95],[76.5,410],[77.0,305],[78.0,410],[79.0,305],[79.5,460],[80.4,250],[81.4,460],[81.9,250],[82.9,510],[83.9,200],[84.3,510],[85.3,200],[86.3,565],[86.8,145],[87.8,565],[88.7,145],[89.2,610],[90.2,95],[91.2,610],[91.7,95],[94.2,95],[95.2,80],[96.1,55],[96.6,80],[97.6,55],[99.1,55],[100.1,40]]},
 23:{"end":135,"unit":"W","xUnit":"min","points":[[0,45],[0.5,60],[0.5,75],[1.0,85],[1.0,100],[1.53,125],[1.53,85],[2.06,60],[2.06,85],[2.59,100],[2.59,125],[3.09,150],[3.09,180],[3.62,200],[3.62,360],[4.15,170],[4.15,220],[4.65,280],[4.65,360],[5.18,170],[5.71,220],[5.71,280],[6.21,360],[6.21,170],[6.74,280],[6.74,360],[7.27,170],[7.27,220],[7.77,280],[7.77,360],[8.3,170],[8.3,220],[8.83,280],[8.83,360],[9.33,170],[9.33,220],[9.86,280],[9.86,360],[10.39,170],[10.39,220],[10.89,280],[11.42,360],[11.42,170],[11.95,220],[11.95,280],[12.45,360],[12.45,170],[12.98,220],[12.98,280],[13.51,360],[13.51,170],[14.01,220],[14.01,280],[14.54,360],[14.54,170],[15.07,220],[15.07,280],[15.57,360],[15.57,170],[16.1,220],[16.1,280],[16.63,360],[17.13,170],[17.13,220],[17.66,280],[17.66,360],[18.19,170],[18.19,220],[18.69,280],[18.69,360],[19.22,170],[19.22,220],[19.75,280],[19.75,360],[20.29,170],[20.29,220],[20.78,280],[20.78,360],[21.31,170],[21.31,220],[21.84,280],[21.84,360],[22.34,170],[22.87,220],[22.87,280],[23.41,360],[23.41,170],[23.9,220],[23.9,280],[24.44,360],[24.44,170],[24.97,220],[24.97,280],[25.46,360],[25.46,170],[26.0,220],[26.0,280],[26.53,360],[26.53,170],[27.03,220],[27.03,280],[27.56,360],[27.56,170],[28.09,220],[28.59,280],[28.59,360],[29.12,170],[29.12,220],[29.65,280],[29.65,360],[30.15,170],[30.15,220],[30.68,280],[30.68,360],[31.21,170],[31.21,220],[31.71,280],[31.71,360],[32.24,170],[32.24,220],[32.77,280],[32.77,360],[33.27,170],[33.8,220],[33.8,280],[34.33,360],[34.33,170],[34.83,220],[34.83,280],[35.36,360],[35.36,170],[35.89,220],[35.89,280],[36.39,360],[36.39,170],[36.92,220],[36.92,280],[37.45,360],[37.45,170],[37.95,220],[37.95,280],[38.48,360],[38.48,170],[39.01,220],[39.54,280],[39.54,360],[40.04,170],[40.04,220],[40.57,280],[40.57,360],[41.1,170],[41.1,220],[41.6,280],[41.6,360],[42.13,170],[42.13,220],[42.66,280],[42.66,360],[43.16,170],[43.16,220],[43.69,280],[43.69,360],[44.22,170],[44.22,220],[44.72,280],[45.25,360],[45.25,170],[45.78,220],[45.78,280],[46.28,360],[46.28,170],[46.81,220],[46.81,280],[47.34,360],[47.34,170],[47.84,220],[47.84,280],[48.37,360],[48.37,170],[48.9,220],[48.9,280],[49.4,360],[49.4,170],[49.93,220],[49.93,280],[50.46,360],[50.96,170],[50.96,220],[51.49,280],[51.49,360],[52.02,170],[52.02,220],[52.52,280],[52.52,360],[53.05,170],[53.05,220],[53.58,280],[53.58,360],[54.08,170],[54.08,220],[54.61,280],[54.61,360],[55.14,170],[55.14,220],[55.64,280],[55.64,360],[56.17,170],[56.7,220],[56.7,280],[57.23,360],[57.23,170],[57.73,220],[57.73,280],[58.26,360],[58.26,170],[58.79,220],[58.79,280],[59.29,360],[59.29,170],[59.82,220],[59.82,280],[60.35,360],[60.35,170],[60.85,220],[60.85,280],[61.38,360],[61.38,170],[61.91,220],[62.41,280],[62.41,360],[62.94,170],[62.94,220],[63.47,280],[63.47,360],[63.97,170],[63.97,220],[64.5,280],[64.5,360],[65.03,170],[65.03,220],[65.53,280],[65.53,360],[66.06,170],[66.06,220],[66.59,280],[66.59,360],[67.09,170],[67.09,220],[67.62,280],[68.15,360],[68.15,170],[68.65,220],[68.65,280],[69.18,360],[69.18,170],[69.71,220],[69.71,280],[70.21,360],[70.21,170],[70.74,220],[70.74,280],[71.28,360],[71.28,170],[71.77,220],[71.77,280],[72.3,360],[72.3,170],[72.84,220],[73.33,280],[73.33,360],[73.87,170],[73.87,220],[74.4,280],[74.4,360],[74.89,170],[74.89,220],[75.43,280],[75.43,360],[75.96,170],[75.96,220],[76.49,280],[76.49,360],[76.99,170],[76.99,220],[77.52,280],[77.52,360],[78.05,170],[78.05,220],[78.55,280],[79.08,360],[79.08,170],[79.61,220],[79.61,280],[80.11,360],[80.11,170],[80.64,220],[80.64,280],[81.17,360],[81.17,170],[81.67,220],[81.67,280],[82.2,360],[82.2,170],[82.73,220],[82.73,280],[83.23,360],[83.23,170],[83.76,220],[83.76,280],[84.29,360],[84.79,170],[84.79,220],[85.32,280],[85.32,360],[85.85,170],[85.85,220],[86.32,280],[86.32,360],[86.85,170],[86.85,220],[87.38,280],[87.38,360],[87.88,170],[87.88,220],[88.41,280],[88.41,360],[88.94,170],[88.94,220],[89.44,280],[89.44,360],[89.97,170],[90.5,220],[90.5,280],[91.0,360],[91.0,170],[91.53,220],[91.53,280],[92.06,360],[92.06,170],[92.56,220],[92.56,280],[93.09,360],[93.09,170],[93.62,220],[93.62,280],[94.15,360],[94.15,170],[94.65,220],[94.65,280],[95.18,360],[95.18,170],[95.71,220],[96.21,280],[96.21,360],[96.74,170],[96.74,220],[97.27,280],[97.27,360],[97.77,170],[97.77,220],[98.3,280],[98.3,360],[98.83,170],[98.83,220],[99.33,280],[99.33,360],[99.86,170],[99.86,220],[100.39,280],[100.39,360],[100.89,170],[100.89,220],[101.42,280],[101.95,360],[101.95,170],[102.45,220],[102.45,280],[102.98,360],[102.98,170],[103.51,220],[103.51,280],[104.01,360],[104.01,170],[104.54,220],[104.54,280],[105.07,360],[105.07,170],[105.57,220],[105.57,280],[106.1,360],[106.1,170],[106.63,220],[107.13,280],[107.13,360],[107.66,170],[107.66,220],[108.19,280],[108.19,360],[108.69,170],[108.69,220],[109.22,280],[109.22,360],[109.75,170],[109.75,220],[110.25,280],[110.25,360],[110.78,170],[110.78,220],[111.31,280],[111.31,360],[111.81,170],[111.81,220],[112.34,280],[112.87,360],[112.87,170],[113.4,220],[113.4,280],[113.9,360],[113.9,170],[114.43,220],[114.43,280],[114.96,360],[114.96,170],[115.46,220],[115.46,280],[115.99,360],[115.99,170],[116.52,220],[116.52,280],[117.02,360],[117.02,170],[117.55,220],[117.55,280],[118.08,360],[118.58,170],[118.58,220],[119.11,280],[119.11,360],[119.64,170],[119.64,220],[120.14,280],[120.14,360],[120.67,170],[120.67,220],[121.2,280],[121.2,360],[121.7,170],[121.7,220],[122.23,280],[122.23,360],[122.76,170],[122.76,220],[123.26,280],[123.26,360],[123.79,170],[124.32,220],[124.32,280],[124.82,360],[124.82,170],[125.35,220],[125.35,280],[125.89,360],[125.89,170],[126.38,220],[126.38,280],[126.91,360],[126.91,170],[127.45,220],[127.45,280],[127.94,360],[127.94,170],[128.48,220],[128.48,280],[129.01,360],[129.01,170],[129.5,220],[130.04,280],[130.04,360],[130.57,170],[130.57,220],[131.07,280],[131.07,360],[131.6,170],[131.6,220],[132.13,280],[132.13,360],[132.66,170],[132.66,220],[133.16,280],[133.16,360],[133.69,170],[133.69,220],[134.22,280]]},
 24:{"end":134,"unit":"W","xUnit":"min","points":[[0.04,50],[1.04,95],[1.04,105],[1.57,125],[1.57,155],[2.07,85],[2.07,75],[2.6,85],[2.6,105],[3.13,135],[3.63,185],[3.63,205],[4.16,225],[4.16,435],[4.66,205],[4.66,270],[5.19,350],[5.19,435],[5.69,205],[5.69,270],[6.22,350],[6.22,435],[6.75,205],[6.75,270],[7.25,350],[7.25,435],[7.78,205],[7.78,270],[8.28,350],[8.28,435],[8.81,205],[9.31,270],[9.31,350],[9.84,435],[9.84,205],[10.37,270],[10.37,350],[10.87,435],[10.87,205],[11.4,270],[11.4,350],[11.9,435],[11.9,205],[12.43,270],[12.43,350],[12.96,435],[12.96,205],[13.46,270],[13.46,350],[13.99,435],[13.99,205],[14.49,270],[14.49,350],[15.02,435],[15.52,205],[15.52,270],[16.05,350],[16.05,435],[16.58,205],[16.58,270],[17.08,350],[17.08,435],[17.61,205],[17.61,270],[18.11,350],[18.11,435],[18.64,205],[18.64,270],[19.14,350],[19.14,435],[19.67,205],[19.67,270],[20.2,350],[20.2,435],[20.7,205],[21.23,270],[21.23,350],[21.73,435],[21.73,205],[22.26,270],[22.26,350],[22.76,435],[22.76,205],[23.29,270],[23.29,350],[23.82,435],[23.82,205],[24.32,270],[24.32,350],[24.85,435],[24.85,205],[25.35,270],[25.35,350],[25.88,435],[25.88,205],[26.41,270],[26.91,350],[26.91,435],[27.44,205],[27.44,270],[27.94,350],[27.94,435],[28.47,435],[28.47,205],[28.97,270],[28.97,435],[29.5,205],[29.5,270],[30.03,350],[30.03,435],[30.53,205],[30.53,270],[31.06,350],[31.06,435],[31.56,205],[31.56,270],[32.09,350],[32.59,435],[32.59,205],[33.12,270],[33.12,350],[33.65,435],[33.65,205],[34.15,270],[34.15,350],[34.68,435],[34.68,205],[35.18,270],[35.18,350],[35.71,435],[35.71,205],[36.24,270],[36.24,350],[36.74,435],[36.74,205],[37.27,270],[37.27,350],[37.77,435],[38.3,205],[38.3,270],[38.8,350],[38.8,435],[39.33,205],[39.33,270],[39.86,350],[39.86,435],[40.36,205],[40.36,270],[40.89,350],[40.89,435],[41.39,205],[41.39,270],[41.92,350],[41.92,435],[42.42,205],[42.42,270],[42.95,350],[42.95,435],[43.48,205],[43.98,270],[43.98,350],[44.51,435],[44.51,205],[45.01,270],[45.01,350],[45.54,435],[45.54,205],[46.07,270],[46.07,350],[46.57,435],[46.57,205],[47.1,270],[47.1,350],[47.6,435],[47.6,205],[48.13,270],[48.13,350],[48.63,435],[48.63,205],[49.16,270],[49.16,350],[49.69,435],[50.19,205],[50.19,270],[50.72,350],[50.72,435],[51.22,205],[51.22,270],[51.75,350],[51.75,435],[52.25,205],[52.25,270],[52.78,350],[52.78,435],[53.31,205],[53.31,270],[53.81,350],[53.81,435],[54.34,205],[54.34,270],[54.84,350],[54.84,435],[55.37,205],[55.87,270],[55.87,350],[56.4,435],[56.4,205],[56.93,270],[56.93,350],[57.43,435],[57.43,205],[57.96,270],[57.96,350],[58.46,435],[58.46,205],[58.99,270],[58.99,350],[59.52,435],[59.52,205],[60.02,270],[60.02,350],[60.55,435],[60.55,205],[61.05,270],[61.58,350],[61.58,435],[62.08,205],[62.08,270],[62.61,350],[62.61,435],[63.14,205],[63.14,270],[63.64,350],[63.64,435],[64.17,205],[64.17,270],[64.67,350],[64.67,435],[65.2,205],[65.2,270],[65.7,350],[65.7,435],[66.23,205],[66.23,270],[66.76,350],[67.26,435],[67.26,205],[67.79,270],[67.79,350],[68.29,435],[68.29,205],[68.82,270],[68.82,350],[69.35,435],[69.35,205],[69.85,270],[69.85,350],[70.38,435],[70.38,205],[70.88,270],[70.88,350],[71.41,435],[71.41,205],[71.91,270],[71.91,350],[72.44,435],[72.97,205],[72.97,270],[73.47,350],[73.47,435],[74.0,205],[74.0,270],[74.5,350],[74.5,435],[75.03,205],[75.03,270],[75.53,350],[75.53,435],[76.06,205],[76.06,270],[76.59,350],[76.59,435],[77.09,205],[77.09,270],[77.62,350],[77.62,435],[78.12,205],[78.65,270],[78.65,350],[79.18,435],[79.18,205],[79.68,270],[79.68,350],[80.21,435],[80.21,205],[80.71,270],[80.71,350],[81.24,435],[81.24,205],[81.74,270],[81.74,350],[82.27,435],[82.27,205],[82.8,270],[82.8,350],[83.3,435],[83.3,205],[83.83,270],[84.33,350],[84.33,435],[84.86,205],[84.86,270],[85.36,350],[85.36,435],[85.86,205],[85.86,270],[86.39,350],[86.39,435],[86.89,205],[86.89,270],[87.42,350],[87.42,435],[87.92,205],[87.92,270],[88.45,350],[88.45,435],[88.95,205],[88.95,270],[89.48,350],[89.48,435],[90.01,205],[90.51,270],[90.51,350],[91.04,435],[91.04,205],[91.54,270],[91.54,350],[92.07,435],[92.07,205],[92.6,270],[92.6,350],[93.1,435],[93.1,205],[93.63,270],[93.63,350],[94.13,435],[94.13,205],[94.66,270],[94.66,350],[95.16,435],[95.16,205],[95.69,270],[96.22,350],[96.22,435],[96.72,205],[96.72,270],[97.25,350],[97.25,435],[97.75,205],[97.75,270],[98.28,350],[98.28,435],[98.78,205],[98.78,270],[99.31,350],[99.31,435],[99.84,205],[99.84,270],[100.34,350],[100.34,435],[100.87,205],[100.87,270],[101.37,350],[101.9,435],[101.9,205],[102.43,270],[102.43,350],[102.93,435],[102.93,205],[103.46,270],[103.46,350],[103.96,435],[103.96,205],[104.49,270],[104.49,350],[104.99,435],[104.99,205],[105.52,270],[105.52,350],[106.05,435],[106.05,205],[106.55,270],[106.55,350],[107.08,435],[107.58,205],[107.58,270],[108.11,350],[108.11,435],[108.61,205],[108.61,270],[109.14,350],[109.14,435],[109.67,205],[109.67,270],[110.17,350],[110.17,435],[110.7,205],[110.7,270],[111.2,350],[111.2,435],[111.73,205],[111.73,270],[112.26,350],[112.26,435],[112.76,205],[113.29,270],[113.29,350],[113.79,435],[113.79,205],[114.32,270],[114.32,350],[114.82,435],[114.82,205],[115.35,270],[115.35,350],[115.88,435],[115.88,205],[116.38,270],[116.38,350],[116.91,435],[116.91,205],[117.41,270],[117.41,350],[117.94,435],[117.94,205],[118.44,270],[118.97,350],[118.97,435],[119.5,205],[119.5,270],[120.0,350],[120.0,435],[120.53,205],[120.53,270],[121.03,350],[121.03,435],[121.56,205],[121.56,270],[122.09,350],[122.09,435],[122.59,205],[122.59,270],[123.12,350],[123.12,435],[123.62,205],[123.62,270],[124.15,350],[124.65,435],[124.65,205],[125.18,270],[125.18,350],[125.71,435],[125.71,205],[126.21,270],[126.21,350],[126.74,435],[126.74,205],[127.24,270],[127.24,350],[127.77,435],[127.77,205],[128.27,270],[128.27,350],[128.8,435],[128.8,205],[129.33,270],[129.33,350],[129.83,435],[129.83,205],[130.36,270],[130.86,350],[130.86,435],[131.39,205],[131.39,270],[131.89,350],[131.89,435],[132.42,205],[132.42,270],[132.95,350],[132.95,435],[133.45,205],[133.45,270],[133.98,350]]},
 25:{"end":135,"unit":"W","xUnit":"min","points":[[0,50],[0.53,70],[1.06,100],[1.59,150],[1.59,200],[2.12,100],[2.12,80],[2.68,100],[2.68,120],[3.22,150],[3.22,200],[3.75,200],[3.75,255],[4.31,505],[4.31,235],[4.84,305],[4.84,405],[5.37,505],[5.37,235],[5.9,305],[5.9,405],[6.46,505],[6.46,235],[6.99,305],[6.99,405],[7.52,505],[7.52,235],[8.05,305],[8.05,405],[8.61,505],[8.61,235],[9.14,305],[9.14,405],[9.68,505],[9.68,235],[10.21,305],[10.21,405],[10.77,505],[10.77,235],[11.3,305],[11.3,405],[11.83,505],[11.83,235],[12.39,305],[12.39,405],[12.92,505],[12.92,235],[13.45,305],[13.45,405],[13.98,505],[13.98,235],[14.54,305],[14.54,405],[15.07,505],[15.07,235],[15.6,305],[15.6,405],[16.13,505],[16.13,235],[16.7,305],[16.7,405],[17.23,505],[17.23,235],[17.76,305],[17.76,405],[18.29,505],[18.29,235],[18.85,305],[18.85,405],[19.38,505],[19.38,235],[19.91,305],[19.91,405],[20.47,505],[20.47,235],[21.0,305],[21.0,405],[21.53,505],[21.53,235],[22.06,305],[22.06,405],[22.63,505],[22.63,235],[23.16,305],[23.16,405],[23.69,505],[23.69,235],[24.22,305],[24.22,405],[24.78,505],[24.78,235],[25.31,305],[25.31,405],[25.84,505],[25.84,235],[26.37,305],[26.93,405],[26.93,505],[27.46,235],[27.46,305],[27.99,405],[27.99,505],[28.55,235],[28.55,305],[29.09,405],[29.09,505],[29.62,235],[29.62,305],[30.15,405],[30.15,505],[30.71,235],[30.71,305],[31.24,405],[31.24,505],[31.77,235],[31.77,305],[32.3,405],[32.3,505],[32.86,235],[32.86,305],[33.39,405],[33.39,505],[33.92,235],[33.92,305],[34.45,405],[34.45,505],[35.01,235],[35.01,305],[35.54,405],[35.54,505],[36.07,235],[36.07,305],[36.64,405],[36.64,505],[37.17,235],[37.17,305],[37.7,405],[37.7,505],[38.23,235],[38.23,305],[38.79,405],[38.79,505],[39.32,235],[39.32,305],[39.85,405],[39.85,505],[40.38,235],[40.38,305],[40.94,405],[40.94,505],[41.47,235],[41.47,305],[42.0,405],[42.0,505],[42.54,235],[42.54,305],[43.1,405],[43.1,505],[43.63,235],[43.63,305],[44.16,405],[44.16,505],[44.72,235],[44.72,305],[45.25,405],[45.25,505],[45.78,235],[45.78,305],[46.31,405],[46.31,505],[46.87,235],[46.87,305],[47.4,405],[47.4,505],[47.93,235],[47.93,305],[48.46,405],[48.46,505],[49.03,235],[49.03,305],[49.56,405],[49.56,505],[50.09,235],[50.09,305],[50.62,405],[50.62,505],[51.18,235],[51.18,305],[51.71,405],[51.71,505],[52.24,235],[52.24,305],[52.8,405],[52.8,505],[53.33,235],[53.33,305],[53.86,405],[53.86,505],[54.39,235],[54.39,305],[54.95,405],[54.95,505],[55.48,235],[55.48,305],[56.02,405],[56.02,505],[56.55,235],[56.55,305],[57.11,405],[57.11,505],[57.64,235],[57.64,305],[58.17,405],[58.17,505],[58.7,235],[58.7,305],[59.26,405],[59.26,505],[59.79,235],[59.79,305],[60.32,405],[60.32,505],[60.88,235],[60.88,305],[61.41,405],[61.41,505],[61.94,235],[61.94,305],[62.48,405],[62.48,505],[63.04,235],[63.04,305],[63.57,405],[63.57,505],[64.1,235],[64.1,305],[64.63,405],[64.63,505],[65.19,235],[65.19,305],[65.72,405],[65.72,505],[66.25,235],[66.25,305],[66.78,405],[66.78,505],[67.34,235],[67.34,305],[67.87,405],[67.87,505],[68.4,235],[68.4,305],[68.97,405],[68.97,505],[69.5,235],[69.5,305],[70.03,405],[70.03,505],[70.56,235],[70.56,305],[71.12,405],[71.12,505],[71.65,235],[71.65,305],[72.18,405],[72.18,505],[72.71,235],[72.71,305],[73.27,405],[73.27,505],[73.8,235],[73.8,305],[74.33,405],[74.86,505],[74.86,235],[75.43,305],[75.43,405],[75.96,505],[75.96,235],[76.49,305],[76.49,405],[77.05,505],[77.05,235],[77.58,305],[77.58,405],[78.11,505],[78.11,235],[78.64,305],[78.64,405],[79.2,505],[79.2,235],[79.73,305],[79.73,405],[80.26,505],[80.26,235],[80.79,305],[80.79,405],[81.35,505],[81.35,235],[81.89,305],[81.89,405],[82.42,505],[82.42,235],[82.95,305],[82.95,405],[83.51,505],[83.51,235],[84.04,305],[84.04,405],[84.57,505],[84.57,235],[85.13,305],[85.13,405],[85.66,505],[85.66,235],[86.16,305],[86.16,405],[86.69,505],[86.69,235],[87.25,305],[87.25,405],[87.78,505],[87.78,235],[88.31,305],[88.31,405],[88.84,505],[88.84,235],[89.41,305],[89.41,405],[89.94,505],[89.94,235],[90.47,305],[90.47,405],[91.0,505],[91.0,235],[91.56,305],[91.56,405],[92.09,505],[92.09,235],[92.62,305],[92.62,405],[93.18,505],[93.18,235],[93.71,305],[93.71,405],[94.24,505],[94.24,235],[94.77,305],[94.77,405],[95.33,505],[95.33,235],[95.87,305],[95.87,405],[96.4,505],[96.4,235],[96.93,305],[96.93,405],[97.49,505],[97.49,235],[98.02,305],[98.02,405],[98.55,505],[98.55,235],[99.08,305],[99.08,405],[99.64,505],[99.64,235],[100.17,305],[100.17,405],[100.7,505],[100.7,235],[101.26,305],[101.26,405],[101.79,505],[101.79,235],[102.32,305],[102.32,405],[102.86,505],[102.86,235],[103.42,305],[103.42,405],[103.95,505],[103.95,235],[104.48,305],[104.48,405],[105.01,505],[105.01,235],[105.57,305],[105.57,405],[106.1,505],[106.1,235],[106.63,305],[106.63,405],[107.16,505],[107.16,235],[107.72,305],[107.72,405],[108.25,505],[108.25,235],[108.78,305],[108.78,405],[109.35,505],[109.35,235],[109.88,305],[109.88,405],[110.41,505],[110.41,235],[110.94,305],[110.94,405],[111.5,505],[111.5,235],[112.03,305],[112.03,405],[112.56,505],[112.56,235],[113.09,305],[113.09,405],[113.65,505],[113.65,235],[114.18,305],[114.18,405],[114.71,505],[114.71,235],[115.24,305],[115.24,405],[115.81,505],[115.81,235],[116.34,305],[116.34,405],[116.87,505],[116.87,235],[117.43,305],[117.43,405],[117.96,505],[117.96,235],[118.49,305],[118.49,405],[119.02,505],[119.02,235],[119.58,305],[119.58,405],[120.11,505],[120.11,235],[120.64,305],[120.64,405],[121.17,505],[121.17,235],[121.73,305],[121.73,405],[122.27,505],[122.8,235],[122.8,305],[123.33,405],[123.33,505],[123.89,235],[123.89,305],[124.42,405],[124.42,505],[124.95,235],[124.95,305],[125.51,405],[125.51,505],[126.04,235],[126.04,305],[126.57,405],[126.57,505],[127.1,235],[127.1,305],[127.66,405],[127.66,505],[128.19,235],[128.19,305],[128.73,405],[128.73,505],[129.26,235],[129.26,305],[129.82,405],[129.82,505],[130.35,235],[130.35,305],[130.88,405],[130.88,505],[131.41,235],[131.41,305],[131.97,405],[131.97,505],[132.5,235],[132.5,305],[133.03,405],[133.03,505],[133.56,235],[133.56,305],[134.12,405]]},
 26:{"end":81,"unit":"W","xUnit":"min","points":[[0,50],[0.8,70],[1.6,80],[2.9,85],[3.7,105],[4.5,105],[5.3,125],[6.5,85],[7.4,70],[8.2,85],[9.4,105],[10.2,125],[11.9,190],[13.1,210],[13.9,245],[41.3,245],[42.1,460],[43.0,245],[43.8,460],[45.0,245],[45.9,460],[46.7,245],[47.9,460],[48.7,245],[49.5,460],[50.3,245],[77.8,245],[80.7,245]]},
 27:{"end":81,"unit":"W","xUnit":"min","points":[[0,50],[1.2,70],[2.0,70],[2.8,90],[4.0,100],[4.8,115],[5.6,145],[6.5,80],[7.7,70],[8.5,80],[9.3,100],[10.6,125],[11.4,175],[12.2,195],[13.0,215],[14.2,275],[41.2,275],[42.0,490],[43.2,275],[44.1,490],[44.9,275],[46.1,490],[46.9,275],[47.7,490],[48.5,275],[49.8,490],[50.6,275],[80.7,275]]},
 28:{"end":81,"unit":"W","xUnit":"min","points":[[0,50],[1.0,70],[1.9,70],[2.9,100],[3.5,100],[4.5,155],[5.5,205],[6.4,100],[7.4,80],[9.3,120],[10.3,155],[11.3,205],[12.2,205],[13.2,255],[13.8,325],[41.1,325],[42.1,560],[42.7,325],[43.7,560],[44.7,325],[45.6,560],[46.6,325],[47.5,560],[48.5,325],[49.5,560],[50.4,325],[80.6,325]]},
 29:{"end":20,"unit":"bpm","xUnit":"min","points":[[0.3,90],[1.3,100],[2.3,105],[5.3,105],[6.3,110],[7.4,110],[8.3,130],[10.4,130],[11.4,120],[12.4,120],[13.4,130],[14.4,130],[15.4,110],[16.4,100],[19.4,100]]},
 30:{"end":30,"unit":"bpm","xUnit":"min","points":[[0,100],[3.9,100],[4.9,110],[6.9,110],[7.8,120],[11.9,120],[12.9,125],[15.9,125],[16.8,130],[20.8,130],[21.9,120],[24.8,120],[25.8,100],[28.8,100]]},
 31:{"end":60,"unit":"bpm","xUnit":"min","points":[[0,100],[1.9,100],[2.9,120],[6.8,120],[7.9,100],[9.9,100],[10.9,130],[19.8,130],[20.9,120],[25.0,120],[25.9,135],[30.0,135],[30.9,130],[35.8,130],[36.9,120],[41.0,120],[41.9,140],[43.8,140],[44.9,130],[47.9,130],[49.0,120],[49.9,120],[51.0,100],[59.0,100]]},
 32:{"end":50,"unit":"bpm","xUnit":"min","points":[[0,100],[3.0,100],[3.9,110],[5.9,110],[6.9,120],[8.0,120],[8.9,130],[10.9,130],[12.0,140],[13.9,140],[15.0,160],[17.0,160],[17.9,120],[20.9,120],[21.8,130],[24.9,130],[26.0,140],[27.9,140],[28.8,160],[31.0,160],[31.9,120],[34.9,120],[35.8,130],[38.9,130],[40.0,120],[40.9,120],[41.9,110],[42.8,100],[48.9,100]]},
 33:{"end":35,"unit":"bpm","xUnit":"min","points":[[0,100],[2.9,100],[3.9,110],[4.9,110],[5.9,120],[6.9,130],[7.9,130],[8.9,120],[9.9,140],[11.9,140],[12.9,120],[13.9,120],[14.9,140],[16.9,140],[17.9,120],[18.9,120],[19.9,140],[22.0,140],[23.0,120],[24.0,120],[25.0,140],[27.0,140],[28.0,130],[29.0,120],[30.0,110],[31.0,100],[34.0,100]]},
 34:{"end":60,"unit":"bpm","xUnit":"min","points":[[0,100],[1.0,100],[1.9,110],[4.0,110],[4.9,120],[6.8,120],[7.9,130],[9.0,130],[9.9,160],[11.8,160],[12.9,130],[14.0,130],[14.9,160],[17.0,160],[17.9,130],[19.0,130],[19.8,160],[22.0,160],[22.8,130],[23.9,130],[25.0,160],[27.0,160],[27.8,130],[28.9,130],[30.0,160],[31.9,160],[33.0,130],[33.9,130],[34.9,160],[36.9,160],[38.0,130],[38.8,130],[39.9,160],[41.9,160],[42.9,130],[43.8,130],[44.9,160],[46.8,160],[47.9,130],[49.0,130],[49.9,120],[51.8,120],[52.9,110],[54.8,110],[55.9,100],[58.9,100]]},
 35:{"end":70,"unit":"bpm","xUnit":"min","points":[[0,100],[0.9,100],[1.9,110],[4.0,110],[5.0,120],[7.0,120],[8.0,130],[9.0,130],[10.0,160],[11.0,170],[12.0,170],[13.0,130],[13.7,160],[14.8,170],[15.8,170],[16.8,130],[17.8,160],[18.8,170],[19.8,170],[20.8,130],[21.8,160],[22.8,170],[23.8,170],[24.8,130],[25.8,160],[26.8,170],[27.8,130],[28.8,160],[29.8,170],[30.8,170],[31.8,130],[32.9,160],[33.8,170],[34.8,170],[35.9,130],[36.9,160],[37.9,170],[38.9,170],[39.9,130],[40.9,160],[41.9,170],[42.9,170],[43.9,130],[44.9,160],[45.9,170],[46.7,170],[47.6,130],[48.7,160],[49.7,170],[50.7,170],[51.7,130],[52.7,160],[53.7,170],[54.7,170],[55.7,130],[59.7,130],[60.7,120],[63.7,120],[64.7,110],[66.8,110],[67.7,100],[68.7,100]]},
 36:{"end":60,"unit":"bpm","xUnit":"min","points":[[0,100],[1.0,110],[1.9,120],[2.9,120],[4.1,130],[5.9,110],[7.1,120],[8.0,110],[19.1,110],[20.0,130],[30.2,130],[31.2,140],[40.5,140],[41.4,130],[42.3,135],[46.5,135],[47.4,120],[48.6,120],[49.5,130],[50.4,130],[51.6,135],[52.5,135],[53.7,120],[54.6,120],[55.5,110],[56.7,110],[57.6,120],[58.5,110],[59.7,100]]},
 37:{"end":25,"unit":"bpm","xUnit":"min","points":[[0.1,90],[1.1,90],[2.0,95],[2.9,100],[4.0,100],[5.0,110],[5.9,100],[7.0,100],[7.9,105],[8.9,110],[9.8,120],[10.9,120],[11.8,110],[12.8,105],[13.7,100],[14.8,105],[15.7,110],[16.7,130],[17.7,120],[18.7,110],[19.6,100],[20.6,100],[21.6,85],[22.6,90],[23.5,90]]},
 38:{"end":40,"unit":"bpm","xUnit":"min","points":[[0.5,85],[2.6,85],[3.6,90],[4.5,95],[5.5,95],[6.4,90],[7.4,90],[8.6,95],[9.5,105],[10.5,110],[11.4,115],[12.4,120],[13.6,125],[16.4,125],[17.4,120],[18.3,115],[19.5,110],[20.5,105],[21.4,110],[22.4,115],[23.4,120],[24.5,125],[27.4,125],[28.3,105],[29.3,95],[30.5,130],[31.4,105],[32.4,100],[33.3,95],[34.3,90],[35.5,85],[36.4,85],[37.4,90],[38.3,85],[39.3,85]]},
 39:{"end":180,"unit":"m","xUnit":"km","points":[[0.1,10],[1.3,270],[3.1,110],[4.4,170],[6.2,70],[7.5,180],[8.7,130],[10.6,280],[11.9,270],[13.1,350],[15.0,290],[16.3,440],[18.1,440],[19.4,490],[20.6,330],[22.5,610],[23.7,530],[25.6,540],[26.9,490],[28.1,540],[30.0,130],[31.2,140],[33.1,60],[34.3,150],[35.6,130],[37.5,170],[38.7,280],[40.0,280],[41.8,330],[43.1,200],[44.9,320],[46.2,530],[47.4,620],[49.3,500],[50.6,570],[52.5,540],[53.7,740],[55.0,620],[56.8,670],[58.1,260],[59.3,260],[61.2,530],[62.4,450],[64.3,610],[65.6,490],[66.8,650],[68.7,560],[69.9,680],[71.8,500],[73.0,540],[74.3,540],[76.2,450],[77.4,1490],[78.6,1410],[80.5,1490],[81.8,930],[83.6,1030],[84.9,1020],[86.1,990],[88.0,1180],[89.2,700],[91.2,800],[92.4,650],[93.7,750],[95.5,610],[96.8,670],[98.6,400],[99.9,400],[101.1,810],[103.0,760],[104.3,880],[105.5,700],[107.4,720],[108.6,660],[110.5,780],[111.7,670],[113.0,880],[114.8,780],[116.1,900],[118.0,850],[119.2,850],[120.5,680],[122.3,710],[123.6,700],[124.8,780],[126.7,810],[127.9,1230],[129.8,1190],[131.1,1230],[132.3,1220],[134.2,1270],[135.4,990],[137.3,1030],[138.5,970],[139.8,1010],[141.7,800],[142.9,840],[144.1,570],[146.0,620],[147.3,450],[149.1,460],[150.4,390],[151.6,450],[153.5,390],[154.7,450],[156.6,320],[157.9,320],[159.1,280],[161.0,280],[162.2,310],[164.1,280],[165.3,280],[166.6,330],[168.5,280],[169.8,280],[171.0,290],[172.9,480],[174.1,590],[176.0,590],[177.2,330]]},
 40:{"end":181,"unit":"m","xUnit":"km","points":[[0.4,400],[3.5,400],[6.0,380],[9.2,350],[11.7,400],[14.8,380],[17.3,430],[20.5,410],[23.0,490],[26.1,490],[28.7,410],[31.8,380],[34.3,370],[37.5,440],[40.6,510],[43.1,550],[46.3,410],[48.8,430],[51.9,440],[54.5,470],[57.6,380],[60.1,430],[63.3,400],[65.8,380],[69.0,370],[71.5,430],[74.6,400],[77.8,470],[80.3,460],[83.4,440],[85.9,400],[91.6,400],[94.8,380],[97.2,350],[100.4,400],[102.9,380],[106.0,430],[109.2,410],[111.7,490],[114.9,490],[117.4,410],[120.5,380],[123.0,370],[126.2,440],[128.7,510],[131.8,550],[134.3,410],[137.5,430],[140.0,440],[143.2,470],[146.3,380],[148.8,430],[152.0,400],[154.5,380],[157.6,370],[160.2,430],[163.3,400],[165.8,470],[169.0,460],[171.5,440],[174.7,400],[180.3,400]]},
 41:{"end":181,"unit":"m","xUnit":"km","points":[[0,0],[6.4,50],[12.7,200],[18.3,30],[24.6,30],[30.9,100],[37.3,80],[43.7,230],[50.0,200],[55.6,350],[61.9,180],[68.3,10],[74.6,10],[80.9,200],[87.3,30],[92.9,250],[99.2,250],[105.6,300],[111.9,250],[118.3,580],[124.6,300],[130.1,350],[136.5,250],[142.8,530],[149.2,30],[155.5,50],[161.9,200],[167.4,30],[173.8,100],[180.1,10]]},
 42:{"end":10,"unit":"W","xUnit":"min","points":[[0,50],[1.0,50],[2.0,70],[3.0,95],[3.9,50],[4.9,50],[5.9,25],[6.9,50],[7.9,25],[8.9,25]]},
 43:{"end":15,"unit":"W","xUnit":"min","points":[[0.1,50],[1.0,50],[2.0,95],[3.0,95],[4.0,75],[5.0,75],[6.0,95],[7.0,75],[7.9,75],[9.0,50],[10.0,75],[11.0,50],[12.0,25],[13.9,25]]},
 44:{"end":20,"unit":"W","xUnit":"min","points":[[0,50],[1.0,50],[2.1,75],[3.1,100],[4.2,150],[5.2,125],[6.3,125],[7.3,150],[8.4,150],[9.4,125],[10.5,125],[11.5,100],[12.6,100],[13.6,75],[14.7,100],[15.7,75],[16.8,50],[18.9,50],[19.9,25]]},
 45:{"end":13,"unit":"W","xUnit":"min","points":[[0,60],[2,80],[3.5,100],[4.7,120],[5.7,140],[6.55,160],[7.3,180],[7.97,200],[8.57,220],[9.12,240],[9.62,260],[10.08,280],[10.52,300],[10.92,320],[11.28,340],[11.63,360],[11.97,380],[12.28,400],[12.58,420]]},
 46:{"end":17,"unit":"W","xUnit":"min","points":[[0,120],[1.47,140],[2.72,160],[3.82,180],[4.8,200],[5.68,220],[6.48,240],[7.22,260],[7.88,280],[8.52,300],[9.1,320],[9.65,340],[10.17,360],[10.67,380],[11.13,400],[11.57,420],[11.98,440],[12.38,460],[12.77,480],[13.13,500],[13.48,520],[13.82,540],[14.15,560],[14.47,580],[14.77,600],[15.07,620],[15.35,640],[15.62,660],[15.88,680],[16.15,700],[16.4,720]]},
 52:{"end":181,"unit":"m","xUnit":"km","points":[[0,10],[10.0,170],[20.2,150],[29.5,130],[39.7,70],[49.8,160],[60.0,140],[70.2,40],[80.4,140],[89.7,40],[99.9,180],[110.0,200],[120.2,60],[130.4,60],[139.7,120],[149.9,220],[160.1,200],[170.3,180],[180.3,160]]},
 53:{"end":254,"unit":"m","xUnit":"km","points":[[0.5,20],[14.9,90],[29.1,100],[42.2,30],[56.5,40],[70.9,140],[85.2,40],[98.3,50],[112.7,90],[126.9,20],[141.2,30],[154.3,40],[168.7,50],[183.0,50],[197.2,120],[211.6,160],[224.7,90],[238.9,160],[253.2,70]]},
 54:{"end":219,"unit":"m","xUnit":"km","points":[[0.9,240],[13.1,230],[25.5,280],[36.7,80],[49.1,170],[61.5,160],[73.8,140],[85.1,70],[97.4,100],[109.8,100],[122.1,80],[133.4,50],[145.7,50],[158.1,90],[170.5,50],[182.7,70],[194.1,50],[206.4,80],[218.8,140]]},
 55:{"end":217,"unit":"m","xUnit":"km","points":[[0.9,130],[13.2,70],[26.5,70],[38.8,20],[51.2,50],[64.6,10],[76.9,90],[89.2,40],[102.5,60],[127.2,60],[140.6,50],[152.9,80],[166.2,120],[178.6,130],[190.9,150],[204.3,250],[216.6,240]]},
 56:{"end":253,"unit":"m","xUnit":"km","points":[[0.5,70],[13.6,100],[25.5,140],[38.6,260],[50.4,180],[76.6,180],[88.4,140],[101.5,120],[113.4,110],[139.6,110],[151.4,100],[164.5,70],[176.4,120],[189.4,70],[201.4,90],[214.4,140],[227.5,170],[239.3,190],[252.3,240]]},
 57:{"end":209,"unit":"m","xUnit":"km","points":[[1.3,130],[13.8,100],[27.4,150],[40.0,80],[52.5,130],[66.1,130],[78.7,150],[92.2,130],[104.8,150],[117.4,80],[130.9,100],[143.5,80],[156.0,20],[169.5,60],[182.1,50],[194.7,30],[208.2,20]]},
 58:{"end":188,"unit":"m","xUnit":"km","points":[[1.0,30],[11.5,10],[23.0,20],[33.5,60],[45.0,70],[55.6,30],[67.1,100],[77.7,40],[89.1,40],[99.7,90],[111.2,70],[121.7,70],[133.2,80],[143.8,50],[154.4,90],[165.8,150],[176.4,40],[187.9,40]]},
 59:{"end":159,"unit":"m","xUnit":"km","points":[[1.4,60],[12.5,20],[23.5,20],[34.7,50],[46.5,100],[57.6,90],[68.8,100],[79.8,90],[91.0,60],[102.1,90],[113.2,130],[124.3,230],[136.3,250],[147.3,290],[158.5,210]]},
 60:{"end":188,"unit":"m","xUnit":"km","points":[[0.7,170],[13.9,220],[27.3,360],[40.6,740],[54.0,1450],[67.2,480],[80.6,670],[94.0,1030],[107.3,2070],[120.5,840],[133.9,1450],[147.3,670],[160.6,760],[173.8,1550],[187.2,930]]},
 61:{"end":253,"unit":"m","xUnit":"km","points":[[1.1,580],[13.1,410],[24.9,770],[36.9,560],[48.8,1020],[60.7,460],[72.7,370],[84.6,390],[96.6,490],[108.5,600],[120.4,1210],[132.3,670],[144.2,460],[156.2,580],[168.1,670],[180.1,1380],[192.0,2360],[205.1,1820],[217.1,1490],[228.9,1940],[240.7,1310],[252.7,2170]]},
 62:{"end":194,"unit":"m","xUnit":"km","points":[[1.4,1100],[16.0,1750],[30.6,2340],[45.2,1400],[60.7,720],[75.3,1400],[90.0,1190],[104.5,940],[119.2,290],[133.8,520],[148.4,290],[163.0,110],[178.5,110],[193.1,70]]},
 63:{"end":59,"unit":"m","xUnit":"km","points":[[1.3,560],[15.6,410],[29.9,1260],[44.1,990],[58.5,560]]},
 64:{"end":206,"unit":"m","xUnit":"km","points":[[0.6,570],[14.3,1140],[28.0,550],[41.9,400],[54.7,140],[68.4,240],[82.1,290],[96.0,350],[109.7,220],[123.4,180],[137.3,180],[150.0,250],[163.8,400],[177.5,590],[191.3,740],[205.1,1810]]},
 65:{"end":147,"unit":"m","xUnit":"km","points":[[1.3,680],[11.8,680],[22.2,1200],[32.7,1920],[42.6,1180],[53.0,480],[63.5,390],[74.0,1350],[84.4,1990],[95.0,1350],[104.8,960],[115.2,460],[125.7,680],[136.3,1230],[146.7,1990]]},
 66:{"end":210,"unit":"m","xUnit":"km","points":[[1.4,1350],[12.3,1410],[23.3,510],[34.4,460],[45.5,380],[56.4,400],[67.4,910],[78.5,500],[89.6,1150],[99.6,640],[110.5,1460],[121.5,1070],[132.6,890],[143.7,1590],[154.6,500],[165.6,730],[176.7,640],[187.8,690],[198.7,1680],[209.7,970]]},
 67:{"end":186,"unit":"m","xUnit":"km","points":[[1.8,930],[15.1,770],[28.4,980],[41.6,1360],[54.1,450],[67.3,440],[80.6,1410],[93.9,1740],[107.1,1170],[120.5,1080],[132.9,1430],[146.1,920],[159.4,770],[172.8,740],[186.0,640]]},
 68:{"end":215,"unit":"m","xUnit":"km","points":[[0.6,660],[12.7,520],[26.0,500],[38.1,480],[51.3,450],[63.5,790],[75.7,890],[88.9,440],[101.0,840],[114.2,510],[126.4,320],[138.6,410],[151.8,220],[163.9,190],[189.3,190],[201.5,180],[214.7,180]]},
 69:{"end":177,"unit":"m","xUnit":"km","points":[[1.1,140],[12.8,140],[24.6,500],[36.4,420],[47.4,350],[59.2,1270],[70.9,330],[82.6,680],[94.4,360],[106.2,410],[118.0,990],[129.0,450],[140.8,380],[152.5,290],[164.3,250],[176.1,290]]},
 70:{"end":174,"unit":"m","xUnit":"km","points":[[1.1,320],[11.7,380],[22.4,320],[33.1,300],[44.6,270],[55.3,260],[66.0,270],[76.8,290],[87.5,330],[98.2,220],[108.9,260],[119.5,270],[130.2,200],[141.8,190],[152.5,210],[163.2,240],[173.9,280]]},
 71:{"end":65,"unit":"m","xUnit":"km","points":[[0.6,150],[16.6,140],[32.4,180],[48.5,120],[64.5,150]]},
 72:{"end":152,"unit":"m","xUnit":"km","points":[[0.7,150],[9.1,140],[17.6,130],[25.5,60],[34.0,80],[42.6,100],[51.1,40],[58.9,60],[67.5,60],[151.4,60]]},
};
function detailsFor(n) {
 if(programDetails[n])return programDetails[n];
 if(n>=52&&n<=72)return ['Tour de France 1997 · Etappe '+(n-51),'Wettkampfprofil','Streckenabhängige Last, kein festes Watt-Zeit-Profil.',n===52?43:n<=62?44:45];
 return ['','','',25];
}
function drawProgramPreview(n) {
 const profile=digitizedProgramProfiles[n],canvas=el('programProfileChart'),points=profile?.points;
 el('previewGraph').hidden=!points;
 el('previewGraphNote').textContent=n===1?'Stufenprofil gemäß Herstelleranleitung.':n===18?'Originaldiagramm 8008 TRS: Linie endet bei ca. 11 Min., Text nennt 20 Min. Keine Ergänzung erfunden.':n===45||n===46?'Conconi: beschriftete Stützpunkte aus der Herstellerzeichnung. Testgrenzen gemäß Text, keine Belastungsempfehlung.':'Originaldiagramm 8008 TRS digitalisiert (Näherung, keine exakten Cockpit-Sollwerte).';
 if(!points||!canvas.getContext)return;
 const w=canvas.clientWidth,h=canvas.clientHeight;if(!w||!h)return;
 const ctx=canvas.getContext('2d');if(!ctx)return;
 const dpr=Math.min(3,window.devicePixelRatio||1);
 const bw=Math.round(w*dpr),bh=Math.round(h*dpr);
 if(canvas.width!==bw)canvas.width=bw;if(canvas.height!==bh)canvas.height=bh;
 ctx.setTransform(bw/w,0,0,bh/h,0,0);
 const left=profile.unit==='m'?48:40,right=w-14,top=29,bottom=h-45;
 if(right<=left)return;
 const max=Math.ceil(Math.max(...points.map(p=>p[1]))/(profile.unit==='m'?500:100))*(profile.unit==='m'?500:100);
 const end=profile.end,x=v=>left+v/end*(right-left),y=v=>bottom-v/max*(bottom-top);
 const style=getComputedStyle(canvas),color=k=>style.getPropertyValue(k).trim();
 ctx.clearRect(0,0,w,h);ctx.font='12px system-ui';ctx.lineWidth=1;ctx.fillStyle=color('--muted');ctx.strokeStyle=color('--line');
 canvas.setAttribute('aria-label',(profile.unit==='m'?'Höhenprofil':profile.unit==='bpm'?'Pulsprofil':'Wattprofil')+' über '+(profile.xUnit==='km'?'Distanz':'Zeit'));
 const yTitle=profile.unit==='m'?'Höhe (m)':profile.unit==='bpm'?'Zielpuls (bpm)':'Leistung (W)';
 const xTitle=profile.xUnit==='km'?'Distanz (km)':'Zeit (min)';
 ctx.textAlign='left';ctx.fillText(yTitle,left,14);
 const divisions=h>=175?4:2;
 ctx.textAlign='right';for(let i=0;i<=divisions;i++){
  const val=max*i/divisions;
  ctx.beginPath();ctx.moveTo(left,y(val));ctx.lineTo(right,y(val));ctx.stroke();
  ctx.fillText(String(val),left-6,y(val)+4);
 }
 const labelWidth=Math.max(42,ctx.measureText(String(end)).width+16);
 const capacity=Math.max(1,Math.floor((right-left)/labelWidth));
 const raw=end/capacity,step=[1,2,5,10,15,20,30,40,50,60,100,150,200,300].find(v=>v>=raw)||end;
 let lastLabelRight=-Infinity;
 function tick(t,alignment){
  const xx=x(t),label=String(t),tw=ctx.measureText(label).width;
  const start=alignment==='left'?xx:alignment==='right'?xx-tw:xx-tw/2;
  if(start<lastLabelRight+7)return;
  ctx.beginPath();ctx.moveTo(xx,top);ctx.lineTo(xx,bottom);ctx.stroke();
  ctx.textAlign=alignment;ctx.fillText(label,xx,bottom+17);
  lastLabelRight=start+tw;
 }
 tick(0,'left');
 for(let t=step;t<end;t+=step)tick(t,'center');
 tick(end,'right');
 ctx.textAlign='center';ctx.fillText(xTitle,(left+right)/2,h-5);
 ctx.beginPath();points.forEach(([t,v],i)=>i?ctx.lineTo(x(t),y(v)):ctx.moveTo(x(t),y(v)));
 ctx.strokeStyle=color(profile.unit==='bpm'?'--pulse-line':profile.unit==='m'?'--green':'--accent');ctx.lineWidth=2;ctx.stroke();
}
const redrawProgramPreview=()=>drawProgramPreview(Number(select.value));
window.addEventListener?.('resize',redrawProgramPreview);
if(typeof ResizeObserver==='function')new ResizeObserver(redrawProgramPreview).observe(el('programProfileChart'));
function describeProgram(){
 const o=select.selectedOptions[0];
 const n=Number(o?.value),d=detailsFor(n);
 el('previewName').textContent=o?.textContent||'';
 el('previewFacts').textContent=o?d[0]:'';
 el('previewAudience').textContent=o?d[1]:'';
 el('programDescription').textContent=o?(d[2]||o.dataset.description):'';
 el('previewSource').href='https://daum-electronic.de/wp-content/uploads/2022/02/TRS_8008.pdf#page='+(d[3]+3);
 if(el('previewGraph').dataset.program!==String(n)){el('previewGraph').dataset.program=String(n);drawProgramPreview(n);}
 el('programSwitch').disabled=programPosting||!latestStatus?.canSelectProgram||!o||Number(o.value)===latestStatus.run?.program;
 renderFavorites();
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
function validLimitFields(wattOnly=false){
 const w=Number(limitW.value),p=Number(limitP.value);
 return limitW.value!==''&&Number.isInteger(w)&&(w===0||(w>=25&&w<=800&&w%5===0))&&
  (wattOnly||(limitP.value!==''&&Number.isInteger(p)&&(p===0||(p>=80&&p<=199))));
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
  if(knownW&&limitError.startsWith('Trainingslimits quittiert')){limitDirty=false;limitPulseDirty=false;}
  limitAttempt=null;
 }
 if(!limitDirty&&!limitPosting&&limitAttempt===null){
  limitW.value=run?(knownW?w:t.profileLimitW??''):'';
  limitP.value=run?(knownP?p:t.profileLimitBpm??''):'';
 }
 el('wattLimitLabel').textContent=knownW?'Zuletzt quittiert: '+limitValue(w,'W'):'Profil zuletzt gelesen: '+limitValue(t.profileLimitW,'W');
 el('pulseLimitLabel').textContent=knownP?'Zuletzt quittiert: '+limitValue(p,'bpm'):'Profil zuletzt gelesen: '+limitValue(t.profileLimitBpm,'bpm');
 const idle=!!run&&run.person>=1&&!data?.profileWriteBusy&&!limitPosting&&limitAttempt===null;
 const both=idle&&!!data?.canSetPersonControl;
 const watt=idle&&(data?.canSetWattLimit??both);
 limitW.disabled=!watt;limitP.disabled=!both;
 el('trainingLimitsSet').disabled=!watt||!validLimitFields(!both||!limitPulseDirty);
 el('trainingLimitsSet').textContent=both?'Temporäre Limits übertragen':'Wattgrenze übertragen';
 el('trainingLimitsState').textContent=limitPosting||waiting||limitAttempt!==null?'Limits werden übertragen …':limitError||(!run?'Keine aktuellen Cockpit-Daten.':!watt?'Cockpit-Schreibpfad momentan nicht verfügbar.':!both?'Wattgrenze änderbar · Pulsgrenze nur im Stillstand.':'0 = kein Limit · nur temporär, Wirkung am Cockpit prüfen.');
}
for(const input of [limitW,limitP])input.addEventListener('input',()=>{limitDirty=true;if(input===limitP)limitPulseDirty=true;limitError='';renderLimits(latestStatus,latestStatus?.run,latestStatus?.training);});
lf.addEventListener('submit',async e=>{
 e.preventDefault();
 const wattOnly=limitP.disabled||!limitPulseDirty;
 if(el('trainingLimitsSet').disabled||!validLimitFields(wattOnly))return;
 const context=trainingContext;
 const params=new URLSearchParams(new FormData(lf));params.set('action','training-limits');
 if(wattOnly){params.set('wattOnly','1');params.delete('pulse');}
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
function validPulseField(){
 const p=Number(pulseInput.value);
 return pulseInput.value!==''&&Number.isInteger(p)&&p>=80&&p<=199;
}
function renderPulseControl(data,run,t={}){
 const cardio=run?.program===47,ack=cardio&&Number.isFinite(t.lastPulseAck);
 const reference=ack?t.lastPulseAck:t.profileCardioBpm;
 el('pulseOption').hidden=!cardio;
 if(!pulseDirty) {
  const value=cardio&&Number.isFinite(reference)&&reference>=80&&reference<=199?String(reference):'';
  if(pulseInput.value!==value)pulseInput.value=value;
 }
 const allowed=cardio&&run.person>=1&&!!data?.canSetPersonControl&&!data?.profileWriteBusy;
 pulseInput.disabled=!allowed;el('trainingPulseSet').disabled=!allowed||!validPulseField();
 el('pulseOptionNote').textContent=ack?'Zuletzt quittiert: '+valueWithUnit(reference,'bpm')+' · Cockpit prüfen.':
  Number.isFinite(reference)?'Profil zuletzt gelesen: '+valueWithUnit(reference,'bpm')+' · kein aktiver Sollwert bestätigt.':'Kein Zielpuls bekannt.';
 el('trainingPulseState').textContent=cardio?(t.pulseState||''):'';
}
pulseInput.addEventListener('input',()=>{pulseDirty=true;renderPulseControl(latestStatus,latestStatus?.fresh?latestStatus.run:null,latestStatus?.training);});
pf.addEventListener('submit',e=>{if(el('trainingPulseSet').disabled||!validPulseField())e.preventDefault();});
// Shared manual/Cardio power endpoint. Never send a command on refresh.
const powerButtons=[['powerMinus15',-15],['powerMinus5',-5],['powerPlus5',5],['powerPlus15',15]];
let powerPosting=false,powerError='';
function renderPowerControl(run,t={}){
 const supported=run?.program===0||run?.program===47;
 const base=t.adjustmentBase,maximum=t.adjustmentMax,requested=t.adjustmentRequested,ack=t.adjustmentAck;
 el('trainingPowerControl').hidden=!supported;
 el('trainingPowerBase').textContent=Number.isFinite(base)?'Ist: '+base+' W':'';
 for(const [id,delta] of powerButtons)
  el(id).disabled=!supported||powerPosting||!Number.isFinite(base)||!Number.isFinite(maximum)||base+delta<25||base+delta>maximum||Number.isFinite(requested);
 el('trainingPowerState').textContent=!supported?'':powerError||
  (powerPosting||Number.isFinite(requested)?'Wattbefehl wird übertragen …':
   /abgebrochen|außerhalb|inzwischen geändert|Quittierung fehlt|Keine gültige/i.test(t.adjustmentState||'')?t.adjustmentState:
   run.program===47&&Number.isFinite(ack)?'Letzter Wattbefehl quittiert: '+ack+' W · Cardio regelt weiter':
   !Number.isFinite(base)?'Bei eindeutigen aktuellen Wattwerten während des Tretens verfügbar.':
   run.program===47?'Cardio regelt die Leistung weiterhin automatisch.':'');
}
for(const [id,delta] of powerButtons)el(id).addEventListener('click',async()=>{
 if(el(id).disabled||powerPosting)return;
 const data=latestStatus,run=data?.run,t=data?.training;
 if(!data?.fresh||!run||!Number.isFinite(t?.adjustmentBase))return;
 const context=trainingContext;
 const params=new URLSearchParams({token:field(pf,'token').value,action:'training-power',
  person:run.person,program:run.program,base:t.adjustmentBase,delta});
 powerPosting=true;powerError='';renderPowerControl(run,t);
 try{
  const response=await fetch('/control/action',{method:'POST',body:params,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error(await response.text());
 }catch(e){if(context===trainingContext)powerError=e.message||'Keine Antwort. Cockpit prüfen.';}
 finally{
  powerPosting=false;
  // Do not re-enable buttons from the pre-write snapshot. Refresh only.
  if(context===trainingContext)renderPowerControl(latestStatus?.fresh?latestStatus.run:null,{});
  refreshLive();
 }
});
function renderProgram(data){
 const run=data?.fresh?data.run:null,t=data?.training||{},n=run?.program,o=catalogue.get(n);
 const context=run?run.person+':'+n:null;
 if(context!==trainingContext){
  trainingContext=context;selecting=false;group.value='all';filterPrograms('all',n);
  pf.reset();field(pf,'slot').value=run?.person??'';field(pf,'activeProgram').value=n??'';
  limitDirty=false;limitPulseDirty=false;limitAttempt=null;limitError='';lf.reset();field(lf,'slot').value=run?.person??'';field(lf,'activeProgram').value=n??'';
  pulseDirty=false;powerError='';
 }
 if(!selecting&&run&&catalogue.has(n))select.value=String(n);
 latestStatus=data;describeProgram();
 // Browsing is read-only and available while riding; only Apply is gated.
 el('programGroup').disabled=false;select.disabled=false;
 el('programChangeHint').textContent=data?.programBlockReason||(!run?'Keine aktuellen Cockpit-Daten.':!t.stationary?'Zum Programmwechsel zuerst aufhören zu treten.':!data.canSelectProgram?'Cockpit-Vorgang läuft oder Schreibzugriff nicht verfügbar.':'Wechsel im Stillstand. Eine bestehende FTMS-Steuerung wird dabei freigegeben.');
 el('currentMark').textContent=run&&data.programMark?'· '+data.programMark:'';
 el('currentProgram').textContent=run?(data.programName||'Programm '+n):'—';
 el('currentDescription').textContent=run?o?.dataset.description||'':'';
 const cardio=n===47, rpm=n===48||n===50||n===51, manual=n===0;
 el('manualFitnessLink').hidden=!manual;
 el('rpmOption').hidden=!rpm;el('wattOption').hidden=!(manual&&Number.isFinite(t.confirmedW));
 const pulseAck=cardio&&Number.isFinite(t.lastPulseAck);
 renderPulseControl(data,run,t);
 el('rpmOptionValue').textContent=valueWithUnit(t.profileRpm,'U/min');
 el('wattOptionValue').textContent=valueWithUnit(t.confirmedW,'W');
 renderLimits(data,run,t);
 renderPowerControl(run,t);
 el('programOptionHint').textContent=!run?'Keine aktuellen Cockpit-Daten.':
  cardio?'Zielpuls und Pulsgrenze im Stillstand. Leistung und Wattgrenze auch beim Treten.':
  manual?'Leistung über Webinterface, Cockpit oder kompatible App einstellen.':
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
 window.setTrainingReferences?.(run?{watts:manual?t.confirmedW:null,wattsLabel:'Soll quittiert',wattLimit:t.wattLimitW,wattLimitLabel:t.wattLimitTemporary?'Wattgrenze (quittiert)':'Wattgrenze (Profil zuletzt gelesen)',pulse:cardio?(pulseAck?t.lastPulseAck:t.profileCardioBpm):null,pulseLabel:pulseAck?'Zielpuls zuletzt quittiert':'Cardio-Profilwert (zuletzt gelesen)'}:null);
}
let readPending=false,readSubmitting=false,readContext=null;
el('readCockpit').addEventListener('click',async()=>{
 if(el('readCockpit').disabled||readPending)return;
 readPending=true;readSubmitting=true;readContext=trainingContext;
 el('readCockpit').disabled=true;el('readCockpitState').textContent='Cockpit-Daten werden gelesen …';
 try{
  const params=new URLSearchParams({token:field(pf,'token').value,action:'person-read'});
  const response=await fetch('/control/action',{method:'POST',body:params,cache:'no-store'});
  if(response.status===401){location.assign('/login');return;}
  if(!response.ok)throw Error(await response.text());
 }catch(e){readPending=false;el('readCockpitState').textContent=e.message||'Abfrage fehlgeschlagen.';}
 finally{readSubmitting=false;refreshLive();}
});
function renderLive(data){
 const run=data?.fresh?data.run:null;
 window.renderConnections(data);
 window.renderPersonSwitch?.(data?.personSwitch);
 el('clockBatteryNotice').hidden=!data?.clockBatteryHint;
 renderProgram(data);
 const t=data?.training;
 window.setChartPerson?.(run?.person??null);
 el('readCockpit').disabled=!data?.canReadProfile||readPending;
 if(readPending&&!readSubmitting&&(readContext!==trainingContext||!run||!data?.profileReading)){
  readPending=false;
  el('readCockpitState').textContent=readContext===trainingContext&&data?.profileReadComplete?'Cockpit-Daten aktualisiert.':'Abfrage nicht abgeschlossen.';
  el('readCockpit').disabled=!data?.canReadProfile;
 }
 el('pulseAssessment').textContent=run?data.pulseAssessment||'':'';
 const target=run?.program===47?(t?.lastPulseAck??t?.profileCardioBpm):null;
 const diff=Number.isFinite(target)&&target>0&&Number.isFinite(data?.pulse)&&data.pulse>0?data.pulse-target:null;
 el('pulseDeviation').textContent=diff===null?'':(diff===0?'Entspricht Zielpuls':(diff>0?'+':'−')+Math.abs(diff)+' bpm zum Zielpuls')+(Number.isFinite(t?.lastPulseAck)?' (quittiert)':' (Profil)');
 el('pulseAssessment').style.color=({'Zu niedrig':'var(--accent)','Im Bereich':'var(--green)','Zu hoch':'var(--pulse-line)','Pulswarnung':'var(--pulse-line)','Leistungsreduktion':'var(--pulse-line)'})[data?.pulseAssessment]||'var(--muted)';
 el('livePerson').textContent=run?(run.person===0?'Gast':(data.personLabel||'Person '+run.person)):'—';
 el('personSlot').textContent=run&&run.person>0?'Person '+run.person:'';
 el('trainingState').textContent=!run?'Status unbekannt':t?.stationary===true?'Stillstand':(data.invalidFields&2)?'Bewegungsstatus unklar':'Nicht im Stillstand';
 el('trainingState').classList.toggle('good',!!run);
 el('controlSource').textContent=!run?'Steuerstatus unbekannt':data.ble.controlled?'FTMS-App verbunden · Webbedienung möglich':'Cockpit und Webbedienung';
 for(const [id,key] of [['liveWatts','watts'],['liveRpm','rpm'],['livePulse','pulse'],['liveSpeed','speed']])el(id).textContent=run?(data[key]??'—'):'—';
 el('liveGear').textContent=el('liveGearMore').textContent=run?(run.gear??'—'):'—';
 el('liveDistance').textContent=run?(run.distance/10).toFixed(1)+' km':'—';
 el('liveTime').textContent=run?Math.floor(run.seconds/60)+':'+String(run.seconds%60).padStart(2,'0'):'—';
 el('liveEnergy').textContent=run?(run.energy/10).toFixed(1)+' kJ':'—';
 el('liveRealEnergy').textContent=run&&run.realEnergy!=null?(run.realEnergy/10).toFixed(1)+' kJ':'—';
 el('liveState').textContent=run?(data.invalidFields?'Einzelne Messwerte ungültig':''):(data?'Keine frischen Cockpit-Daten':'Webverbindung unterbrochen');
 renderProgramMessage(data);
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
