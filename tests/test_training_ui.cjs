const assert=require('node:assert/strict');
const fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('src/web_training.h','utf8');
const body=source.match(/static const char trainingScript\[\] PROGMEM=R"JS\(([\s\S]*?)\)JS";/)[1];
const nodes=new Map();
const mk=(id='')=>({id,value:'',dataset:{},children:[],style:{},classList:{toggle(){}},addEventListener(k,f){this[k]=f;},
 setAttribute(k,v){this[k]=v;},cloneNode(){const n=mk(id);n.value=this.value;n.textContent=this.textContent;n.dataset={...this.dataset};n.children=this.children.map(x=>x.cloneNode(true));return n;},
 replaceChildren(...g){this.children=g;this.value=this.options?.[0]?.value??'';},
 prepend(n){n.parentElement=this;},insertBefore(n){n.parentElement=this;},
 reset(){for(const f of ['slot','activeProgram','pulse','watts'])node(id+'/'+f).value='';}});
function node(id){if(!nodes.has(id)){const n=mk(id);n.elements={namedItem:name=>node(id+'/'+name)};nodes.set(id,n);}return nodes.get(id);}
const select=node('programSelect');
Object.defineProperty(select,'options',{get(){return this.children.flatMap(n=>n.children);}});
Object.defineProperty(select,'selectedOptions',{get(){return this.options.filter(o=>String(o.value)===String(this.value));}});
function group(id,items){const g=mk();g.dataset.group=String(id);g.children=items.map(([v,focus])=>{const o=mk();o.value=String(v);o.dataset={focus,description:'Programm '+v};o.textContent='Programm '+v;return o;});return g;}
select.children=[group(0,[[0,'watts'],[9,'watts']]),group(1,[[47,'pulse']]),group(3,[[48,'rpm'],[49,'speed']])];
node('metricSpeed').parentElement=node('trainingSecondary');
const w={renderConnections(d){w.status=d;},setTrainingReferences(r){w.refs=r;}};
const context=vm.createContext({document:{getElementById:node},window:w});
vm.runInContext(body.slice(0,body.indexOf('let pending=false')),context);
const state=(program,person=1)=>({fresh:true,run:{program,person,distance:0,seconds:0,gear:2,energy:0,realEnergy:null},training:{stationary:true,profileCardioBpm:135,profileLimitW:200,profileLimitBpm:150,profileRpm:90},canSelectProgram:true,canSetPersonControl:true,programName:'Programm '+program,programMark:'C',ble:{},personLabel:'Dieter',ftmsLimits:{}});
const render=s=>context.renderLive(s);
render(state(47));assert.equal(node('pulseOptionValue').textContent,'135 bpm');assert.equal(node('trainingPulseSet').disabled,false);
assert.equal(node('metricPulse').dataset.focus,'true');assert.equal(node('trainingPulseForm/activeProgram').value,47);
assert.equal(w.refs.pulseLabel,'Cardio-Profilwert');
assert.equal(node('trainingLimitsForm/watts').value,200);
assert.equal(node('trainingLimitsForm/pulse').value,150);
assert.equal(node('trainingLimitsSet').disabled,false);
const lw=node('trainingLimitsForm/watts'),lp=node('trainingLimitsForm/pulse');
lw.value='185';lw.input();render(state(47));assert.equal(lw.value,'185');
lw.value='183';lw.input();assert.equal(node('trainingLimitsSet').disabled,true);
lw.value='185';lw.input();lp.value='79';lp.input();assert.equal(node('trainingLimitsSet').disabled,true);
lp.value='0';lp.input();assert.equal(node('trainingLimitsSet').disabled,false);
const ack=state(47);ack.training.lastPulseAck=140;render(ack);assert.equal(node('pulseOptionLabel').textContent,'Zielpuls zuletzt quittiert');assert.equal(w.refs.pulse,140);
node('programGroup').value='3';node('programGroup').change();assert.deepEqual(select.options.map(o=>o.value),['48','49']);
select.value='49';select.change();render(ack);assert.equal(select.value,'49');assert.equal(node('programSwitch').disabled,false);
render(state(9));assert.equal(node('previewFacts').textContent,'23 Min. · max. 180 W');
assert.match(node('programDescription').textContent,/steile Belastungsanstiege/);
assert.equal(node('previewGraph').hidden,false);
assert.equal(node('trainingLimitsForm/watts').value,200);
const limited=state(9);limited.ftmsLimits.temporaryLimitW=180;limited.training.temporaryPulseLimit=140;
render(limited);assert.equal(node('trainingLimitsForm/watts').value,180);
assert.equal(node('trainingLimitsForm/pulse').value,140);
assert.match(node('pulseLimitLabel').textContent,/quittiert/);
vm.runInContext('limitAttempt=12',context);
render({...limited,profileAttempt:12,profileWriteBusy:true,canSetPersonControl:false});
assert.equal(node('trainingLimitsSet').disabled,true);
assert.match(node('trainingLimitsState').textContent,/übertragen/);
render({...limited,profileAttempt:12,profileWriteBusy:false,profileWriteState:'Trainingslimits quittiert'});
assert.equal(node('trainingLimitsSet').disabled,false);
assert.match(node('trainingLimitsState').textContent,/quittiert/);
render(state(49));assert.equal(node('pulseSettings').hidden,true);assert.equal(node('trainingPulseSet').disabled,true);assert.equal(node('metricSpeed').dataset.focus,'true');assert.equal(node('metricGear').hidden,false);
render(state(48));assert.equal(node('metricGear').hidden,true);assert.equal(node('rpmOptionValue').textContent,'90 U/min');
const manual=state(0);manual.training.confirmedW=105;render(manual);assert.equal(w.refs.watts,105);
render({...state(47,2),canSetPersonControl:false});assert.equal(node('trainingPulseSet').disabled,true);
render(null);assert.equal(node('programSwitch').disabled,true);assert.equal(node('livePerson').textContent,'—');assert.equal(w.refs,null);assert.equal(node('trainingLimitsForm/watts').value,'');assert.equal(node('trainingLimitsSet').disabled,true);
const head=fs.readFileSync('src/web_dashboard.h','utf8');
const js=head.split('<script>\n(()=>{let expiry=')[1].split('</script>')[0];
node('connBars').children=Array.from({length:4},()=>mk());
let timer;const h=vm.createContext({document:{getElementById:node,addEventListener(){}},window:w,setTimeout:f=>(timer=f,1),clearTimeout(){}});
vm.runInContext('(()=>{let expiry='+js,h);
w.renderConnections({fresh:true,serial:{active:true},ble:{connected:0,capacity:2,advertising:true},wifiRssiDbm:-48});
assert.equal(node('connBle').dataset.state,'idle');assert.equal(node('connDaum').dataset.state,'good');
w.renderConnections({fresh:false,serial:{active:false},ble:{connected:1,capacity:2,advertising:false},wifiRssiDbm:-65});
assert.equal(node('connBle').dataset.state,'blue');assert.equal(node('connDaum').dataset.state,'bad');
timer();assert.equal(node('connBle').dataset.state,'unknown');assert.equal(node('connDaum').dataset.state,'unknown');assert.equal(node('connCount').textContent,'—');
console.log('Training UI and shared connection states: OK');
