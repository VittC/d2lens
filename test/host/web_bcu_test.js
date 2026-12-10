// Dependency-free regression tests for canonical English rendering and commands.

const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const html = fs.readFileSync(path.join(__dirname, '../../src/web_page.h'), 'utf8');
const embeddedScript = html.match(/<script>([\s\S]*?)<\/script>/)[1];


const bootstrap = /^build\(\)\.then\(buildActuators\)\.then\([^\n]+\);$/m;
assert(bootstrap.test(embeddedScript), "Page bootstrap not recognized by the test");
const script = embeddedScript.replace(bootstrap, '');
let download;

function makeNode() {
  const node = {
    _text: '', _html: '', style: {}, className: '', title: '', disabled: false,
    download: '', value: '', files: [], children: [], addEventListener() {},
    classList: { toggle() {}, add() {}, remove() {}, contains() { return false; } },
    appendChild(child) { this.children.push(child); return child; },
    querySelector() { return null; }, setAttribute() {},
    click() { download = node.download; }, remove() {},
    get textContent() { return this._text + this.children.map(c => c.textContent || '').join(''); },
    set textContent(v) { this._text = String(v); this.children = []; },
    get innerHTML() { return this._html; },
    set innerHTML(v) { this._html = String(v); if (v === '') this.children = []; }
  };
  return node;
}
const elements = new Map();
function element(id) {
  if (!elements.has(id)) elements.set(id, makeNode());
  return elements.get(id);
}
const http = [];
const catalog = fs.readFileSync(path.join(__dirname, '../../src/bcu_actions.h'), 'utf8');
const actions = [...catalog.matchAll(/\}, "([^"]+)"\}/g)]
  .map((m,i)=>({i,label:m[1],group:i<17?'BODY':'SECURITY',candidate:true,duplicate:i===13||i===24,frame:'06 3B ...'}));
assert.equal(actions.length,31);
const settingsHeader=fs.readFileSync(path.join(__dirname, '../../src/bcu_settings_catalog.h'), 'utf8');
const settingsCatalog=JSON.parse(settingsHeader.match(/R"bcusettings\(([\s\S]*?)\)bcusettings"/)[1]);
assert.equal(settingsCatalog.schemaVersion,2);
assert.equal(new Set(settingsCatalog.fields.map(f=>f.id)).size,settingsCatalog.fields.length);
assert(settingsCatalog.fields.every(f=>/^[a-z][a-z_]+$/.test(f.id) && f.label && !('slot' in f)));
assert(settingsCatalog.fields.some(f=>f.id==='body_transmission'));
assert(settingsCatalog.fields.some(f=>f.id==='cluster_transmission'));
assert.equal(settingsCatalog.readLids.length,12);
assert(settingsCatalog.readLids.includes('EA'));
assert.equal(settingsCatalog.readLids.filter(lid=>lid==='CA').length,1);
const context = vm.createContext({
  I18n: {t: x=>String(x), localize() {}, initialize() {}, language:"en"},
  td5Confirm: text=>context.confirm(text), td5Alert: text=>context.alert(text),
  document: {getElementById: element, body: {appendChild() {}}, createElement() { return makeNode(); },
    querySelectorAll() { return []; }},
  window: {scrollTo() {}},
  URL: {createObjectURL(blob) { context.savedBlob = blob; return 'blob:test'; }, revokeObjectURL() {}},
  Blob, setTimeout() {}, Date, FormData: class { append(k, v) { this[k] = v; } },
  XMLHttpRequest: class { constructor() { context.xhr = this; this.upload = {}; }
    open(m, u) { this.url = u; } send(body) { this.body = body; } }, confirm() { return true; }, alert() {},
  async fetch(url, options) {
    http.push({url, options});
    return {ok:true, async json() {
      if(url==='/api/bcu_actuators') return actions;
      if(url==='/api/bcu_settings_catalog') return settingsCatalog;
      if(url==='/api/actuators') return [{i:0,label:"Fuel pump"}];
      return {ok:true};
    }};
  }
});
vm.runInContext(script, context);
const scan = {state: 'idle', done: 0, total: 0, rows: [
  {lid:'D8',group:'inputs',status:"not read",ok:false,zero:false,age:null,ms:null,raw:''},
  {lid:'C6',group:'settings',status:"not read",ok:false,zero:false,age:null,ms:null,raw:''}
]};
const state = {state:'STOPPED',mod:'BCU',bcuScan:scan,bcuInit:'',bcuId:'',up:10,
  kw:'00 00',v:[],immob:null,dev:false,msg:'',ok:0,err:0,
  vin:"Previous ECU VIN",part:'ECU',slId:"SLABS previous",
  bcuFaultAge:null,slFaultAge:null,faultAge:null};
context.render(state);
assert(element('bcuInputsBtn').disabled);
assert(element('bcuSaveBtn').disabled);
assert(!element('idBox').innerHTML.includes("previous"));
state.state='CONNECTED';
context.render(state);
assert(!element('bcuInputsBtn').disabled && !element('bcuSettingsBtn').disabled);
scan.state='running'; scan.total=20; scan.done=1;
Object.assign(scan.rows[0],{ok:true,zero:true,age:0,ms:10000,raw:'61 D8 00 00 00 00'});
context.render(state);
assert(element('bcuInputsBtn').disabled && !element('bcuStopBtn').disabled);
assert(!element('bcuSaveBtn').disabled);
assert(element('bcuReadRows').innerHTML.includes("All-zero data: meaning unverified"));
assert(element('bcuReadStatus').textContent.includes('1/20'));
Object.assign(scan.rows[0],{authRequired:true,possibleEcho:true,authenticated:false});
context.render(state);
assert(!element('bcuReadRows').innerHTML.includes('hint ok1'));
assert(element('bcuReadRows').innerHTML.includes('eco') || element('bcuReadRows').innerHTML.includes('echo'));
Object.assign(scan.rows[0],{authRequired:false,possibleEcho:false});
const originalRow={...scan.rows[0]};
Object.assign(scan.rows[0],{lid:'21',ok:true,zero:false,raw:'61 21 01 00 00 00'});
context.render(state);
assert(/candidat/.test(element('bcuReadRows').innerHTML));
Object.assign(scan.rows[0],{lid:'D8',ok:false,authRequired:true,status:'TIMEOUT'});
context.render(state);
assert(element('bcuReadRows').innerHTML.includes('TIMEOUT'));
Object.assign(scan.rows[0],originalRow);
scan.state='stopped';
Object.assign(scan.rows[1],{status:'rifiuto',age:0,ms:10000,raw:'7F 21 33'});
context.render(state);
assert(element('bcuReadStatus').textContent.includes("stopped"));
assert(element('bcuReadRows').innerHTML.includes('7F 21 33'));
assert(element('bcuStopBtn').disabled && !element('bcuInputsBtn').disabled);

context.saveBcu();
assert(download.startsWith('bcu-') && download.endsWith('.json'));
(async () => {
  const saved=JSON.parse(await context.savedBlob.text());
  assert.equal(saved.scan.state,'stopped');
  assert.equal(saved.scan.rows[0].raw,'61 D8 00 00 00 00');
  assert.equal(saved.scan.rows[1].raw,'7F 21 33');
  scan.rows[1].raw='<script>alert(1)</script>';
  context.render(state);
  assert(!element('bcuReadRows').innerHTML.includes('<script>'));
  state.state='WAITING';
  context.render(state);
  assert(element('bcuInputsBtn').disabled && element('bcuSettingsBtn').disabled);
  await context.buildBcuSettings();
  const settingsHtml=element('bcuSettingsCatalog').innerHTML;
  assert.equal((settingsHtml.match(/<div class="set">/g)||[]).length,settingsCatalog.fields.length);
  assert(settingsHtml.includes('Automatic immobiliser arming') && settingsHtml.includes('LED FLASH / LED OFF'));
  assert(settingsHtml.includes("Automatic locking at speed"));
  assert(settingsHtml.includes("Incomplete locking alert"));
  assert(!settingsHtml.includes('<select') && !settingsHtml.includes('<input'));
  await context.buildActuators();
  assert.equal(element('bcuActGrid').children.length,31);
  assert(element('bcuActGrid').children[13].textContent.includes("shared command"));
  
  Object.assign(state,{state:'CONNECTED',sec:false,dev:true,bcuKeygen:true,bcuBusy:false});
  context.render(state);
  assert(element('bcuSecStatus').textContent.includes("not run"));
  assert(element('bcuActGrid').children.every(b=>b.disabled));
  // Optional SecurityAccess: button enabled only for a connected, unauthenticated BCU
  // Full access (SecurityAccess): top bar and button under Connect
  assert.equal(element('bcuFull').style.display,'');
  assert.equal(element('modBCUfull').style.display,'');
  assert(!element('bcuFullBtn').disabled && !element('bcuSecBtn').disabled);
  let before = http.length;
  await context.fullAccess();
  assert.equal(http.length,before+1);
  assert(http[http.length-1].url.includes('c=bcu_sec'));
  context.render(state);
  assert(element('bcuFullBtn').disabled && element('bcuFullBtn').textContent.includes('Unlocking'));
  state.bcuBusy=true; context.render(state);          // board negotiating: request consumed
  state.bcuBusy=false; context.render(state);
  assert(!element('bcuFullBtn').disabled);
  // Developer mode off: asks, enables it, then unlocks
  state.dev=false; context.render(state);
  assert(element('bcuFullWhy').textContent.includes('developer mode'));
  const confirmSaved=context.confirm;
  context.confirm=()=>false; before=http.length;
  await context.fullAccess(); assert.equal(http.length,before);
  context.confirm=()=>true;
  await context.fullAccess();
  assert.equal(http.at(-2).url,'/api/dev?en=1');
  assert(http.at(-1).url.includes('c=bcu_sec'));
  context.confirm=confirmSaved;
  state.dev=true; state.bcuBusy=true; context.render(state); state.bcuBusy=false;
  // Unlocked: bar hidden, "full access active" on the BCU card
  state.sec=true; context.render(state);
  assert.equal(element('bcuFull').style.display,'none');
  assert.equal(element('modBCUfull').style.display,'none');
  assert.equal(element('modBCUfullOk').style.display,'');
  state.sec=false; context.render(state);
  before = http.length;
  await context.doBcuAct(0,'Fendinebbia',false);
  assert.equal(http.length,before);
  
  Object.assign(state,{sec:true,dev:false}); context.render(state);
  assert(element('bcuActGrid').children.every(b=>b.disabled));
  before = http.length;
  await context.doBcuAct(0,'Fendinebbia',false);
  assert.equal(http.length,before);
  
  const confirmOk=context.confirm;
  context.confirm=()=>false; element('devChk').checked=true;
  before = http.length;
  await context.setDev(true);
  assert.equal(http.length,before);
  assert.equal(element('devChk').checked,false);
  context.confirm=confirmOk;
  
  await context.setDev(true);
  assert.equal(http.at(-1).url,'/api/dev?en=1');
  
  // The BCU can be connected without developer mode (read-only)
  Object.assign(state,{dev:false,mod:'ECU'}); context.render(state);
  assert.equal(element('modBCUbtn').disabled,false);
  assert(element('modBCUreq').textContent.includes('Read-only'));
  state.mod='BCU';
  
  state.dev=true; context.render(state);
  assert(element('bcuActGrid').children.every(b=>!b.disabled));
  await context.doBcuAct(0,'Fendinebbia',false);
  assert.equal(http.at(-1).url,'/api/bcu_act');
  assert.equal(http.at(-1).options.body,'i=0');
  assert(element('bcuActGrid').children.every(b=>b.disabled));
  Object.assign(state,{bcuBusy:false,bcuLastAction:0,bcuActionStatus:'ok',bcuActionReply:'7B 22'});
  context.render(state);
  assert(element('bcuActResult').textContent.includes('7B 22'));
  context.saveBcu();
  const exported=JSON.parse(await context.savedBlob.text());
  assert.equal(exported.security,true);
  assert.equal(exported.action.reply,'7B 22');
  assert.equal(exported.settingsCatalog.fields.length,settingsCatalog.fields.length);
  assert(exported.settingsCatalog.fields.every(f=>f.value===null && f.lid===null && f.bitOrOffset===null));
  
  assert.equal(element('bcuSettingsCatalog').innerHTML,settingsHtml);
  const label=settingsCatalog.fields[0].label;
  settingsCatalog.fields[0].label='<script>bad()</script>';
  await context.buildBcuSettings();
  assert(!element('bcuSettingsCatalog').innerHTML.includes('<script>'));
  settingsCatalog.fields[0].label=label;
  state.mod='ECU'; context.render(state);
  assert.equal(element('bcuActPanel').style.display,'none');
  assert(element('bcuActGrid').children.every(b=>b.disabled));
  const switched=http.length; await context.doBcuAct(0,'Fendinebbia',false);
  assert.equal(http.length,switched);
  
  // Navigation: once connected the gauges stay in view (ECU dials); after Stop, back to Connect
  state.mod='ECU'; state.state='CONNECTED'; context.render(state);
  assert.equal(vm.runInContext('curPage', context),'inst');
  assert.equal(element('instEmpty').style.display,'none');
  assert.equal(element('gview').style.display,'');
  assert(element('g1').innerHTML.includes('ENGINE SPEED'));
  assert.equal(element('connStop').style.display,'');
  assert.equal(element('modECUbtn').textContent,'Disconnect');
  context.homeConn('ECU');
  assert.equal(http.at(-1).url,'/api/cmd?c=disconnect');
  state.state='STOPPED'; context.render(state);
  assert.equal(vm.runInContext('curPage', context),'conn');
  assert.equal(element('instEmpty').style.display,'');
  assert.equal(element('gview').style.display,'none');
  assert.equal(element('connStop').style.display,'none');
  
  state.dev=false; context.render(state);
  assert(!element('modBCUbtn').disabled && !element('modECUbtn').disabled);
  state.dev=true; context.render(state);
  assert(!element('modBCUbtn').disabled);
  
  state.state='CONNECTING'; state.mod='SLABS'; context.render(state);
  assert.equal(element('modSLABSbtn').textContent,"Cancel");
  assert.equal(element('modECUbtn').textContent,"Connect");
  context.homeConn('SLABS');
  assert.equal(http.at(-1).url,'/api/cmd?c=disconnect');
  context.homeConn('ECU');
  assert.equal(http.at(-1).url,'/api/cmd?c=connect');
  
  state.state='CLOSING'; state.mod='BCU'; context.render(state);
  assert.equal(element('instEmpty').style.display,'');
  assert(!element('modECUbtn').disabled && !element('modSLABSbtn').disabled);
  assert(element('bcuActGrid').children.every(b=>b.disabled));
  context.homeConn('SLABS');
  assert.equal(http.at(-1).url,'/api/cmd?c=connect_slabs');
  
  // BCU: a failure stays in the full-access bar, not in the Retry box
  Object.assign(state,{state:'CONNECTED',mod:'BCU',sec:false,bcuKeygen:true,secFail:"BCU 27 02 rejected (NRC 35)",secFailN:1});
  context.render(state);
  assert.equal(element('secAsk').style.display,'none');
  assert(element('bcuFullWhy').textContent.includes("BCU 27 02 rejected (NRC 35)"));
  assert.equal(element('bcuFullBtn').textContent,"Retry full access");
  // ECU SecurityAccess failed: retry request, one send per failure
  Object.assign(state,{mod:'ECU',secFail:"ECU 27 02 rejected (NRC 35)"});
  context.render(state);
  assert.equal(element('secAsk').style.display,'');
  assert.equal(element('secAskWhy').textContent,"ECU 27 02 rejected (NRC 35)");
  assert(!element('secAskBtn').disabled);
  await context.secRetry();
  assert.equal(http.at(-1).url,'/api/cmd?c=sec_retry');
  context.render(state);
  assert(element('secAskBtn').disabled);           
  state.secFailN=2; context.render(state);
  assert(!element('secAskBtn').disabled);          
  state.secFail=''; context.render(state);
  assert.equal(element('secAsk').style.display,'none');
  state.secFail='x'; state.mod='SLABS'; context.render(state);
  assert.equal(element('secAsk').style.display,'none');
  state.secFail=''; state.mod='ECU';
  // Fault lamp: two ECU faults read -> amber Faults tab with the count; BCU (raw) stays off
  Object.assign(state,{state:'CONNECTED',mod:'ECU',faultAge:1,faults:'0300'}); context.render(state);
  assert.equal(element('faultBadge').textContent,'2');
  assert.equal(element('faultBadge').style.display,'');
  Object.assign(state,{mod:'BCU',bcuFaultAge:1,bcuFaults:'58 00'}); context.render(state);
  assert.equal(element('faultBadge').style.display,'none');
  // Attitude: the tab exists only with the IMU enabled and the sensor responding; 45 degree limit
  Object.assign(state,{mod:'ECU',imu:{on:true,pref:true,ok:false}}); context.render(state);
  assert.equal(element('tabImu').style.display,'none');
  assert.equal(element('imuWarn').style.display,'block');
  state.imu={on:true,pref:true,ok:true,pitch:30,roll:-50,yaw:0,ax:0,ay:0,az:1,q:1,maxp:30,maxr:50};
  context.render(state);
  assert.equal(element('tabImu').style.display,'');
  assert.equal(element('imuPitch2').className,'lcd amber');
  assert.equal(element('imuRoll2').className,'lcd red');
  Object.assign(state,{imu:{on:false,pref:false},faultAge:null,bcuFaultAge:null});
  context.render(state);
  assert.equal(element('tabImu').style.display,'none');
  // Firmware update: locked without developer mode, then sent to /api/update
  state.dev=false; context.render(state);
  assert(element('fwBtn').disabled && element('fwFile').disabled);
  assert.equal(element('fwLock').style.display,'');
  state.dev=true; context.render(state);
  assert(element('fwBtn').disabled && !element('fwFile').disabled);
  assert.equal(element('fwLock').style.display,'none');
  const bin=b=>({name:'firmware.bin',size:4096,slice:()=>({arrayBuffer:async()=>new Uint8Array([b]).buffer})});
  element('fwFile').files=[bin(0x00)]; await context.fwPick();
  assert(element('fwStatus').className.includes('badTx') && element('fwBtn').disabled);
  element('fwFile').files=[bin(0xE9)]; await context.fwPick();
  assert(!element('fwBtn').disabled);
  context.fwSend();
  assert.equal(context.xhr.url,'/api/update');
  assert.equal(context.xhr.body.firmware.name,'firmware.bin');
  assert(element('fwBtn').disabled);
  Object.assign(context.xhr,{status:403,responseText:'{"ok":false,"error":"dev"}'}); context.xhr.onload();
  assert(element('fwStatus').textContent.includes('developer mode') && !element('fwBtn').disabled);
  context.fwSend();
  Object.assign(context.xhr,{status:200,responseText:'{"ok":true,"reboot":true}'}); context.xhr.onload();
  assert(element('fwStatus').textContent.includes('restarting'));
  state.dev=false;
  console.log('OK: web controls, rendering and export');
  console.log("OK: navigation (Connect, Gauges, back after Stop, BCU read-only without developer mode, Cancel)");
  console.log('OK: fault lamp and Attitude tab only with a detected IMU (45 degree limit)');
  console.log('OK: firmware update only in developer mode, ESP32 image checked, sent to /api/update');
})().catch(e => { console.error(e); process.exitCode=1; });
