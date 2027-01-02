#pragma once
// Internal module included within the application namespace.
// Self-contained dashboard styles work without Internet access.
// Cache only immutable, credential-free static resources. Hash bytes so even
// rebuilding the same version cannot accidentally reuse a different script.
bool webLanLocal();
bool webSessionAuthorized();
String assetVersion(const char* bytes,size_t length) {
    uint32_t hash=2166136261u;
    for (size_t i=0;i<length;++i) { hash^=uint8_t(bytes[i]); hash*=16777619u; }
    char hex[9]; snprintf(hex,sizeof(hex),"%08lx",static_cast<unsigned long>(hash));
    return String(kFirmwareVersion)+"-"+hex;
}
String assetUrl(const char* name,const String& version) {
    return String("/assets/")+name+"?v="+version;
}
uint32_t webAssetCssRequests=0, webAssetJsRequests=0, webAssetPayloadBytes=0;
void sendWebAsset(const char* mime,const char* data,size_t length,const String& version) {
    if (!webLanLocal() || !webSessionAuthorized()) {
        portalWeb.sendHeader("Cache-Control","no-store");
        portalWeb.send(403,"text/plain","Forbidden"); return;
    }
    if (portalWeb.arg("v")!=version) {
        portalWeb.sendHeader("Cache-Control","no-store");
        portalWeb.send(404,"text/plain","Asset version not found"); return;
    }
    portalWeb.sendHeader("Cache-Control","private, max-age=31536000, immutable");
    portalWeb.sendHeader("X-Content-Type-Options","nosniff");
    if (strcmp(mime,"text/css; charset=utf-8")==0) ++webAssetCssRequests;
    else ++webAssetJsRequests;
    webAssetPayloadBytes+=length;
    portalWeb.send_P(200,mime,data,length);
}
static const char dashboardStyle[] PROGMEM=R"CSS(
:root{color-scheme:light;--bg:#f1f5f9;--card:#fff;--ink:#17263a;--muted:#52647a;--line:#dce4ed;--accent:#1769d2;--soft:#eaf2ff;--green:#08775e;--pulse-line:#b8324b;--limit-line:#a2630a;--green-bg:#e1f5ed;--shadow:0 6px 22px #19344f0b}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 -apple-system,BlinkMacSystemFont,"Segoe UI",system-ui,sans-serif}
.shell{max-width:1000px;margin:auto;padding:20px 20px 48px}
.hero{position:relative;overflow:visible;z-index:2;border-radius:22px;background:linear-gradient(120deg,#102b48,#174b78 70%,#126e80);color:#fff;padding:26px 28px;box-shadow:var(--shadow)}
.hero:after{content:"";position:absolute;inset:0;border-radius:inherit;background:radial-gradient(circle at calc(100% - 90px) 0px,transparent 149px,#ffffff30 150px,#ffffff0b 151px 176px,#ffffff09 177px 204px,transparent 205px);pointer-events:none}
.brand{display:flex;align-items:center;gap:12px;position:relative;z-index:1}
.mark{width:44px;height:44px;display:grid;place-items:center;background:#ffffff20;border:1px solid #ffffff35;border-radius:14px}
.eyebrow{font-size:.75rem;font-weight:650;letter-spacing:.13em;text-transform:uppercase;opacity:.8}
h1,h2,p{margin:0}h1{font-size:clamp(1.7rem,4vw,2.4rem);line-height:1.15;letter-spacing:-.04em;margin-top:3px}
.hero p{margin-top:12px;color:#dceaf5;position:relative;z-index:1}
nav{display:flex;gap:8px;margin:16px 0 22px;flex-wrap:wrap}
nav a,.button,button{display:inline-flex;align-items:center;justify-content:center;min-height:44px;border-radius:11px;font:inherit;font-weight:650;text-decoration:none}
nav form{margin:0 0 0 auto}nav form button{margin:0;background:transparent;color:var(--muted);padding:9px 16px}nav a{padding:9px 16px;color:var(--muted);border:1px solid transparent}
nav a[aria-current=page]{color:var(--accent);background:var(--soft);border-color:var(--line)}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}
.card{background:var(--card);border:1px solid var(--line);border-radius:18px;padding:20px;box-shadow:var(--shadow);min-width:0}
.section{font-size:1.15rem;font-weight:700;letter-spacing:-.02em;margin:24px 0 12px}
.card h2{font-size:1.2rem;letter-spacing:-.02em;line-height:1.3}
.muted,.hint{color:var(--muted);font-size:.93rem}
.card p{margin-top:8px}
.metrics{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
.metric{padding:15px 16px}
.metric .label{font-size:.82rem;color:var(--muted);font-weight:600}
.value{font-size:1.17rem;font-weight:700;margin-top:4px;overflow-wrap:anywhere}
.badge{display:inline-flex;align-items:center;gap:7px;border-radius:999px;padding:5px 10px;font-size:.82rem;font-weight:700;background:var(--soft);color:var(--accent)}
.badge.good{color:var(--green);background:var(--green-bg)}
 .wifiBars{display:inline-flex;align-items:flex-end;gap:3px;height:17px;vertical-align:-2px;margin:0 2px}.wifiBars i{width:5px;border-radius:1px;background:var(--line);height:5px}.wifiBars i:nth-child(2){height:9px}.wifiBars i:nth-child(3){height:13px}.wifiBars i:nth-child(4){height:17px}.wifiBars i.filled{background:var(--green)}
.badge:before{content:"";width:8px;height:8px;border-radius:50%;background:currentColor}
form{margin-top:14px}
label{display:block;font-size:.92rem;font-weight:600;margin:12px 0 5px}
input:not([type=checkbox]){width:100%;min-height:44px;border:1px solid var(--line);border-radius:10px;padding:9px 12px;background:var(--bg);color:var(--ink);font:inherit}
.check{display:flex;gap:9px;align-items:flex-start;font-weight:500;line-height:1.4;margin:14px 0}
#wifiManualLabel[hidden]{display:none}
select{font:inherit;width:100%;padding:10px;border:1px solid var(--line);border-radius:8px;background:var(--card);color:var(--ink)}
input[type=checkbox]{width:19px;height:19px;flex:none;margin:1px 0;accent-color:var(--accent)}
button,.button{border:0;background:var(--accent);color:white;padding:10px 16px;cursor:pointer;margin-top:8px}
button.secondary{color:var(--accent);background:var(--soft)}
button:disabled{opacity:.48;cursor:not-allowed}
a:focus-visible,button:focus-visible,input:focus-visible,summary:focus-visible{outline:3px solid #438df0;outline-offset:3px}
.settings{margin-top:16px}
#programMark{display:inline-grid;place-items:center;min-width:48px;min-height:44px;padding:4px 8px;border:1px solid var(--line);border-radius:9px;background:var(--soft);color:var(--accent);font:700 1.5rem ui-monospace,monospace;vertical-align:middle}
summary{cursor:pointer;font-weight:700;min-height:44px;display:list-item;padding:8px 0}
.secret{overflow-wrap:anywhere;border-radius:10px;background:var(--soft);padding:10px 12px}
progress{width:100%;height:12px;accent-color:var(--accent);margin-top:8px}progress[hidden]{display:none}
footer{color:var(--muted);font-size:.8rem;margin-top:22px;text-align:center}footer a{color:inherit;text-decoration:underline}
[hidden]{display:none!important}
.trainingHead{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin:0 0 12px}
.trainingHead .personName{font-size:clamp(1.35rem,4vw,2rem);font-weight:750;line-height:1.2}.trainingHead .badge{margin-left:auto}
.programCard{margin-bottom:12px}.programHead{display:flex;align-items:flex-start;justify-content:space-between;gap:12px;flex-wrap:wrap}.programHead h2{font-size:clamp(1.35rem,4vw,1.9rem)}
.favoritePrograms{margin-top:12px}.favoriteButtons{display:flex;flex-wrap:wrap;gap:8px;margin-top:6px}.favoriteButtons button{margin:0;min-height:44px}.favoriteButtons button.activeFavorite{border:2px solid var(--accent);opacity:1;color:var(--accent)}.programMessage{border:1px solid var(--line);border-radius:10px;padding:10px 12px;font-weight:600;background:var(--bg)}.programMessage[data-kind="3"]{border:2px solid var(--pulse-line);color:var(--pulse-line)}.programMessage[data-kind="2"]{border-color:var(--green);color:var(--green)}
.programOptions{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:10px;margin-top:12px}.programOptions>div{background:var(--bg);border-radius:11px;padding:10px}.programOptions strong{font-size:1.35rem;display:block;font-variant-numeric:tabular-nums}
#pulseOption form{margin:0}.pulseEdit{display:flex;flex-wrap:wrap;align-items:flex-end;gap:8px 12px}.pulseEdit label{flex:1 1 130px;min-width:0;margin:0}.pulseEdit input{font-size:1.25rem;font-weight:600;margin:5px 0 0}.pulseEdit button{margin:0;min-height:44px}.pulseEdit+p{margin-top:5px}
.trainingPowerHead{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-top:12px}.powerAdjustments{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;margin-top:8px}.powerAdjustments button{padding:8px 2px;min-height:44px;white-space:nowrap;margin:0}.programPreview{padding:10px 12px;margin:9px 0;background:var(--bg);border-radius:11px}.programPreview p{margin:5px 0}.programPreview strong{font-size:1.15rem}.limitOptions>label{background:var(--bg);border-radius:11px;padding:10px;margin:0}.limitOptions input{font-size:1.25rem;font-weight:600;margin:5px 0}.limitOptions .hint{display:block}.programCard details{margin-top:12px;border-top:1px solid var(--line)}.programCard form{margin-top:4px}
.trainingMetrics{grid-template-columns:repeat(3,minmax(0,1fr));margin-top:12px}.trainingMetrics .value{font-size:clamp(1.25rem,4.3vw,2.4rem);font-variant-numeric:tabular-nums;line-height:1.15}.trainingMetrics .value small{font-size:.77rem;white-space:nowrap;color:var(--muted)}
.trainingMetrics .metric[data-focus=true]{border:2px solid var(--accent);padding:14px 15px}.trainingMetrics #metricPulse .value{color:var(--pulse-line)}.trainingMetrics #metricRpm .value{color:var(--green)}.trainingMetrics #metricWatts .value{color:var(--accent)}
.trainingSecondary{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px;margin-top:12px}.trainingSecondary .metric{padding:10px}.trainingMore{margin-top:12px}
@media(max-width:680px){.shell{padding:12px 12px 32px}.hero{padding:20px;border-radius:17px}.grid{grid-template-columns:1fr}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.card{padding:16px}.metric{padding:13px}.trainingMetrics{grid-template-columns:repeat(3,minmax(0,1fr))}.trainingMetrics .metric{padding:10px}.trainingMetrics .metric[data-focus=true]{padding:9px}.trainingSecondary{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(prefers-color-scheme:dark){:root{color-scheme:dark;--bg:#111a26;--card:#1c2938;--ink:#e7eef7;--muted:#afbed0;--line:#344559;--accent:#79b2ff;--soft:#253c59;--green:#82e0bc;--pulse-line:#ff8297;--limit-line:#f4bd65;--green-bg:#193d35;--shadow:none}button:not(.secondary),.button{background:#2469bd;color:#fff}}
)CSS";
const String& dashboardStyleVersion() {
    static const String version=assetVersion(dashboardStyle,sizeof(dashboardStyle)-1);
    return version;
}
String dashboardStyleUrl() { return assetUrl("dashboard.css",dashboardStyleVersion()); }
void dashboardStyleAsset() {
    sendWebAsset("text/css; charset=utf-8",dashboardStyle,sizeof(dashboardStyle)-1,dashboardStyleVersion());
}
// Compact common header; updated by each page's existing status response.
void connectionHeaderStyle(String& page) {
    page+=F(R"HTML(<style>
.headerTools{position:relative;display:flex;align-items:center;gap:6px;max-width:100%;margin-left:auto;z-index:3}
.connHeader{position:static;flex:none;margin:0!important;padding:0!important;background:transparent!important;color:inherit;z-index:2}
.connHeader summary{display:flex;align-items:center;gap:12px;min-height:44px;padding:4px 2px;list-style:none;cursor:pointer}
.connHeader summary::-webkit-details-marker{display:none}
.connIcon{display:inline-flex;align-items:center;gap:3px;color:#8998aa;font-size:.75rem;font-weight:700;white-space:nowrap}
.connIcon svg{width:22px;height:22px;stroke:currentColor;fill:none;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round}
.connIcon[data-state=good]{color:#73d9ad}.connIcon[data-state=blue]{color:#83bdff}.connIcon[data-state=bad]{color:#ff9797}
.connIcon[data-state=wait]{color:#ffcf80}.connIcon .slash{display:none}.connIcon[data-state=off] .slash,.connIcon[data-state=idle] .slash{display:block}
.connBars{display:flex;align-items:flex-end;gap:3px;height:19px;color:#8998aa}.connBars i{width:5px;height:5px;background:currentColor;border-radius:1px;opacity:.38}.connBars i:nth-child(2){height:9px}.connBars i:nth-child(3){height:14px}.connBars i:nth-child(4){height:19px}.connBars i.on{color:#73d9ad;opacity:1}
.connDetails{position:absolute;right:0;top:100%;width:min(270px,calc(100vw - 64px));box-sizing:border-box;z-index:10;padding:10px 12px;border:1px solid #53657b;border-radius:12px;background:#1c2938;color:#e7eef7;font:14px/1.5 system-ui;box-shadow:0 6px 20px #0005}.connDetails div+div{margin-top:5px}
.hero .brand{flex-wrap:wrap}.connHeader summary:focus-visible,.configLink:focus-visible{outline:2px solid #83bdff;border-radius:5px}
.configLink{display:grid;place-items:center;flex:none;width:44px;height:44px;color:#dceaf5;border-radius:10px;text-decoration:none}.configLink:hover,.configLink[aria-current=page]{background:#ffffff20;color:#fff}.configLink svg{width:24px;height:24px;stroke:currentColor;fill:none;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
</style>)HTML");
}
void connectionHeader(String& page,bool current=false) {
    page+=F(R"HTML(<div class="headerTools"><details class="connHeader" id="connHeader"><summary aria-label="Verbindungsstatus, Details anzeigen">
<span class="connIcon" id="connDaum" data-state="unknown" aria-label="Daum unbekannt"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M9 3v5m6-5v5M7 8h10v4a5 5 0 0 1-10 0zM12 17v4"/><path class="slash" d="M3 3l18 18"/></svg></span>
<span class="connIcon" id="connBle" data-state="unknown" aria-label="Bluetooth unbekannt"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v18l6-5-12-10m6-3 6 5-12 10"/><path class="slash" d="M3 3l18 18"/></svg><span id="connCount">—</span></span>
<span class="connIcon" id="connWifi" data-state="unknown" aria-label="WLAN unbekannt"><span class="connBars" id="connBars" aria-hidden="true"><i></i><i></i><i></i><i></i></span></span>
</summary><div class="connDetails"><div id="connDaumText">Daum: unbekannt</div><div id="connBleText">Bluetooth: unbekannt</div><div id="connWifiText">WLAN: unbekannt</div></div></details>)HTML");
    page+=F("<a class='configLink' href='/config' aria-label='Konfiguration' title='Konfiguration'");
    if(current)page+=F(" aria-current='page'");
    page+=F(R"HTML(><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M10 2h4l.6 3.1 2 .9 2.7-1.7 2 3.4-2.1 2.4v2.4l2.1 2.4-2 3.4-2.7-1.7-2 .9L14 21h-4l-.6-3.5-2-.9-2.7 1.7-2-3.4 2.1-2.4v-2.4L2.7 7.7l2-3.4L7.4 6l2-.9z"/><circle cx="12" cy="11.5" r="3"/></svg></a></div>
<script>
(()=>{let expiry=0,timer;
 const el=id=>document.getElementById(id);
 function set(id,state,label){const n=el(id);n.dataset.state=state;n.setAttribute('aria-label',label);el(id+'Text').textContent=label;}
 window.renderConnections=d=>{
  clearTimeout(timer);
  if(!d?.fresh)window.setTrainingReferences?.(null);
  const known=typeof d?.fresh==='boolean', ble=d?.ble, rssi=d?.wifiRssiDbm;
  set('connDaum',!known?'unknown':d.fresh?'good':d.serial?.active?'wait':'bad',
      !known?'Daum: unbekannt':d.fresh?'Daum: verbunden':d.serial?.active?'Daum: wartet auf Daten':'Daum: getrennt');
  const count=Number.isInteger(ble?.connected)&&ble.connected>=0?ble.connected:null;
  const capacity=Number.isInteger(ble?.capacity)?ble.capacity:2;
  el('connCount').textContent=count===null?'—':count;
  set('connBle',count===null?'unknown':count?'blue':ble.advertising?'idle':'off',
      count===null?'Bluetooth: unbekannt':count?'Bluetooth: '+count+' von '+capacity+' verbunden':ble.advertising?'Bluetooth: bereit, kein Gerät verbunden':'Bluetooth: nicht verfügbar');
  const level=!Number.isFinite(rssi)?0:rssi>=-55?4:rssi>=-67?3:rssi>=-75?2:1;
  Array.from(el('connBars').children).forEach((b,i)=>b.classList.toggle('on',i<level));
  set('connWifi',level?'good':'unknown',level?'WLAN: '+rssi+' dBm':known?'WLAN: keine Signalangabe':'WLAN: unbekannt');
  expiry=d?Date.now()+6500:0;
  if(d)timer=setTimeout(()=>window.renderConnections(null),6500);
 };
 document.addEventListener('visibilitychange',()=>{if(!document.hidden&&Date.now()>=expiry)window.renderConnections(null);});
 document.addEventListener('click',e=>{const details=el('connHeader');if(details.open&&!details.contains(e.target))details.open=false;});
 document.addEventListener('keydown',e=>{const details=el('connHeader');if(e.key==='Escape'&&details.open){details.open=false;details.querySelector('summary').focus();}});
})();
</script>)HTML");
}
String dashboardStart(bool control) {
    String page=F(R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark"><title>Daum Connect</title>
 )HTML");
    page+="<link rel='stylesheet' href='"+dashboardStyleUrl()+"'>";
    connectionHeaderStyle(page);
    page+=F(R"HTML(</head><body><main class="shell">
<header class="hero"><div class="brand"><div class="mark" aria-hidden="true">
<svg width="26" height="26" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M3 13h4l3-7 4 13 3-6h4"/></svg></div>
<div><div class="eyebrow">Daum Connect</div><h1>)HTML");
    page+=control ? "Konfiguration" : "Training";
    page+=F("</h1></div>");
    connectionHeader(page,control);
    page+=F("</div><p>8008 TRS · LEOTRO ESP32-C3</p></header><nav aria-label='Navigation'>");
    page+=control ? F("<a href='/'>Training</a>") :
                    F("<a href='/' aria-current='page'>Training</a>");
    page+=F("<a href='/fitness'>Fitness+</a><form method='post' action='/logout'><input type='hidden' name='token' value='");
    page+=controlToken;
    page+=F("'><button class='secondary' type='submit'>Abmelden</button></form></nav>");
    return page;
}
void dashboardEnd(String& page) {
    page+=F("<footer><a href='https://github.com/50watt/daum-ble' target='_blank' rel='noopener noreferrer'>Daum Connect Bridge</a> · Firmware ");
    page+=kFirmwareVersion;
    page+=F(R"HTML(</footer><script>
try{
 const notice=sessionStorage.getItem('daumUpdateResult');
 if(notice){
  const node=document.createElement('p');
  node.className='card';node.setAttribute('role','status');
  node.textContent=notice;
  document.querySelector('main').insertBefore(node,document.querySelector('main').firstChild);
  sessionStorage.removeItem('daumUpdateResult');
 }
}catch(_){}
</script></main></body></html>)HTML");
}

// Shared person chooser. The browser receives names and cache availability, never profile bytes.
void appendPersonSwitchJson(String& body) {
    const auto live=webLiveStatus();
    body+=F(",\"personSwitch\":{\"person\":"); body+=live.fresh ? String(live.run.person) : "null";
    body+=F(",\"available\":"); body+=personTestSwitchAvailable() ? "true" : "false";
    body+=F(",\"busy\":"); body+=webPersonSwitchBusy() ? "true" : "false";
    body+=F(",\"success\":"); body+=webPersonSwitchSucceeded() ? "true" : "false";
    body+=F(",\"reason\":"); body+=jsonString(webPersonSwitchReason());
    body+=F(",\"message\":"); body+=jsonString(webPersonTestState());
    body+=F(",\"history\":"); body+=trainingHistory.size() ? "true" : "false";
    body+=F(",\"names\":[");
    for (unsigned i=0;i<daum::maxPerson;++i) {
        if(i) body+=',';
        body+=jsonString(personNames[i].length() ? personNames[i] : "Person "+String(i+1));
    }
    body+=F("]}");
}
void appendPersonSwitchPage(String& page) {
    page+=F(R"HTML(<style>
#openPersonSwitch{background:transparent;color:inherit;padding:0 6px 0 0;margin:0;min-height:44px;border:0;text-align:left;display:inline-flex;align-items:center;gap:6px;max-width:100%;font:inherit;cursor:pointer}
#openPersonSwitch .personChevron{font-size:.85em;color:var(--accent)}
#personSwitchDialog{box-sizing:border-box;width:min(92vw,420px);max-height:85vh;overflow:auto;background:var(--card,#243244);color:var(--ink,#f5f7fb);border:1px solid var(--line);border-radius:16px;padding:18px}
#personSwitchDialog::backdrop{background:#15263d80}#personSwitchDialog h2{margin:0 0 10px;font-size:1.2rem}
#personSwitchList{display:grid;gap:8px}#personSwitchList button{width:100%;margin:0;text-align:left;display:flex;justify-content:space-between;align-items:center;gap:10px;min-height:48px;white-space:normal}
#personSwitchList button small{font-weight:500;max-width:45%;text-align:right}
#personSwitchDialog .personNote{font-size:.86rem;color:var(--muted);margin:10px 0}
#personSwitchFeedback:empty{display:none}
</style><dialog id="personSwitchDialog" aria-labelledby="personSwitchTitle">
<h2 id="personSwitchTitle">Person wechseln</h2><div id="personSwitchList"></div>
<p class="personNote" id="personSwitchReason"></p>
<p class="personNote" id="personSwitchHistory" hidden>Beim Wechsel wird der Trainingsverlauf im Dongle zurückgesetzt.</p>
<p id="personSwitchFeedback" role="status"></p>
<button type="button" class="secondary" id="personSwitchClose">Schließen</button></dialog>
<input type="hidden" id="personSwitchToken" value=")HTML");
    page+=controlToken;
    page+=F(R"HTML(">
<script>
(()=>{const el=id=>document.getElementById(id),dialog=el('personSwitchDialog'),list=el('personSwitchList');
 let status=null,submitting=false,attempted=false,localError='',listKey='',requestedPerson=null;
 function render(){
  const d=status;
  if(!dialog.open)return;
  if(attempted&&!submitting&&d?.success&&!d?.busy&&d.person===requestedPerson){dialog.close();return;}
  const key=JSON.stringify([d?.person,d?.available,d?.names,submitting]);
  if(key!==listKey){listKey=key;list.replaceChildren();
  for(let n=1;n<=4;n++){
   const current=d?.person===n;
   const b=document.createElement('button');b.type='button';b.className='secondary';
   b.disabled=submitting||!d?.available||current;
   const name=document.createElement('span');name.textContent=d?.names?.[n-1]||'Person '+n;
   const note=document.createElement('small');note.textContent=current?'Aktiv':'';
   b.append(name,note);b.addEventListener('click',()=>choose(n));list.append(b);
  }}
  el('personSwitchHistory').hidden=!d?.history;
  el('personSwitchReason').textContent=d?.reason||(!d?'Keine aktuellen Cockpit-Daten.':'');
  el('personSwitchFeedback').textContent=localError||(attempted?(d?.message||'Warte auf Cockpit …'):'');
 }
 async function choose(target){
  const d=status;
  if(submitting||!d?.available||d.person===target)return;
  submitting=true;attempted=true;requestedPerson=target;localError='';render();
  try{
   const body=new URLSearchParams({token:el('personSwitchToken').value,action:'person-switch',
    person:String(d.person),target:String(target),confirm:'yes'});
   const response=await fetch('/control/action',{method:'POST',body,cache:'no-store'});
   if(response.status===401){location.assign('/login');return;}
   if(!response.ok)throw Error(await response.text());
   // Old status cannot enable a second write before the next live poll.
   status=null;
  }catch(e){localError=e.message||'Keine Antwort. Cockpit prüfen.';status=null;}
  finally{submitting=false;render();}
 }
 window.renderPersonSwitch=d=>{status=d||null;render();};
 el('openPersonSwitch').addEventListener('click',()=>{attempted=false;requestedPerson=null;localError='';dialog.showModal();render();});
 el('personSwitchClose').addEventListener('click',()=>dialog.close());
})();
</script>)HTML");
}
