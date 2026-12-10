// Full-DOM tests: all languages, dynamic state, safe text, confirmations and export.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {JSDOM} = require('jsdom');
const root = path.join(__dirname,'../..');
const header=fs.readFileSync(path.join(root,'src/web_page.h'),'utf8');
const html=header.slice(header.indexOf('<!doctype'),header.lastIndexOf('</html>')+7);
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1].replace(/^build\(\)\.then\(buildActuators\)\.then\([^\n]+\);$/m,'');
const languages=['en','it','fr','de','es'];
const catalogs=Object.fromEntries(languages.map(lang=>[lang,JSON.parse(fs.readFileSync(path.join(root,'locales',lang+'.json'),'utf8'))]));
const runtime=fs.readFileSync(path.join(root,'web/i18n.js'),'utf8');
const catalogHeader=fs.readFileSync(path.join(root,'src/bcu_settings_catalog.h'),'utf8');
const settings=JSON.parse(catalogHeader.match(/R"bcusettings\(([\s\S]*?)\)bcusettings"/)[1]);
const actionHeader=fs.readFileSync(path.join(root,'src/bcu_actions.h'),'utf8');
const actions=[...actionHeader.matchAll(/\}, "([^"]+)"\}/g)].map((m,i)=>({i,label:m[1],group:i<17?'BODY':'SECURITY',duplicate:i===13||i===24,frame:'06 3B 22 00 02 00 00 65'}));
assert.equal(actions.length,31);
const formats=/%(?:\d+\$)?[-+ #0]*\d*(?:\.\d+)?(?:hh|ll|[hljztL])?[diuoxXfFeEgGcs]/g;
(async()=>{
 for(const language of languages){
  const dom=new JSDOM(html,{url:'http://192.168.4.1/?lang='+language,runScripts:'outside-only'});
  const w=dom.window;let question='',download;
  w.scrollTo=()=>{};w.confirm=text=>{question=text;return false;};w.alert=text=>{question=text;};
  w.URL.createObjectURL=blob=>{download=blob;return 'blob:test';};w.URL.revokeObjectURL=()=>{};w.Blob=Blob;
  w.HTMLAnchorElement.prototype.click=()=>{};
  w.fetch=async url=>({ok:true,json:async()=>url==='/api/bcu_settings_catalog'?structuredClone(settings):url==='/api/bcu_actuators'?actions:url==='/api/actuators'?[{i:0,label:'Fuel pump'}]:url==='/api/signals'?[{id:'rpm',label:'Engine speed',unit:'rpm',group:'Engine',mod:'ECU',dec:0}]:{ok:true}});
  w.eval('const TD5_LOCALES='+JSON.stringify(catalogs)+';\n'+runtime+'\n'+script+'\nwindow.app={I18n,render,build,buildActuators,buildBcuSettings,setDev,doBcuAct,saveBcu,renderImu};');
  const app=w.app;
  assert.equal(w.document.documentElement.lang,language);
  assert.equal(w.document.querySelector('#languageSelect').value,language);
  for(const [key,value] of Object.entries(catalogs[language])) assert.equal(app.I18n.t(key),value,key);
  // Exercise numeric interpolation and nested status text in real firmware messages.
  assert.equal(app.I18n.t('Attempt 2 of 6'),catalogs[language]['Attempt %u of %u'].replace('%u','2').replace('%u','6'));
  assert.equal(app.I18n.t('BCU 27 02 rejected (NRC 35); no automatic retry'),catalogs[language]['BCU 27 %02X rejected (NRC %02X); no automatic retry'].replace('%02X','02').replace('%02X','35'));
  assert.equal(app.I18n.t('12.345 no BCU response'),'12.345 '+catalogs[language]['no BCU response']);
  assert.equal(app.I18n.t('61 D8 00 01 27 FF'),'61 D8 00 01 27 FF');
  for(const key of Object.keys(catalogs.en).filter(k=>k.includes('%'))){
   let i=0;const values=[];
   const sample=key.replace(formats,slot=>{const value=slot.endsWith('s')?'no BCU response':slot.endsWith('X')?'2A':String(++i);values.push(value);return value;});
   let j=0;const expected=catalogs[language][key].replace(formats,()=>app.I18n.t(values[j++]));
   assert.equal(app.I18n.t(sample),expected,language+': '+key);
  }
  await app.build();await app.buildActuators();await app.buildBcuSettings();app.I18n.localize();
  const state={state:'CONNECTED',mod:'BCU',up:42,msg:'Connected to BCU',kw:'E5 8F',sec:true,secFail:'',dev:true,bcuKeygen:true,bcuBusy:false,bcuLastAction:-1,bcuActionStatus:'',bcuActionReply:'',bcuInit:'5-baud bits valid; received: 55 E5 8F BF',bcuId:'5A 80 01',bcuFaults:'',bcuFaultAge:null,bcuPages:['62 08 01 01 00','62 08 02 01','62 08 03 01'],bcuPagesAge:2,slFaultAge:null,faultAge:null,v:[1234],immob:null,ok:1,err:0,vin:'',part:'',bcuScan:{state:'complete',done:1,total:20,rows:[{lid:'D8',group:'inputs',status:'ok',ok:true,zero:true,age:1,ms:1000,raw:'61 D8 00 00'}]},imu:{on:false,pref:false}};
  app.render(state);
  assert.equal(w.document.querySelector('#msg').textContent,catalogs[language]['Connected to BCU']);
  assert(w.document.querySelector('#bcuReadRows').textContent.includes(catalogs[language]['All-zero data: meaning unverified']));
  assert.equal(w.document.querySelector('#bcuReadRows code').textContent,'61 D8 00 00');
  assert.equal(w.document.querySelectorAll('#bcuSettingsCatalog .set').length,settings.fields.length);
  assert.equal(w.document.querySelectorAll('#bcuSettingsCatalog details').length,new Set(settings.fields.map(f=>f.group)).size);
  for(const field of settings.fields) {
   assert(catalogs[language][field.label],language+': missing setting translation '+field.id);
   assert(catalogs[language][field.group],language+': missing group translation '+field.id);
   assert(w.document.querySelector('#bcuSettingsCatalog').textContent.includes(catalogs[language][field.label]));
  }
  const testing='The BCU seed-to-key algorithm is currently under testing; access is confirmed only by a valid BCU response.';
  assert(w.document.body.textContent.includes(catalogs[language][testing]));
  assert.equal(w.document.querySelectorAll('#bcuActGrid button').length,31);
  assert(w.document.querySelector('#bcuSettingsCatalog').textContent.includes(catalogs[language]['LED FLASH']));
  assert(w.document.querySelector('#bcuActGrid').textContent.includes(catalogs[language]['Front fog lamps']));
  // Repeated renders must not translate already translated strings again.
  const before=w.document.querySelector('#devBanner').textContent;app.render(state);
  assert.equal(w.document.querySelector('#devBanner').textContent,before);
  state.sec=false;state.secFail='BCU 27 02 rejected (NRC 35); no automatic retry';state.secFailN=1;app.render(state);
  assert(w.document.querySelector('#bcuFullWhy').textContent.includes(app.I18n.t(state.secFail)));
  assert.equal(w.document.querySelector('#bcuFullBtn').textContent,app.I18n.t('Retry full access'));
  await app.setDev(true);assert(question.startsWith(catalogs[language]['Enable developer mode?']));
  state.sec=true;state.secFail='';app.render(state);
  await app.doBcuAct(0,'Front fog lamps',false);assert(question.includes(catalogs[language]['Front fog lamps']));
  const attack='<img src=x onerror=alert(1)>';
  state.bcuScan.rows[0].raw=attack;app.render(state);assert.equal(w.document.querySelector('#bcuReadRows img'),null);
  app.saveBcu();const saved=JSON.parse(await download.text());
  assert.deepEqual(saved.settingsCatalog.fields.map(f=>f.id),settings.fields.map(f=>f.id));
  assert.deepEqual(saved.display.settingsCatalog.fields.map(f=>f.id),settings.fields.map(f=>f.id));
  assert.equal(saved.scan.rows[0].raw,attack);assert.equal(saved.connection,'CONNECTED');assert.equal(saved.language,language);
  assert(saved.display.settingsCatalog.fields.some(f=>f.options.includes(catalogs[language]['LED FLASH'])));
  for(const status of ['STOPPED','CONNECTING','WAITING','CLOSING','SNIFFING']){state.state=status;app.render(state);assert(w.document.querySelector('#state').textContent.length>0);}
  // Exercise ECU and suspension faults, including status suffixes.
  state.state='CONNECTED';state.mod='ECU';state.faultAge=3;state.faults='01000000';app.render(state);
  assert(w.document.querySelector('#faultBox').textContent.includes(catalogs[language]['egr inlet throttle diagnostics (Logged Low)']));
  // New layout: translated dials, tab labels and the amber fault lamp with its count.
  assert(w.document.querySelector('#g1').textContent.includes(catalogs[language]['ENGINE SPEED']));
  assert.equal(w.document.querySelector('#tabFaults span').textContent,catalogs[language]['Faults']);
  assert.equal(w.document.querySelector('#faultBadge').textContent,'1');
  assert(w.document.querySelector('#tabFaults').classList.contains('warn'));
  state.mod='SLABS';state.slFaultAge=1;state.slLogged='00000010000000000000000000000000';state.slCurrent=state.slLogged;app.render(state);
  assert(w.document.querySelector('#slFaultBox').textContent.includes(catalogs[language]['front right wheel speed sensor: signal too low']));
  app.renderImu({imu:{on:true,pref:true,ok:true,pitch:2,roll:3,yaw:0,ax:0,ay:0,az:1,q:1,maxp:2,maxr:3}});
  assert(w.document.querySelector('#imuQ').textContent.includes(catalogs[language]['Stable estimate — accelerometer active']));
  console.log('OK: full DOM, messages, faults, commands and export — '+language);
  dom.window.close();
 }
})().catch(error=>{console.error(error);process.exitCode=1;});
