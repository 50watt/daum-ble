const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const header = fs.readFileSync(path.join(__dirname, '../src/web_config.h'), 'utf8');
const cachedScript = header.match(/static const char configScript\[\] PROGMEM=R"JS\(([\s\S]*?)\)JS";/)[1];
new vm.Script(cachedScript);
assert.match(header,/sendWebAsset\("application\/javascript; charset=utf-8",configScript/);
// Password-only web login. The fixed account remains an autofill hint
// and is still used for read-only Basic API access.
const auth=fs.readFileSync(path.join(__dirname,'../src/web_auth.h'),'utf8');
assert.match(auth, /<input id="username" name="username" type="hidden" autocomplete="username" value="daum">/);
assert.doesNotMatch(auth, /<label for="username">/);
assert.match(auth, /autocomplete="current-password"/);
assert.match(auth, /if \(portalWeb.arg\("password"\)!=webPassword\)/);
assert.doesNotMatch(auth, /portalWeb.arg\("username"\)/);
assert.match(auth, /portalWeb.arg\("token"\)!=loginToken/);
assert.match(auth, /now-lastLoginFailure<1000/);
assert.match(auth, /portalWeb.authenticate\("daum",webPassword.c_str\(\)\)/);
assert.doesNotMatch(header, /Cockpit-Temperatur/);
assert.match(header, /ESP32-Chiptemperatur/);
const dashboard=fs.readFileSync(path.join(__dirname,'../src/web_dashboard.h'),'utf8');
assert.match(dashboard,/private, max-age=31536000, immutable/);
assert.match(dashboard,/!webLanLocal\(\) \|\| !webSessionAuthorized\(\)/);
assert.match(dashboard,/portalWeb.arg\("v"\)!=version/);
const portal=fs.readFileSync(path.join(__dirname,'../src/wifi_portal.h'),'utf8');
assert.match(portal,/portalWeb.on\("\/control\/wifi\/scan",HTTP_POST,lanWifiScan\)/);
assert.match(portal,/portalWeb.on\("\/control\/wifi\/save",HTTP_POST,lanWifiSave\)/);
assert.match(portal,/portalWeb.arg\("token"\)!=controlToken/);
assert.match(portal,/WiFi.localIP\(\)!=IPAddress\(0,0,0,0\)/);
assert.match(portal,/provisionStarted\)>40000/);
const wifi=fs.readFileSync(path.join(__dirname,'../src/wifi_ota.h'),'utf8');
// Never force modem sleep off at boot or during provisioning (0.6.34 regression).
assert.doesNotMatch(wifi+portal,/WiFi\.setSleep\s*\(\s*false\s*\)/);
assert.match(portal,/strcmp\(line,"web status"\)==0/);
assert.match(header, /<summary>Firmware-Update · <span/);
assert.match(header, /<summary>Manuelles Update \(Datei\)<\/summary>/);
assert.match(header, /id="onlineProgress"/);
assert.doesNotMatch(header, /Vorbereitung abbrechen|id=['"]updateCancel/);
const block = header.split('// BEGIN update flow')[1].split('// END update flow')[0];
const renderer = header.slice(header.indexOf('function renderUpdate('),header.indexOf('async function refreshBle('));
const metadata = 'https://50watt.github.io/daum-ble/build.json';
const install = '/control/update/install?progress=1&version=0.6.28';
const rollback = '/control/update/install?progress=1&version=0.6.26&downgrade=1';
const catalogUrl = 'https://50watt.github.io/daum-ble/versions.json';
const health = '/update-health';
const idle = { canPrepare:true, prepared:false, ready:false, message:'Bluetooth verbunden' };
const waiting = { canPrepare:true, prepared:true, ready:false };
const ready = { canPrepare:true, prepared:true, ready:true };
const moving = { canPrepare:false, prepared:false, ready:false, message:'Cockpit in Bewegung', peers:2,owner:true };
const prepare = ['/control/update/prepare',200,'OK'];
const cancel = ['/control/update/cancel',200,'OK'];
const status = state => ['/api/status',200,{update:state}];
const version = v => [metadata,200,{version:v}];
const oldBoot = [health,200,{version:'0.6.27',boot:'a'.repeat(24)}];
const newBoot = v => [health,200,{version:v,boot:'b'.repeat(24)}];
const terminal = (phase, message) => [install,200,[
    {phase:'start',version:'0.6.28'},
    {phase:'download',written:0,total:100},
    {phase:'download',written:65,total:100},
    {phase:'download',written:100,total:100},
    {phase:'verifying'},
    {phase,message,version:'0.6.28'}
]];
const success=terminal('restarting','Neustart läuft.');

async function scenario(action, initial, sequence, check) {
    const elements=new Map(),progress=[],actual=[],pending=[...sequence],store=new Map();
    const el=id=>{
        if(!elements.has(id))elements.set(id,{
            hidden:false,textContent:'',value:'',events:{},options:[],
            replaceChildren(){this.options=[];this.value='';},append(option){this.options.push(option);},
            addEventListener(event,fn){this.events[event]=fn;},
            querySelector:()=>({value:'csrf'}),
            removeAttribute(k){if(k==='value')this.lastValue=undefined;else delete this[k];},
            set value(v){this.lastValue=v;progress.push([id,v]);},
            get value(){return this.lastValue;}
        });
        return elements.get(id);
    };
    el('installedFirmwareVersion').textContent='0.6.27';
    el('updateInstall').hidden=action==='check';
    el('firmwareFile').files=[{name:'firmware.bin'}];
    el('rollbackVersion').value='0.6.26';
    let reloads=0;
    class XHR {
        upload={};
        open(method,url){assert.equal(method,'POST');this.url=url;}
        setRequestHeader(k,v){assert.equal(k,'X-CSRF-Token');assert.equal(v,'csrf');}
        send(){
            actual.push(this.url);
            const expected=pending.shift();
            assert.equal(expected[0],this.url);
            this.upload.onprogress({lengthComputable:true,loaded:65,total:100});
            this.upload.onload();
            this.status=expected[1];
            this.responseText=expected[2];
            if(this.status===0)this.onerror();else this.onload();
        }
    }
    const context=vm.createContext({
        el, document:{createElement:()=>({})}, uploading:false, checkingUpdate:false,updateUncertain:false,updateReloading:false,
        availableUpdateVersion:'0.6.28', updateInfo:initial,AbortController,TextDecoder,
        XMLHttpRequest:XHR,FormData:class{append(){}},confirm:()=>true,
        sessionStorage:{setItem:(k,v)=>store.set(k,v)},
        location:{reload(){reloads++;}},
        refreshBle(){},setTimeout(fn,ms){if(ms===500||ms===2000)fn();return 1;},clearTimeout(){},
        async fetch(url,options){
            actual.push(url);
            const expected=pending.shift();
            assert.ok(expected,'unexpected request: '+url);
            assert.equal(url,expected[0]);
            if(url===metadata||url===catalogUrl){
                assert.equal(options.credentials,'omit');
                assert.equal(options.referrerPolicy,'no-referrer');
                assert.equal(options.cache,'no-store');
                assert.equal(options.headers,undefined);
            }else if(url!==health&&url!=='/api/status'){
                assert.equal(options.method,'POST');
                assert.equal(options.headers['X-CSRF-Token'],'csrf');
            }
            if(expected[1]===0)throw Error('offline');
            const result={ok:expected[1]===200,status:expected[1],
                async text(){return expected[2];},async json(){return expected[2];}};
            if((url===install||url===rollback)&&Array.isArray(expected[2])){
                const bytes=Buffer.from(expected[2].map(x=>JSON.stringify(x)+'\n').join(''));
                const pieces=[bytes.subarray(0,17),bytes.subarray(17,89),bytes.subarray(89)];
                result.body={getReader(){return {
                    async read(){return pieces.length?{done:false,value:pieces.shift()}:{done:true};},
                    releaseLock(){}
                };}};
            }
            return result;
        }
    });
    vm.runInContext(renderer+block,context);
    context.renderUpdate(initial);
    if(action==='check'){
        assert.equal(el('updateCheck').disabled,false);
        await context.checkOnlineUpdate();
    }else if(action==='rollback-check')await context.checkRollbackVersions();
    else if(action==='rollback')await context.githubUpdateInstall(true);
    else if(action==='manual')await el('firmwareForm').events.submit({preventDefault(){}});
    else await context.githubUpdateInstall();
    assert.deepEqual(actual,sequence.map(item=>item[0]));
    assert.equal(pending.length,0);
    assert.equal(context.checkingUpdate,false);
    assert.equal(context.uploading,reloads>0);
    check(el,context,{reloads,progress,store});
}

async function main(){
    await scenario('check',moving,[version('0.6.28')],(el,ctx)=>{
        assert.equal(el('updateInstall').hidden,false);
        assert.equal(el('updateInstall').disabled,true);
        ctx.renderUpdate(idle);
        assert.equal(el('updateInstall').disabled,false);
    });
    await scenario('check',null,[version('0.6.27')],el=>assert.equal(el('updateInstall').hidden,true));
    await scenario('check',idle,[version('0.6.9')],el=>assert.equal(el('updateInstall').hidden,true));
    await scenario('check',moving,[[metadata,0,null]],el=>assert.match(el('updateState').textContent,/fehlgeschlagen/));
    await scenario('check',idle,[version('invalid')],el=>assert.match(el('updateState').textContent,/fehlgeschlagen/));
    await scenario('install',idle,[oldBoot,prepare,status(waiting),status(ready),success,oldBoot,[health,0,null],newBoot('0.6.28')],
        (el,ctx,r)=>{
            assert.equal(r.reloads,1);
            assert.ok(r.progress.some(([id,v])=>id==='onlineProgress'&&v===65));
            assert.match(r.store.get('daumUpdateResult'),/0.6.28/);
            assert.match(el('updateState').textContent,/erfolgreich/);
        });
    await scenario('install',idle,[oldBoot,prepare,status(ready),terminal('error','Prüfsumme falsch.'),cancel],
        (el,ctx,r)=>{assert.equal(r.reloads,0);assert.match(el('updateState').textContent,/Prüfsumme falsch/);});
    await scenario('install',idle,[oldBoot,prepare,status(ready),success,newBoot('0.6.27')],
        (el,ctx,r)=>{assert.equal(r.reloads,0);assert.equal(ctx.updateUncertain,true);assert.match(el('updateState').textContent,/statt/);});
    await scenario('install',idle,[oldBoot,prepare,status(ready),[install,0,null],newBoot('0.6.28')],
        (el,ctx,r)=>assert.equal(r.reloads,1));
    await scenario('install',idle,[oldBoot,prepare,status(ready),success,...Array(45).fill(oldBoot)],
        (el,ctx,r)=>{assert.equal(r.reloads,0);assert.equal(ctx.updateUncertain,true);assert.match(el('updateState').textContent,/nicht bestätigt/);});
    await scenario('install',moving,[],el=>assert.equal(el('updateInstall').disabled,true));
    await scenario('install',idle,[oldBoot,['/control/update/prepare',409,'Bitte anhalten.']],el=>assert.match(el('updateState').textContent,/anhalten/));
    await scenario('install',idle,[oldBoot,prepare,status(moving),cancel],el=>assert.match(el('updateState').textContent,/Bewegung/));
    await scenario('install',idle,[oldBoot,prepare,...Array(20).fill(status(waiting)),cancel],el=>assert.match(el('updateState').textContent,/nicht rechtzeitig/));
    await scenario('manual',idle,[oldBoot,prepare,status(ready),['/control/firmware',200,'OK'],newBoot('0.6.27')],
        (el,ctx,r)=>{assert.equal(r.reloads,1);assert.ok(r.progress.some(([id,v])=>id==='uploadProgress'&&v===65));});
    await scenario('manual',idle,[oldBoot,prepare,status(ready),['/control/firmware',0,''],newBoot('0.6.28')],
        (el,ctx,r)=>{assert.equal(r.reloads,0);assert.equal(ctx.updateUncertain,true);assert.match(el('uploadState').textContent,/nicht bestätigt/);});
    const archivedSuccess=[rollback,200,success[2].map(d=>({...d,...(d.version?{version:'0.6.26'}:{})}))];
    await scenario('rollback-check',moving,[[catalogUrl,200,{latest:'0.6.28',versions:[
       {version:'0.6.28',rollback:false},{version:'0.6.27',rollback:true},
       {version:'0.6.26',rollback:true},{version:'0.6.25',rollback:false},{version:'../invalid',rollback:true}]}]],
        (el)=>{assert.equal(el('rollbackVersion').value,'0.6.26');assert.equal(el('rollbackVersion').options.length,1);assert.equal(el('rollbackInstall').disabled,true);});
    await scenario('rollback',idle,[oldBoot,prepare,status(ready),archivedSuccess,newBoot('0.6.26')],
        (el,ctx,r)=>{assert.equal(r.reloads,1);assert.ok(r.progress.some(([id,v])=>id==='rollbackProgress'&&v===65));});
    await scenario('rollback',idle,[oldBoot,prepare,status(ready),[rollback,409,'Nicht freigegeben'],cancel],
        (el,ctx,r)=>{assert.equal(r.reloads,0);assert.match(el('rollbackState').textContent,/Nicht freigegeben/);});
    await scenario('rollback',moving,[],el=>assert.equal(el('rollbackInstall').disabled,true));
    console.log('Update lookup, progress, failure and reboot confirmation: OK');
}
main().catch(error=>{console.error(error);process.exitCode=1;});


// Execute the entire configuration script, not only the update section.
(async function configStartup(){
  const vm=require('node:vm');
  const assert=require('node:assert/strict');
  const config=require('node:fs').readFileSync(require('node:path').join(__dirname,'../src/web_config.h'),'utf8');
  const script=cachedScript;
  const html=config.slice(0,config.indexOf('static const char configScript[]'))+require('node:fs').readFileSync(require('node:path').join(__dirname,'../src/web_settings.h'),'utf8');
  const ids=new Map();
  // Initial HTML must have no live credential input.
  assert.doesNotMatch(html,/type=["']password["']/);
  assert.match(config,/if \(portalActive\) \{\s*page\+=F\(R"HTML\(<details class="card settings"><summary>Setup-Hotspot aktiv/);
  assert.doesNotMatch(config,/value='wifi-setup'/);
  function node(){return {disabled:true,hidden:false,open:false,textContent:'',value:'',innerHTML:'',get firstElementChild(){return this.innerHTML?{}:null;},classList:{toggle(){},remove(){}},addEventListener(){},setAttribute(){},replaceChildren(...items){this.innerHTML='';this.options=items;this.value=items[0]?.value||"";},add(item){this.options.push(item);},append(){},querySelector(){return node();}};}
  for(const match of html.matchAll(/id=["']([^"']+)["']/g))ids.set(match[1],node());
  const urls=[], errors=[];
  const status={fresh:true,serial:{active:true,enabled:true,discovered:true,errors:0},ble:{advertising:true,connected:0,capacity:2,peers:[],history:[],connects:0,disconnects:0,dropped:0,controlled:false,webControlled:false},canResetCockpit:true,canRestartDongle:true,ftmsLimits:{effectiveMaxW:800,profileLimitW:0,systemMassKg:80},update:{canPrepare:true,message:'Bereit'},deviceName:'daum-123456',chipTemp:30,watts:25,rpm:0,pulse:null,speed:0,wifiRssiDbm:-50,invalidFields:0};
  const diagnostics={busy:false,person:1,personMask:0,readReason:'',time:'',date:'',attempted:[false,false,false,false,false,false],writesSupported:true,runLength:19,cockpitName:'8008 TRS',cockpitTypeRaw:42,nativeAvailable:true,nativeSlopeBlocked:false,nativeZeroAnswered:false,gearAvailable:false};
  const ctx=vm.createContext({
    document:{hidden:false,getElementById:id=>ids.get(id)||null,querySelector:()=>null,querySelectorAll:()=>[],addEventListener(){},createElement:node},
    fetch:async(url,options)=>{urls.push([url,options]);return {ok:true,status:202,json:async()=>url==='/api/status'?status:diagnostics,text:async()=>''};},
    console:{error:(...a)=>errors.push(a)},window:{renderConnections(){}},setTimeout(){},setInterval(){},
    FormData:class{*[Symbol.iterator](){yield ['token','test'];}},URLSearchParams,Option:class {constructor(text,value){this.text=text;this.value=value;}}
  });
  vm.runInContext(script,ctx);
  await new Promise(resolve=>setImmediate(resolve));
  assert.deepEqual(errors,[]);
  assert.equal(ids.get('clockBatteryWarning').hidden,true);
  assert.equal(ids.get('clockNtp').disabled,true);
  diagnostics.clockBatteryHint=true;diagnostics.internetClockReady=true;diagnostics.clockSyncState='Uhrabgleich quittiert';
  await vm.runInContext('refreshDiagnostics()',ctx);
  assert.equal(ids.get('clockBatteryWarning').hidden,false);
  assert.equal(ids.get('clockNtp').disabled,false);
  assert.equal(ids.get('clockSyncState').textContent,'Uhrabgleich quittiert');
  assert.equal(ids.get('cockpitReset').disabled,false);
  assert.equal(ids.get('dongleRestart').disabled,false);
  assert.equal(ids.get('serialState').textContent,'Cockpit-Daten aktuell');
  assert.equal(ids.get('diagnosticsPanel').open,false);
  assert.equal(ids.get('downloadDiagnostics').disabled,false);
  const report=vm.runInContext(`makeDiagnosticReport({fresh:true,run:{pulseState:50,person:'PRIVATE_PERSON'},wifiSsid:'PRIVATE_SSID',deviceName:'PRIVATE_MAC',personLabel:'PRIVATE_PERSON',heapFree:1234,firmware:{version:'0.6.45',build:'sha'},serial:{errors:2,frame:'PRIVATE_FRAME'},ble:{history:[{reason:19,address:'PRIVATE_ADDRESS',epoch:123}],peers:[{address:'PRIVATE_ADDRESS'}]}},{serial:'PRIVATE_SERIAL',personData:'PRIVATE_PROFILE',cockpitTypeRaw:42},'2026-12-30T00:00:00Z',null,'2026-12-30T00:00:01Z')`,ctx);
  assert.doesNotMatch(JSON.stringify(report),/PRIVATE_/);
  assert.equal(report.system.heapFree,1234);
  assert.equal(report.bluetooth.events[0].reason,19);
  assert.equal(report.daum.errors,2);
  assert.equal(report.daum.pulseState,50);
  assert.equal(report.daum.pulseStateHex,'0x32');
  const staleReport=vm.runInContext("makeDiagnosticReport({fresh:false,run:{pulseState:50}},null,null,null)",ctx);
  assert.equal(staleReport.daum.pulseState,null);
  assert.equal(staleReport.daum.pulseStateHex,null);
  const zeroReport=vm.runInContext("makeDiagnosticReport({fresh:true,run:{pulseState:0}},null,null,null)",ctx);
  assert.equal(zeroReport.daum.pulseStateHex,'0x00');
  assert.equal(report.cockpit.cockpitTypeRaw,42);
  assert.ok(urls.some(([url,options])=>url==='/control/action' && options.method==='POST'));
  assert.equal(ids.get('webPasswordFields').innerHTML,'');
  assert.equal(ids.get('wifiPasswordFields').innerHTML,'');
  assert.equal(ids.get('webPasswordSubmit').disabled,true);
  ids.get('webPasswordChange').open=true;
  vm.runInContext('syncPasswordFields()',ctx);
  assert.match(ids.get('webPasswordFields').innerHTML,/type="password"/);
  assert.equal(ids.get('webPasswordSubmit').disabled,false);
  ids.get('webPasswordChange').open=false;
  ids.get('wifiChange').open=true;
  vm.runInContext('syncPasswordFields()',ctx);
  assert.equal(ids.get('webPasswordFields').innerHTML,'');
  assert.match(ids.get('wifiPasswordFields').innerHTML,/id="wifiPassword"/);
  vm.runInContext('wifiOptions(["<img src=x>", "Heimnetz"]);',ctx);
  assert.equal(ids.get('wifiNetwork').options[1].text,'<img src=x>');
  assert.equal(ids.get('wifiChangeSubmit').disabled,true);
  ids.get('wifiNetwork').value='1';
  vm.runInContext('wifiManualToggle(); wifiOptions(["Heimnetz","Gast"]);',ctx);
  assert.equal(ids.get('wifiNetwork').value,'0');
  assert.equal(ids.get('wifiChangeSubmit').disabled,false);
  ids.get('wifiNetwork').value='manual';
  vm.runInContext('wifiManualToggle();',ctx);
  assert.equal(ids.get('wifiManualLabel').hidden,false);
  assert.equal(ids.get('wifiManual').required,true);
  ids.get('wifiChange').open=false;
  vm.runInContext('syncPasswordFields();wifiManualToggle()',ctx);
  assert.equal(ids.get('wifiPasswordFields').innerHTML,'');
  assert.equal(ids.get('wifiChangeSubmit').disabled,true);
  console.log('Configuration boot, status, diagnostic read, password fields and WLAN selection: OK');
})().catch(err=>{console.error(err);process.exitCode=1;});
