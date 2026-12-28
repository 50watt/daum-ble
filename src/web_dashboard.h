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
:root{color-scheme:light;--bg:#f1f5f9;--card:#fff;--ink:#17263a;--muted:#52647a;--line:#dce4ed;--accent:#1769d2;--soft:#eaf2ff;--green:#08775e;--pulse-line:#b8324b;--green-bg:#e1f5ed;--shadow:0 6px 22px #19344f0b}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 -apple-system,BlinkMacSystemFont,"Segoe UI",system-ui,sans-serif}
.shell{max-width:1000px;margin:auto;padding:20px 20px 48px}
.hero{position:relative;overflow:hidden;border-radius:22px;background:linear-gradient(120deg,#102b48,#174b78 70%,#126e80);color:#fff;padding:26px 28px;box-shadow:var(--shadow)}
.hero:after{content:"";position:absolute;right:-60px;top:-150px;width:300px;height:300px;border:1px solid #ffffff30;border-radius:50%;box-shadow:0 0 0 26px #ffffff0b,0 0 0 54px #ffffff09;pointer-events:none}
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
@media(max-width:680px){.shell{padding:12px 12px 32px}.hero{padding:20px;border-radius:17px}.grid{grid-template-columns:1fr}.metrics{grid-template-columns:repeat(2,minmax(0,1fr))}.card{padding:16px}.metric{padding:13px}}
@media(prefers-color-scheme:dark){:root{color-scheme:dark;--bg:#111a26;--card:#1c2938;--ink:#e7eef7;--muted:#afbed0;--line:#344559;--accent:#79b2ff;--soft:#253c59;--green:#82e0bc;--pulse-line:#ff8297;--green-bg:#193d35;--shadow:none}button:not(.secondary),.button{background:#2469bd;color:#fff}}
)CSS";
const String& dashboardStyleVersion() {
    static const String version=assetVersion(dashboardStyle,sizeof(dashboardStyle)-1);
    return version;
}
String dashboardStyleUrl() { return assetUrl("dashboard.css",dashboardStyleVersion()); }
void dashboardStyleAsset() {
    sendWebAsset("text/css; charset=utf-8",dashboardStyle,sizeof(dashboardStyle)-1,dashboardStyleVersion());
}
String dashboardStart(bool control) {
    String page=F(R"HTML(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark"><title>Daum Connect</title>
 )HTML");
    page+="<link rel='stylesheet' href='"+dashboardStyleUrl()+"'>";
    page+=F(R"HTML(</head><body><main class="shell">
<header class="hero"><div class="brand"><div class="mark" aria-hidden="true">
<svg width="26" height="26" viewBox="0 0 24 24" fill="none" stroke="white" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M3 13h4l3-7 4 13 3-6h4"/></svg></div>
<div><div class="eyebrow">Daum Connect</div><h1>)HTML");
    page+=control ? "Konfiguration" : "Training";
    page+=F("</h1></div></div><p>8008 TRS · LEOTRO ESP32-C3</p></header><nav aria-label='Navigation'>");
    page+=control ? F("<a href='/'>Training</a><a href='/config' aria-current='page'>Konfiguration</a>") :
                    F("<a href='/' aria-current='page'>Training</a><a href='/config'>Konfiguration</a>");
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
