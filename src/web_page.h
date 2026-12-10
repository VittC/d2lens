#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#101112">
<title>D2Lens</title>
<meta name="description" content="ESP32 K-line diagnostics for the Td5 engine ECU, the SLABS and the BCU of the Land Rover Discovery 2.">
<style>
:root{color-scheme:dark;--bg:#101112;--card:#18191b;--tx:#ecebe6;--mut:#9b9ea2;--bd:#2a2c2f;--bd2:#34373a;
  --ok:#6fd47a;--okbg:rgba(111,212,122,.12);--okbd:#2f5a35;--warn:#ffa31a;--warnbg:rgba(255,163,26,.13);--bad:#ff8a80;--badbg:#2a1715;
  --lcd:#9fc785;--lcdtx:#13240f;--white:#f4f1ea;--acc:#6fd47a;--accbg:rgba(111,212,122,.12);--navh:62px;
  --cond:"Barlow Condensed","Roboto Condensed","Arial Narrow",sans-serif-condensed,system-ui,sans-serif;
  --mono:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
*{box-sizing:border-box;min-width:0}
html{-webkit-text-size-adjust:100%}
body{margin:0;font:15px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;color:var(--tx);-webkit-tap-highlight-color:transparent;
  background:var(--bg) repeating-linear-gradient(45deg,rgba(255,255,255,.018) 0 2px,transparent 2px 6px)}
code,.mono{font-family:var(--mono);font-size:12px;overflow-wrap:anywhere}
a{color:var(--ok)}

.top{position:sticky;top:0;z-index:6;background:var(--bg);border-bottom:1px solid var(--bd);padding:8px 14px 6px;padding-top:max(8px,env(safe-area-inset-top))}
.topRow{display:flex;align-items:center;gap:8px;max-width:900px;margin:0 auto}
h1{font:700 19px/1 var(--cond);letter-spacing:.08em;margin:0;margin-right:auto;white-space:nowrap;color:var(--white)}
h1 span{color:var(--ok)}
.pill{padding:3px 9px;border-radius:6px;font:600 13px/1.2 var(--cond);letter-spacing:.04em;border:1px solid currentColor;white-space:nowrap}
.CONNECTED{color:var(--ok)}.CONNECTING,.WAITING,.CLOSING{color:var(--warn)}.STOPPED{color:var(--mut)}.SNIFFING{color:#6aa0ff}
.devPill{background:#33250c;border-color:#33250c;color:var(--warn)}
.infoBtn{min-height:36px;width:36px;padding:0;border-radius:50%;display:inline-flex;align-items:center;justify-content:center;color:var(--mut)}
.infoBtn svg{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round}
#msg{max-width:900px;margin:3px auto 0;color:var(--mut);font-size:12px;min-height:1.2em;overflow-wrap:anywhere}

button{font:inherit;font-size:14px;font-weight:500;min-height:42px;padding:8px 14px;border-radius:10px;border:1px solid var(--bd2);background:var(--card);color:var(--tx);cursor:pointer;touch-action:manipulation}
button:active{transform:scale(.97)}
button:disabled{opacity:.4;cursor:default;transform:none}
button:focus-visible,a:focus-visible{outline:2px solid var(--ok);outline-offset:2px}
button.pri{background:var(--lcd);border-color:var(--lcd);color:var(--lcdtx);font-weight:700}
button.danger{background:var(--badbg);border-color:#4a2a27;color:var(--bad);font-weight:600}
button.sm{min-height:32px;padding:4px 12px;font-size:13px}
.btnLabel{font:700 15px/1 var(--cond);letter-spacing:.05em;text-transform:uppercase}

.devWrap{max-width:900px;margin:8px auto 0;padding:0 14px}
.devBanner{background:#2b1f0c;color:var(--warn);border:1px solid #5a3d0d;font-size:13px;line-height:1.4;padding:8px 12px;border-radius:10px}
.devBanner b{display:block;font-size:14px}
.secAsk{border-color:var(--warn)}
.secAsk>b{color:var(--warn)}
.secAsk p{margin:4px 0 8px}
.secAsk button{width:100%}
.fullBar{display:flex;gap:10px;align-items:center;flex-wrap:wrap;border-color:var(--acc,var(--warn))}
.fullBar>div{flex:1 1 220px}
.fullBar button{flex:0 0 auto}

.app{display:block}
main{padding:12px 14px calc(var(--navh) + 24px + env(safe-area-inset-bottom));max-width:900px;margin:0 auto}
.page{display:none}.page.sel{display:block}
#groups{display:none;gap:8px;overflow-x:auto;padding:10px 14px 0;max-width:900px;margin:0 auto;scrollbar-width:none}
#app[data-page="inst"] #groups{display:flex}
.gtab{flex:none;display:inline-flex;align-items:center;gap:6px;min-height:38px;padding:0 14px;border-radius:19px;font:600 15px/1 var(--cond);letter-spacing:.04em;color:var(--mut);white-space:nowrap}
.gtab svg,.tab svg{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex:none}
.gtab.sel{color:var(--ok);background:var(--okbg);border-color:var(--okbd)}
#tabs{display:flex;background:#141516;border-top:1px solid var(--bd);z-index:5;position:fixed;left:0;right:0;bottom:0;padding:4px 2px env(safe-area-inset-bottom)}
.tab{position:relative;flex:1 1 0;min-height:var(--navh);display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;padding:6px 0;border:1px solid transparent;border-radius:12px;background:none;color:var(--mut);font:600 10.5px/1.15 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;letter-spacing:-.01em}
.tab span{max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.tab.sel{color:var(--ok);background:var(--okbg)}
.tab.warn{color:var(--warn);background:var(--warnbg);border-color:#8a5a10;box-shadow:0 0 14px rgba(255,163,26,.3)}
.tab:active{transform:none}
.badge{position:absolute;top:3px;right:calc(50% - 26px);min-width:18px;height:18px;padding:0 4px;border-radius:9px;background:var(--warn);color:#1a1205;font:700 12px/18px var(--cond);text-align:center}
.onlyLand{display:none!important}
@media (max-width:389px){.tab{font-size:9.5px}.tab svg{width:18px;height:18px}}

@media (orientation:landscape) and (min-width:640px){
  body{height:100vh;height:100dvh;display:flex;flex-direction:column;overflow:hidden;
    padding:0 env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
  .top{position:static;padding-top:4px;padding-bottom:3px}
  #devBanner{display:none!important}
  .topRow,#msg,.devWrap{max-width:none}
  .app{flex:1;min-height:0;display:grid;grid-template-columns:98px minmax(0,1fr) 98px}
  main{overflow-y:auto;max-width:none;width:100%;padding:10px 14px}
  #groups,#app[data-page="inst"] #groups{display:flex;flex-direction:column;gap:4px;padding:8px 6px;margin:0;border-right:1px solid var(--bd);overflow-y:auto}
  .gtab{flex:1 1 0;min-height:0;max-height:84px;flex-direction:column;justify-content:center;gap:3px;padding:4px 1px;border-radius:10px;font:600 10.5px/1.15 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;letter-spacing:0;white-space:normal;overflow-wrap:break-word;text-align:center}
  #tabs{position:static;flex-direction:column;gap:2px;padding:4px;border-top:none;border-left:1px solid var(--bd);overflow-y:auto}
  .tab{flex:1 1 0;max-height:84px;min-height:0;gap:2px;padding:2px 1px}
  .tab span{white-space:normal;overflow-wrap:break-word;text-align:center}
  .badge{right:6px}
  .onlyPort{display:none!important}
  .onlyLand{display:flex!important}
}

section{margin-top:18px}
section:first-child{margin-top:4px}
h2{font:700 13px/1.2 var(--cond);color:var(--mut);margin:0 0 8px;text-transform:uppercase;letter-spacing:.06em}
h3{font-size:15px;font-weight:600;margin:0 0 6px}
p{margin:6px 0}
.c{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:10px 12px}
.hint{color:var(--mut);font-size:13px}
.warnTx{color:var(--warn)}
.badTx{color:var(--bad)}
.ctrls{display:flex;gap:8px;flex-wrap:wrap;margin:10px 0}
.ctrls.fill > button{flex:1 1 140px}

.gview{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:10px;align-items:center}
.gauge svg{display:block;width:100%;height:auto}
#g1{grid-column:1/3;justify-self:center;width:min(88vw,340px)}
#g2{width:100%;max-width:220px;justify-self:center}
.tiles{display:grid;gap:6px;align-content:center}
.tile{padding:6px 10px}
.tile .l{font:600 12px/1.2 var(--cond);letter-spacing:.05em;text-transform:uppercase;overflow-wrap:break-word}
.tile .v{font:700 22px/1.15 var(--cond);margin-top:1px}
.tile .u{color:var(--ok)}
@media (orientation:landscape) and (min-width:640px){
  .gview{gap:8px 18px}
  #g1,#g2{grid-column:auto;width:min(100%,calc(100dvh - 170px));max-width:none}
  #g1{justify-self:end}#g2{justify-self:start}
  .tiles{grid-column:1/3;grid-template-columns:repeat(4,minmax(0,1fr))}
}
.lights{display:grid;grid-template-columns:repeat(auto-fill,minmax(170px,1fr));gap:8px}
.light{display:flex;align-items:center;gap:10px}
.dot{flex:none;width:14px;height:14px;border-radius:50%;background:#2a2c2f}
.dot.on{background:var(--ok);box-shadow:0 0 10px rgba(111,212,122,.45)}
.light .v{font:600 18px/1.2 var(--cond)}
.empty{text-align:center;padding:24px 16px}
.empty button{margin-top:10px}

.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:8px}
.l{font-size:12px;color:var(--mut);line-height:1.3}
.v{font-size:20px;font-weight:600;font-variant-numeric:tabular-nums;line-height:1.25;margin-top:2px}
.u{font-size:12px;font-weight:500;color:var(--mut);margin-left:3px}
.na{color:var(--mut);font-weight:400}
.cand .l::after{content:"\00a0?";color:var(--warn)}
.lcd{display:inline-block;padding:2px 10px;border-radius:6px;border:2px solid #2b2d30;background:var(--lcd);color:var(--lcdtx);font:20px/1.2 var(--mono);font-variant-numeric:tabular-nums;box-shadow:inset 0 0 8px rgba(30,60,20,.4)}
.lcd.amber{background:#ffc46b}.lcd.red{background:#ff8a80}

.kv{display:flex;justify-content:space-between;align-items:baseline;gap:12px;padding:8px 0;border-bottom:1px solid var(--bd)}
.kv:last-child{border-bottom:none}
.kv .l{font-size:14px;flex:0 0 auto;max-width:45%}
.kv .val{text-align:right;overflow-wrap:anywhere;min-width:0}

.flist{margin:6px 0 0;padding:0;list-style:none}
.flist li{padding:7px 0 7px 14px;border-bottom:1px solid var(--bd);position:relative;font-size:14px}
.flist li:last-child{border-bottom:none}
.flist li::before{content:"";position:absolute;left:0;top:14px;width:6px;height:6px;border-radius:50%;background:var(--warn)}
.none{color:var(--ok);font-weight:500;margin-top:4px}
.raw{margin-top:10px;padding:8px;border-radius:8px;background:#0a0b0b;color:var(--mut)}

.rows{display:grid;gap:0}
.row{padding:8px 0;border-bottom:1px solid var(--bd)}
.row:last-child{border-bottom:none}
.rowHead{display:flex;justify-content:space-between;gap:8px;font-size:13px}
.rowHead b{font-family:var(--mono)}
.row code{display:block;margin-top:3px}
.ok1{color:var(--ok)}

.bits{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:4px;margin-top:6px}
.bit{display:flex;justify-content:space-between;gap:6px;padding:5px 8px;border:1px solid var(--bd);border-radius:8px;font-size:12px}
.bit .n{color:var(--mut);margin-right:4px}
.bit b{font-variant-numeric:tabular-nums;color:var(--mut);font-weight:500}
.bit.one{border-color:var(--okbd);background:var(--okbg)}
.bit.one b{color:var(--ok);font-weight:700}

details{border-top:1px solid var(--bd)}
details:first-child{border-top:none}
summary{cursor:pointer;padding:10px 0;font-weight:600;font-size:14px;list-style:none;display:flex;justify-content:space-between;gap:8px}
summary::-webkit-details-marker{display:none}
summary::after{content:"+";color:var(--mut);font-weight:400}
details[open]>summary::after{content:"\2212"}
details.note{border:none}
details.note>summary{padding:4px 0;font-weight:500;font-size:13px;color:var(--ok);justify-content:flex-start}
details.note>summary::after{content:""}
.set{padding:7px 0;border-bottom:1px solid var(--bd);font-size:14px}
.set:last-child{border-bottom:none}

.actGrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:8px}
.actGrid button{min-height:48px;text-align:left;line-height:1.25}
.actGrid button small{display:block;font-size:11px;color:var(--mut);font-weight:400;margin-top:2px}
.actHead{grid-column:1/-1;font:700 13px/1.2 var(--cond);color:var(--mut);text-transform:uppercase;letter-spacing:.06em;margin:8px 0 0}
.banner{padding:10px 12px;border-radius:12px;border:1px solid currentColor;font-size:13px;margin-bottom:12px}
.banner.warnTx{background:#2b1f0c}

pre{background:#0a0b0b;border:1px solid var(--bd);border-radius:12px;padding:10px;font:11px/1.5 var(--mono);color:var(--lcd);overflow:auto;max-height:60vh;white-space:pre-wrap;overflow-wrap:anywhere;margin:0}

.seg{display:inline-flex;border:1px solid var(--bd2);border-radius:10px;overflow:hidden;background:var(--card)}
.seg button{border:none;border-radius:0;min-height:36px;background:none;color:var(--mut)}
.seg button.sel{background:var(--okbg);color:var(--ok);font-weight:600}
.segWrap{display:flex;justify-content:center;margin:2px 0 10px}
.level{display:flex;justify-content:center;padding:6px 0 2px}
.levelSvg{width:min(280px,74vw);height:auto;filter:drop-shadow(0 4px 12px rgba(0,0,0,.4))}
#imuBubbleG{transition:transform .12s ease-out}
.lvlRead{text-align:center;color:var(--mut);font-size:13px;margin-top:2px}
.cars{display:grid;grid-template-columns:minmax(0,1fr);gap:10px;max-width:360px;margin:0 auto}
.cars .c{text-align:center;padding:8px 6px 10px;background:#050505;border:2px solid #2b2d30;box-shadow:inset 0 0 0 1px #46494d}
.cars .l{font:700 14px/1.2 var(--cond);letter-spacing:.06em;text-transform:uppercase;color:var(--white)}
.carSvg{width:100%;height:auto}
.ref{stroke:#7d8186;stroke-dasharray:4 4}
#carSideG,#carRearG,#needleSide,#needleRear{transition:transform .12s ease-out}
.needle{fill:var(--white)}
.maxRow{display:flex;align-items:center;justify-content:center;flex-wrap:wrap;gap:6px 12px;margin-top:10px;font-size:13px;color:var(--mut)}
@media (orientation:landscape) and (min-width:640px){.cars{grid-template-columns:repeat(2,minmax(0,1fr));max-width:720px}
  .cars .carSvg{display:block;width:auto;max-width:100%;height:max(110px,calc(100dvh - 205px));margin:0 auto}
  .segWrap{margin:0 0 6px}.seg button{min-height:32px}}

.mods{display:grid;gap:10px}
@media (min-width:720px){.mods{grid-template-columns:repeat(3,minmax(0,1fr))}}
.mod{display:flex;flex-direction:column;gap:8px;padding:14px}
.mod.on{border-color:var(--okbd);box-shadow:0 0 0 1px var(--okbd) inset}
.mod.busy{border-color:var(--warn);box-shadow:0 0 0 1px var(--warn) inset}
.modHead{display:flex;align-items:center;gap:12px}
.modIco{flex:0 0 44px;height:44px;border-radius:12px;background:#222426;color:var(--mut);display:flex;align-items:center;justify-content:center}
.mod.on .modIco{color:var(--ok);background:var(--okbg)}
.modIco svg{width:26px;height:26px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}
.modHead h3{margin:0;font:700 20px/1.1 var(--cond);letter-spacing:.04em}
.modHead .hint{font-size:12px}
.mod p{margin:0;font-size:14px}
.req{font-size:12px;color:var(--mut);display:flex;gap:6px;align-items:baseline}
.req::before{content:"";flex:0 0 6px;height:6px;border-radius:50%;background:var(--mut);transform:translateY(-1px)}
.modSt{font:600 13px/1.2 var(--cond);letter-spacing:.04em;color:var(--warn);display:none}
.mod.busy .modSt,.mod.on .modSt{display:block}
.mod.on .modSt{color:var(--ok)}
.mod button{width:100%;margin-top:auto}
.mod button.full{margin-top:0}
.fullOk{font:600 13px/1.2 var(--cond);letter-spacing:.04em;color:var(--ok)}
.connRow{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:10px;margin-top:12px}
.devToggle label{display:flex;align-items:center;gap:10px;font-size:15px;font-weight:600;cursor:pointer;min-height:42px}
.devToggle input{width:20px;height:20px;margin:0;accent-color:var(--warn)}
.devToggle .hint{margin:0 0 0 30px;font-size:12px}
.sniffBar{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:12px;color:#6aa0ff;border-color:#2c3f66}
.sniffBar button{flex:0 0 auto}
#homeBcuSaved{margin-top:12px}

.about h3{font:700 30px/1 var(--cond);letter-spacing:.06em;color:var(--white);margin:0 0 6px}
.about h3 span{color:var(--ok)}
.about .lead{margin:0 0 4px;color:var(--white);font-size:15px}
.credits{display:grid;gap:6px}
.credits .c b{display:block;font:600 16px/1.2 var(--cond)}
.language{display:flex;align-items:center;justify-content:space-between;gap:10px;font-size:15px;font-weight:600}
.language select{font:inherit;font-weight:500;min-height:42px;background:var(--bg);color:var(--tx);border:1px solid var(--bd2);border-radius:10px;padding:0 8px}
</style>
</head>
<body>
<header class="top">
  <div class="topRow">
    <h1>D2<span>LENS</span></h1>
    <span id="devPill" class="pill devPill" style="display:none" title="Developer mode active">DEV</span>
    <span id="state" class="pill STOPPED">...</span>
    <button class="infoBtn onlyPort" onclick="selectTab('about')" aria-label="About and license"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="8.5"/><path d="M12 11v5M12 8v.5"/></svg></button>
  </div>
  <div id="msg"></div>
</header>
<div class="devWrap" id="devBanner" style="display:none">
  <div class="devBanner"><b>Developer mode active</b> ECU/BCU writes and potentially harmful operations enabled. Access is protected by the WiFi password.</div>
</div>
<div class="devWrap" id="secAsk" style="display:none">
  <div class="c secAsk">
    <b>SecurityAccess failed</b>
    <div id="secAskWhy" class="hint"></div>
    <p class="hint">Reading continues without authentication. Retry the seed-key exchange?</p>
    <button id="secAskBtn" class="pri" onclick="secRetry()">Retry</button>
  </div>
</div>
<!-- BCU connected read-only: one-tap full access (SecurityAccess) from every page -->
<div class="devWrap" id="bcuFull" style="display:none">
  <div class="c fullBar">
    <div><b>BCU read-only</b><div id="bcuFullWhy" class="hint"></div></div>
    <button id="bcuFullBtn" class="pri" onclick="fullAccess()">Enable full access</button>
  </div>
</div>
<div class="app" id="app" data-page="conn">
<nav id="groups" aria-label="Reading groups"></nav>
<main>
  <div class="page sel" id="conn">
    <div id="sniffBar" class="c sniffBar" style="display:none">
      <span><b>Passive listening active</b><br><span class="hint">No transmission on the line.</span></span>
      <button class="sm" onclick="cmd('sniff_off')">Stop</button>
    </div>
    <div class="mods">
      <div class="mod c" id="modECU">
        <div class="modHead"><span class="modIco"><svg viewBox="0 0 24 24"><path d="M4 10h3l2-3h5v3h2l2-2h2v8h-2l-2-2h-2v3H9l-2-3H4z"/><path d="M2 11v4"/></svg></span>
          <div><h3>Engine ECU</h3><div class="hint">Td5 · address 13</div></div></div>
        <p>Engine speed, temperatures, pressures, injection, accelerator and faults.</p>
        <div class="req">Ignition on</div>
        <div class="modSt" id="modECUst"></div>
        <button id="modECUbtn" class="pri" onclick="homeConn('ECU')">Connect</button>
      </div>
      <div class="mod c" id="modSLABS">
        <div class="modHead"><span class="modIco"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="3"/><path d="M12 4v5M12 15v5M4 12h5M15 12h5"/></svg></span>
          <div><h3>SLABS</h3><div class="hint">ABS and suspension · address 29</div></div></div>
        <p>Suspension heights, inputs, supply voltage and faults.</p>
        <div class="req">Stationary vehicle, ignition on</div>
        <div class="modSt" id="modSLABSst"></div>
        <button id="modSLABSbtn" class="pri" onclick="homeConn('SLABS')">Connect</button>
      </div>
      <div class="mod c" id="modBCU">
        <div class="modHead"><span class="modIco"><svg viewBox="0 0 24 24"><path d="M3 16l2-6c.4-1.2 1.5-2 2.8-2h8.4c1.3 0 2.4.8 2.8 2l2 6"/><rect x="2" y="13" width="20" height="5" rx="1.5"/><circle cx="7" cy="18" r="1.6"/><circle cx="17" cy="18" r="1.6"/><path d="M9 8l1-3h4l1 3"/></svg></span>
          <div><h3>BCU</h3><div class="hint">Body · address 40</div></div></div>
        <p>Read-only inputs, configuration and pages 08.</p>
        <div class="req" id="modBCUreq">Cycling the ignition first may help</div>
        <div class="modSt" id="modBCUst"></div>
        <button id="modBCUbtn" class="pri" onclick="homeConn('BCU')">Connect</button>
        <button id="modBCUfull" class="full" onclick="fullAccess()" style="display:none">Enable full access</button>
        <div id="modBCUfullOk" class="fullOk" style="display:none">● Full access active</div>
        <div id="modBCUfullWhy" class="hint" style="display:none"></div>
      </div>
    </div>
    <div class="connRow">
      <div class="c devToggle">
        <label><input id="devChk" type="checkbox" onchange="setDev(this.checked)"> Developer mode</label>
        <div class="hint">Actuators, fault clearing and BCU functions</div>
      </div>
      <label class="c language"><span>Language</span><select id="languageSelect" aria-label="Language"><option value="en">English</option><option value="it">Italiano</option><option value="fr">Français</option><option value="de">Deutsch</option><option value="es">Español</option></select></label>
      <button id="connStop" class="danger" onclick="cmd('disconnect')" style="display:none">Disconnect</button>
    </div>
    <div class="c" id="homeBcuSaved" style="display:none">
      <b>Last BCU reading</b>
      <p class="hint">Results remain available until the board restarts.</p>
      <button style="width:100%" onclick="saveBcu()">Save results</button>
    </div>
  </div>

  <div class="page" id="inst">
    <div class="c empty" id="instEmpty">
      <b>No control unit connected</b>
      <div class="hint">Choose ECU, SLABS or BCU on the Connect tab.</div>
      <button class="pri" onclick="selectTab('conn')">Connect</button>
    </div>
    <div class="gview" id="gview" style="display:none">
      <div class="gauge" id="g1"></div>
      <div class="gauge" id="g2"></div>
      <div class="tiles" id="tiles"></div>
    </div>
    <div class="lights" id="lview" style="display:none"></div>
    <div id="allGroups" style="display:none"></div>
    <div id="mainBcu" style="display:none">
      <p class="note">BCU diagnostics: vehicle stationary, engine OFF. Even read-only sessions may interrupt the instrument cluster and indicators.</p>
      <div id="bcuGread">
        <section>
          <h2>BCU readings</h2>
          <div class="c">
            <div id="bcuReadStatus" style="font-weight:600">No readings yet.</div>
            <div class="ctrls fill">
              <button id="bcuInputsBtn" class="pri" disabled onclick="cmd('bcu_inputs')">Read inputs</button>
              <button id="bcuSettingsBtn" class="pri" disabled onclick="cmd('bcu_settings')">Read configuration</button>
              <button id="bcuPagesBtn" disabled onclick="cmd('bcu_pages')">Read pages 08</button>
              <button id="bcuStopBtn" disabled onclick="cmd('bcu_stop')">Stop reading</button>
              <button id="bcuSaveBtn" disabled onclick="saveBcu()">Save results</button>
            </div>
            <details class="note"><summary>How readings work</summary>
              <p class="hint">Each button runs one scan: about 62 seconds for inputs and 24 for configuration. Repeat after changing a door or switch state.</p>
              <p class="hint">Responses are raw: byte meanings still need verification. All-zero data may be masked by the BCU and does not prove that inputs are off. Configuration is read only.</p>
            </details>
          </div>
        </section>
        <section id="bcuUnlockPanel" style="display:none">
          <h2>BCU SecurityAccess</h2>
          <div class="c">
            <div id="bcuSecStatus" style="font-weight:600">Status: not run, reads without authentication.</div>
            <p class="hint">Optional. On connection the BCU stays read-only without authentication, and many reads still answer. SecurityAccess (seed-key, one attempt per press) is needed for reads that require it and for the actuators on the Commands tab. Each read shows whether it was made with or without authentication.</p>
            <button id="bcuSecBtn" class="pri" onclick="fullAccess()" disabled>Enable full access</button>
          </div>
        </section>
        <div id="bcuReadRows"></div>
      </div>
      <div id="bcuGpages">
        <p class="hint">Pages 08 are read with Read pages 08 in the Readings group.</p>
        <section id="bcuPagesSec" style="display:none">
          <h2>Pages 08 · Body / Instruments / Power</h2>
          <div class="c">
            <details class="note"><summary>Unverified: interpreting bits</summary>
              <p class="hint">Exploratory reading with <code>22 08 01/02/03</code>. The service and bit-to-function mapping are <b>unverified</b>: the bit expansion below is a hypothesis. Read, change a known input, then read again and compare the bits.</p>
            </details>
            <div id="bcuPagesBox"></div>
          </div>
        </section>
      </div>
      <div id="bcuGcat">
        <section>
          <h2>BCU settings catalog</h2>
          <p class="hint">The BCU seed-to-key algorithm is currently under testing; access is confirmed only by a valid BCU response.</p>
          <div class="c">
            <p class="hint">Configuration topics grouped by function. Byte mappings are still being verified; current values and configuration writes are unavailable.</p>
            <div id="bcuSettingsCatalog" class="hint">Loading catalog…</div>
          </div>
        </section>
      </div>
    </div>
  </div>

  <div class="page" id="faults">
    <div class="ctrls fill" style="margin-top:0">
      <button class="pri" onclick="cmd('faults')">Read faults</button>
      <button id="clearBtn" class="danger" onclick="doAct('clear','Clear stored faults from control unit '+curMod+'?')">Clear faults</button>
    </div>
    <p class="hint">Reads faults from the connected unit. SLABS reads them automatically when the session opens. Clearing requires developer mode.</p>
    <section>
      <h2>Engine ECU</h2>
      <div class="c" id="faultBox"><span class="hint">Not read yet. Connect to the ECU and select Read faults.</span></div>
    </section>
    <section>
      <h2>SLABS (ABS and suspension)</h2>
      <div class="c" id="slFaultBox"><span class="hint">Not read yet. Connect to SLABS with the vehicle stationary and ignition on.</span></div>
    </section>
    <section>
      <h2>BCU (read-only, experimental)</h2>
      <div class="c" id="bcuFaultBox"><span class="hint">Not read yet. Cycle the ignition, connect to the BCU and select Read faults. The standard request 18 00 FF 00 returns a raw response that needs decoding.</span></div>
    </section>
  </div>

  <div class="page" id="act">
    <div id="actLocked">
      <div class="c">
        <h3>Commands locked</h3>
        <p class="hint">Commands operate vehicle hardware (pump, lamps, fans, glow plugs, injectors). Use only with <b>engine stopped and ignition on</b>. Enable <b>developer mode</b> on the Connect tab to unlock them.</p>
        <button onclick="selectTab('conn')">Go to Connect</button>
      </div>
    </div>
    <div id="actUnlocked" style="display:none">
      <div class="banner warnTx">Engine stopped, ignition on. Each command asks for confirmation and acts on the vehicle immediately.</div>
      <div class="actGrid" id="actGrid"></div>
      <section id="bcuActPanel" style="display:none">
        <h2>BCU actuators — candidate functions</h2>
        <details class="note"><summary>Before use</summary>
          <p class="hint">Enable full BCU access first (button at the top while the BCU is connected). Function names, duration and effects require verification on the vehicle. Each command is sent once. Headlamp wash and volumetric sensor supply share a command.</p>
        </details>
        <div id="bcuActResult" class="hint" style="margin:6px 0 10px"></div>
        <div class="actGrid" id="bcuActGrid"></div>
      </section>
    </div>
  </div>

  <div class="page" id="diag">
    <section>
      <h2>Session</h2>
      <div class="c" id="sessBox"></div>
    </section>
    <section>
      <h2>Identification</h2>
      <div class="c" id="idBox"><span class="hint">Available when connected.</span></div>
    </section>
    <section>
      <h2>Attitude sensor (IMU)</h2>
      <div class="c">
        <div id="imuOff">
          <p class="hint">Measures pitch, roll, yaw rate and acceleration with an MPU-6050 (GY-521) on GPIO1/GPIO3 I2C. Enabling it assigns those pins to I2C and <b>disables the serial console</b>; the board restarts to apply the change. The Attitude tab appears when the sensor responds.</p>
          <button id="imuEnBtn" class="pri" style="width:100%" onclick="imuToggle(true)">Enable IMU (restart)</button>
        </div>
        <div id="imuOnCtl" style="display:none">
          <div id="imuWarn" class="banner badTx" style="display:none">Sensor not detected: check I2C wiring (SDA=GPIO1, SCL=GPIO3, 3V3, GND).</div>
          <p class="hint" id="imuOnTx">IMU enabled.</p>
          <button style="width:100%" onclick="imuToggle(false)">Disable IMU (restore console)</button>
        </div>
      </div>
    </section>
    <section>
      <h2>BCU slow init (5 baud)</h2>
      <div class="c" id="bcuBox"><span class="hint">No attempts yet.</span></div>
    </section>
    <section>
      <h2>Passive listening</h2>
      <div class="c">
        <button id="sniffBtn" style="width:100%" onclick="toggleSniff()">Start listening</button>
        <p class="hint">Listens without transmitting. Use it to inspect traffic or diagnose a stuck line.</p>
      </div>
    </section>
    <section>
      <h2>Firmware update</h2>
      <div class="c">
        <p class="hint">Upload the firmware.bin file built by PlatformIO (folder .pio/build/d2lens).
        The K-line session is closed and the board restarts with the new firmware; an invalid file keeps the current one.</p>
        <p class="hint badTx" id="fwLock">Requires developer mode (Connect tab).</p>
        <input id="fwFile" type="file" accept=".bin,application/octet-stream" onchange="fwPick()" style="width:100%;margin:6px 0">
        <progress id="fwProg" max="100" value="0" style="width:100%;display:none"></progress>
        <button id="fwBtn" class="pri" style="width:100%" disabled onclick="fwSend()">Update firmware</button>
        <p class="hint" id="fwStatus" data-no-i18n></p>
      </div>
    </section>
    <section>
      <h2>K-line traffic</h2>
      <pre id="log">...</pre>
    </section>
  </div>

  <div class="page" id="imu">
    <div id="imuOn">
      <div class="segWrap"><div id="imuStyleTog" class="seg">
        <button id="styCar" onclick="imuStyle('car')">Vehicle view</button>
        <button id="styBub" onclick="imuStyle('bubble')">Bubble</button>
      </div></div>
      <section id="imuCarsWrap">
        <svg width="0" height="0" style="position:absolute" aria-hidden="true"><defs>
          <linearGradient id="metal" x1="0" y1="0" x2="0" y2="1">
            <stop offset="0" stop-color="#f4f6f8"/><stop offset=".48" stop-color="#d2d7dc"/><stop offset="1" stop-color="#9aa1a7"/>
          </linearGradient>
          <linearGradient id="glassG" x1="0" y1="0" x2="0" y2="1">
            <stop offset="0" stop-color="#e6f1fb"/><stop offset="1" stop-color="#9ec3dc"/>
          </linearGradient>
          <radialGradient id="tireG" cx="42%" cy="38%" r="62%">
            <stop offset="0" stop-color="#4b4b4b"/><stop offset="1" stop-color="#0c0c0c"/>
          </radialGradient>
          <radialGradient id="rimG" cx="40%" cy="36%" r="64%">
            <stop offset="0" stop-color="#f1f1f1"/><stop offset="1" stop-color="#8b9196"/>
          </radialGradient>
          <linearGradient id="groundG" x1="0" y1="0" x2="0" y2="1">
            <stop offset="0" stop-color="#8c6d4b"/><stop offset="1" stop-color="#58401f"/>
          </linearGradient>
        </defs></svg>
        <div class="cars">
          <div class="c" style="text-align:center">
            <svg viewBox="0 0 220 210" class="carSvg" aria-label="Pitch">
              <g id="gaugeSide"></g>
              <g id="needleSide"><polygon class="needle" points="110,44 105,32 115,32"/></g>
              <line id="refSide" x1="46" y1="176" x2="174" y2="176" class="ref"/><g id="carSideG"><image x="35" y="104" width="150" height="70" preserveAspectRatio="xMidYMid meet" href="data:image/png;base64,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"/></g>
            </svg>
            <div class="l">Pitch</div><div class="lcd" id="imuPitch2">--</div>
          </div>
          <div class="c" style="text-align:center">
            <svg viewBox="0 0 220 210" class="carSvg" aria-label="Roll">
              <g id="gaugeRear"></g>
              <g id="needleRear"><polygon class="needle" points="110,44 105,32 115,32"/></g>
              <line id="refRear" x1="60" y1="180" x2="160" y2="180" class="ref"/><g id="carRearG"><image x="67" y="101" width="86" height="80" preserveAspectRatio="xMidYMid meet" href="data:image/png;base64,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"/></g>
            </svg>
            <div class="l">Roll</div><div class="lcd" id="imuRoll2">--</div>
          </div>
        </div>
      </section>
      <section id="imuBubbleWrap">
        <div class="level">
          <svg viewBox="0 0 240 240" class="levelSvg" aria-label="Bubble level">
            <defs>
              <radialGradient id="lvlBezel" cx="38%" cy="30%" r="78%">
                <stop offset="0%" stop-color="#565656"/><stop offset="55%" stop-color="#2c2c2c"/><stop offset="100%" stop-color="#0e0e0e"/>
              </radialGradient>
              <radialGradient id="lvlWater" cx="40%" cy="34%" r="82%">
                <stop offset="0%" stop-color="#eef8ff"/><stop offset="52%" stop-color="#c4e3f4"/><stop offset="100%" stop-color="#86b7d4"/>
              </radialGradient>
              <radialGradient id="lvlGlass" cx="50%" cy="20%" r="72%">
                <stop offset="0%" stop-color="#fff" stop-opacity=".6"/><stop offset="34%" stop-color="#fff" stop-opacity=".08"/><stop offset="100%" stop-color="#fff" stop-opacity="0"/>
              </radialGradient>
              <radialGradient id="bubG" cx="36%" cy="30%" r="72%"><stop offset="0%" stop-color="#e2ffe9"/><stop offset="45%" stop-color="#5ed18a"/><stop offset="100%" stop-color="#2d9a57"/></radialGradient>
              <radialGradient id="bubA" cx="36%" cy="30%" r="72%"><stop offset="0%" stop-color="#fff0cf"/><stop offset="45%" stop-color="#e6a84a"/><stop offset="100%" stop-color="#b9741a"/></radialGradient>
              <radialGradient id="bubR" cx="36%" cy="30%" r="72%"><stop offset="0%" stop-color="#ffd9d4"/><stop offset="45%" stop-color="#ef6a5c"/><stop offset="100%" stop-color="#b3261e"/></radialGradient>
            </defs>
            <circle cx="120" cy="120" r="117" fill="url(#lvlBezel)"/>
            <circle cx="120" cy="120" r="104" fill="url(#lvlWater)"/>
            <g fill="none">
              <circle cx="120" cy="120" r="30.4" stroke="#2b5c74" stroke-opacity=".3"/>
              <circle cx="120" cy="120" r="68.4" stroke="#b3261e" stroke-opacity=".55" stroke-dasharray="3 4"/>
              <circle cx="120" cy="120" r="76" stroke="#2b5c74" stroke-opacity=".16"/>
              <line x1="120" y1="20" x2="120" y2="220" stroke="#2b5c74" stroke-opacity=".3"/>
              <line x1="20" y1="120" x2="220" y2="120" stroke="#2b5c74" stroke-opacity=".3"/>
            </g>
            <text x="152" y="116" font-size="9" fill="#2b5c74" opacity=".6">20°</text>
            <text x="190" y="116" font-size="9" fill="#b3261e" opacity=".8">45°</text>
            <circle cx="120" cy="120" r="2.5" fill="#2b5c74" opacity=".5"/>
            <g id="imuBubbleG">
              <circle id="imuBubble" cx="120" cy="120" r="25" fill="url(#bubG)" stroke="#1d7a44" stroke-opacity=".55"/>
              <ellipse cx="112" cy="110" rx="9" ry="5" fill="#fff" opacity=".5"/>
            </g>
            <circle cx="120" cy="120" r="104" fill="url(#lvlGlass)" pointer-events="none"/>
          </svg>
        </div>
        <div class="lvlRead" id="imuLvlRead">&nbsp;</div>
      </section>
      <div class="grid" style="margin-top:12px">
        <div class="c"><div class="l">Pitch</div><div class="v" id="imuPitch">n/a</div></div>
        <div class="c"><div class="l">Roll</div><div class="v" id="imuRoll">n/a</div></div>
        <div class="c"><div class="l">Yaw rate</div><div class="v" id="imuYaw">n/a</div></div>
        <div class="c"><div class="l">Longitudinal acceleration (X)</div><div class="v" id="imuAx">n/a</div></div>
        <div class="c"><div class="l">Lateral acceleration (Y)</div><div class="v" id="imuAy">n/a</div></div>
        <div class="c"><div class="l">Vertical acceleration (Z)</div><div class="v" id="imuAz">n/a</div></div>
      </div>
      <div id="imuQ" class="hint" style="text-align:center;margin-top:8px">&nbsp;</div>
      <div class="maxRow"><span>Maximum: pitch <b id="imuMaxP">-</b> · roll <b id="imuMaxR">-</b></span><button class="sm" onclick="imuMaxReset()">Reset maximums</button></div>
      <div class="ctrls fill" style="margin-top:12px">
        <button onclick="imuZero()">Level (zero)</button>
      </div>
      <p class="hint">Limit 45° both uphill and sideways: green up to 27°, amber up to 45°, red beyond. Park on level ground and select <b>Level</b> to zero the mounting offset. Acceleration includes gravity along the sensor axes. Absolute heading is not displayed because an in-vehicle compass is unreliable.</p>
    </div>
  </div>

  <div class="page about" id="about">
    <h3 data-no-i18n>D2<span>LENS</span></h3>
    <p class="lead">ESP32 K-line diagnostics for the Td5 engine ECU, the SLABS and the BCU of the Land Rover Discovery 2.</p>
    <section>
      <h2>License</h2>
      <div class="c">
        <b>GNU General Public License version 3 (GPL-3.0-only)</b>
        <p>Copyright © D2Lens contributors. This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License version 3, as published by the Free Software Foundation.</p>
        <p class="hint">It is distributed without any warranty, not even the implied warranty of merchantability or fitness for a particular purpose. Full text: <a href="https://www.gnu.org/licenses/gpl-3.0.html">gnu.org/licenses/gpl-3.0</a> (requires an internet connection).</p>
      </div>
    </section>
    <section>
      <h2>Acknowledgements</h2>
      <div class="credits">
        <div class="c"><b data-no-i18n>Vittorio Colao</b><span class="hint">BCU seed-to-key algorithm identification — under testing</span></div>
        <div class="c"><b data-no-i18n>Ekaitza_Itzali</b><span class="hint">Protocol descriptions, identifiers, offsets, scales and faults</span></div>
        <div class="c"><b data-no-i18n>discovery2-diag contributors</b><span class="hint">SLABS protocol observations and known faults · CC BY-SA 4.0</span></div>
        <div class="c"><b data-no-i18n>discovery2-diag (Leijoma) — Valeo BCU capabilities</b><span class="hint">BCU read identifiers (byte meanings still need verification)</span></div>
        <div class="c"><b data-no-i18n>Paul Jacobson · td5keytool</b><span class="hint">Td5 ECU seed-key transformation</span></div>
      </div>
    </section>
  </div>
</main>
<nav id="tabs" aria-label="Tabs">
  <button class="tab sel" data-p="conn"><svg viewBox="0 0 24 24"><path d="M9 7V3M15 7V3M6 7h12v4a6 6 0 0 1-12 0zM12 17v4"/></svg><span>Connect</span></button>
  <button class="tab onlyPort" data-p="inst"><svg viewBox="0 0 24 24"><path d="M4 16a8 8 0 1 1 16 0"/><path d="M12 16l4-5"/><circle cx="12" cy="16" r="1.2"/></svg><span>Gauges</span></button>
  <button class="tab" data-p="faults" id="tabFaults"><svg viewBox="0 0 24 24"><path d="M12 3l10 18H2z"/><path d="M12 10v5M12 18v.5"/></svg><span>Faults</span><b class="badge" id="faultBadge" style="display:none">0</b></button>
  <button class="tab" data-p="act"><svg viewBox="0 0 24 24"><path d="M12 3v8"/><path d="M7 6a8 8 0 1 0 10 0"/></svg><span>Commands</span></button>
  <button class="tab" data-p="diag"><svg viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2"/><path d="M7 9l3 3-3 3M13 15h4"/></svg><span>Diagnostics</span></button>
  <button class="tab" data-p="imu" id="tabImu" style="display:none"><svg viewBox="0 0 24 24"><path d="M3 18l18-6"/><circle cx="12" cy="9" r="3"/><path d="M3 21h18"/></svg><span>Attitude</span></button>
  <button class="tab onlyLand" data-p="about"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="8.5"/><path d="M12 11v5M12 8v.5"/></svg><span>About</span></button>
</nav>
</div>
<script src="/i18n.js"></script>
<script>
const BIT_TEXT = {
  brake:["pressed","released"], brake2:["released","pressed"],
  cruise:["off","on"], cruise_set:["released","pressed"],
  cruise_res:["released","pressed"], fuel_pump:["off","on"],
  sl_door:["closed","open"], sl_rev:['no',"engaged"], sl_neutral:['no',"in neutral"],
  sl_cdl:["disengaged","engaged"], sl_low:["high range","low range"]
};




const SLABS_FAULTS = {
  "3.4":"front right wheel speed sensor: signal too low",
  "10.4":"shuttle valve switch: electrical fault"
};


const FAULTS = {
  "0.0":"egr inlet throttle diagnostics (Logged Low)",
  "0.1":"turbocharger wastegate diagnostics (Logged Low)",
  "0.2":"egr vacuum diagnostics (Logged Low)",
  "0.3":"temperature gauge diagnostics (Logged Low)",
  "0.4":"driver demand problem 1 (Logged Low)",
  "0.5":"driver demand problem 2 (Logged Low)",
  "0.6":"air flow circuit (Logged Low)",
  "0.7":"manifold pressure circuit (Logged Low)",
  "1.0":"inlet air temp. circuit (Logged Low)",
  "1.1":"fuel temp. circuit (Logged Low)",
  "1.2":"coolant temp. circuit (Logged Low)",
  "1.3":"battery volts (Logged Low)",
  "1.4":"reference voltage (Logged Low)",
  "1.5":"ambient air temp. circuit (Logged Low)",
  "1.6":"driver demand supply problem (Logged Low)",
  "1.7":"ambient pressure circuit (Logged Low)",
  "2.0":"egr inlet throttle diagnostics (Logged High)",
  "2.1":"turbocharger wastegate diagnostics (Logged High)",
  "2.2":"egr vacuum diagnostics (Logged High)",
  "2.3":"temperature gauge diagnostics (Logged High)",
  "2.4":"driver demand problem 1 (Logged High)",
  "2.5":"driver demand problem 2 (Logged High)",
  "2.6":"air flow circuit (Logged High)",
  "2.7":"manifold pressure circuit (Logged High)",
  "3.0":"inlet air temp. circuit (Logged High)",
  "3.1":"fuel temperature circuit (Logged High)",
  "3.2":"coolant temp. circuit (Logged High)",
  "3.3":"battery volts (Logged High)",
  "3.4":"reference voltage (Logged High)",
  "3.5":"ambient air temperature circuit (Logged High)",
  "3.6":"driver demand supply problem (Logged High)",
  "3.7":"ambient pressure circuit (Logged High)",
  "4.0":"egr inlet throttle diagnostics (Current)",
  "4.1":"turbocharger wastegate diagnostics (Current)",
  "4.2":"egr vacuum diagnostics (Current)",
  "4.3":"temperature gauge diagnostics (Current)",
  "4.4":"driver demand problem 1 (Current)",
  "4.5":"driver demand problem 2 (Current)",
  "4.6":"air flow circuit (Current)",
  "4.7":"manifold pressure circuit (Current)",
  "5.0":"inlet air temp. circuit (Current)",
  "5.1":"fuel temperature circuit (Current)",
  "5.2":"coolant temp. circuit (Current)",
  "5.3":"battery voltage problem (Current)",
  "5.4":"reference voltage (Current)",
  "5.6":"driver demand supply problem (Current)",
  "5.7":"ambient pressure circuit (Current)",
  "6.0":"cruise lamp drive over temp. (Logged)",
  "6.1":"fuel used output drive over temp. (Logged)",
  "6.2":"radiator fan drive over temp. (Logged)",
  "6.3":"active engine mounting over temp. (Logged)",
  "6.4":"turbocharger wastegate short circuit (Logged)",
  "6.5":"egr inlet throttle short circuit (Logged)",
  "6.6":"egr vacuum modulator short circuit (Logged)",
  "6.7":"temperature gauge short circuit (Logged)",
  "7.0":"air conditioning fan drive over temp. (Logged)",
  "7.1":"fuel pump drive over temp. (Logged)",
  "7.2":"tacho drive over temp. (Logged)",
  "7.3":"gearbox/abs drive over temp. (Logged)",
  "7.4":"air conditioning clutch over temp. (Logged)",
  "7.5":"mil lamp drive over temp. (Logged)",
  "7.6":"glow plug relay drive over temp. (Logged)",
  "7.7":"glowplug lamp drive over temperature (Logged)",
  "8.0":"fuel used output drive open load (Logged)",
  "8.1":"cruise lamp drive open load (Logged)",
  "8.2":"radiator fan drive open load (Logged)",
  "8.3":"active engine mounting open load (Logged)",
  "8.4":"turbocharger wastegate open load (Logged)",
  "8.5":"egr inlet throttle open load (Logged)",
  "8.6":"egr vacuum modulator open load (Logged)",
  "8.7":"temperature gauge open load (Logged)",
  "9.0":"air conditioning fan drive open load (Logged)",
  "9.1":"fuel pump drive open load (Logged)",
  "9.2":"tachometer open load (Logged)",
  "9.3":"gearbox/abs drive open load (Logged)",
  "9.4":"air conditioning clutch open load (Logged)",
  "9.5":"mil lamp drive open load (Logged)",
  "9.6":"glow plug lamp drive open load (Logged)",
  "9.7":"glow plug relay drive open load (Logged)",
  "10.0":"cruise control lamp drive over temperature (Current)",
  "10.1":"fuel used output drive over temperature (Current)",
  "10.2":"radiator fan drive over temperature (Current)",
  "10.3":"active engine mounting over temperature (Current)",
  "10.4":"turbocharger wastegate short circuit (Current)",
  "10.5":"egr inlet throttle short circuit (Current)",
  "10.6":"egr vacuum modulator short circuit (Current)",
  "10.7":"temperature gauge short circuit (Current)",
  "11.0":"air conditioning fan drive open load (Current)",
  "11.1":"fuel pump drive open load (Current)",
  "11.2":"tachometer open load (Current)",
  "11.3":"gearbox/abs drive open load (Current)",
  "11.4":"air conditioning clutch open load (Current)",
  "11.5":"mil lamp drive open load (Current)",
  "11.6":"glowplug lamp drive open load (Current)",
  "11.7":"glowplug relay drive open load (Current)",
  "12.0":"cruise control lamp drive over temp. (Current)",
  "12.1":"fuel used output drive over temp. (Current)",
  "12.2":"radiator fan drive over temp. (Current)",
  "12.3":"active engine mounting over temp. (Current)",
  "12.4":"turbocharger wastegate short circuit (Current)",
  "12.5":"egr inlet throttle short circuit (Current)",
  "12.6":"egr vacuum modulator short circuit (Current)",
  "12.7":"temperature gauge short circuit (Current)",
  "13.0":"air conditioning fan drive open load (Current)",
  "13.1":"fuel pump drive open load (Current)",
  "13.2":"tachometer open load (Current)",
  "13.3":"gearbox/abs drive open load (Current)",
  "13.4":"air conditioning clutch open load (Current)",
  "13.5":"mil lamp drive open load (Current)",
  "13.6":"glowplug lamp drive open load (Current)",
  "13.7":"glowplug relay drive open load (Current)",
  "14.1":"high speed crank (Logged)",
  "15.1":"high speed crank (Logged)",
  "16.1":"high speed crank (Current)",
  "18.1":"can rx/tx error (Logged)",
  "18.2":"can tx/rx error (Logged)",
  "18.5":"noisy crank signal has been detected (Logged)",
  "18.7":"can has had reset failure (Logged)",
  "19.0":"turbocharger under boosting (Logged)",
  "19.1":"turbocharger over boosting (Logged)",
  "19.3":"egr valve stuck open (Logged)",
  "19.4":"egr valve stuck closed (Logged)",
  "20.3":"driver demand 1 out of range (Logged)",
  "20.4":"driver demand 2 out of range (Logged)",
  "20.5":"problem detected with driver demand (Logged)",
  "20.6":"inconsistencies found with driver demand (Logged)",
  "20.7":"injector trim data corrupted (Logged)",
  "21.0":"road speed missing (Logged)",
  "21.2":"vehicle accel. outside bounds of cruise control (Logged)",
  "21.6":"cruise control resume stuck closed (Logged)",
  "21.7":"cruise control set stuck closed (Logged)",
  "22.0":"excessive can bus off (Current)",
  "22.1":"can rx/tx error (Current)",
  "22.2":"can tx/rx error (Current)",
  "22.3":"unable to detect remote can mode (Current)",
  "22.4":"under boost has occurred on this trip (Current)",
  "22.5":"noisy crank signal has been detected (Current)",
  "23.0":"turbocharger under boosting (Current)",
  "23.1":"turbocharger over boosting (Current)",
  "23.2":"over boost has occurred this trip (Current)",
  "23.3":"egr valve stuck open (Current)",
  "23.4":"egr valve stuck closed (Current)",
  "23.6":"problem detected with auto gear box (Current)",
  "24.3":"driver demand 1 out of range (Logged)",
  "24.4":"driver demand 2 out of range (Logged)",
  "24.5":"problem detected with drive demand (Current)",
  "24.6":"inconsistencies found with driver demand (Current)",
  "24.7":"injector trim data corrupted (Current)",
  "25.0":"road speed missing (Current)",
  "25.1":"cruise control system problem (Current)",
  "25.2":"vehicle accel. outside bounds for cruise control (Current)",
  "25.6":"cruise control resume stuck closed (Current)",
  "25.7":"cruise control set stuck closed (Current)",
  "26.0":"inj. 1 peak charge long (Logged)",
  "26.1":"inj. 2 peak charge long (Logged)",
  "26.2":"inj. 3 peak charge long (Logged)",
  "26.3":"inj. 4 peak charge long (Logged)",
  "26.4":"inj. 5 peak charge long (Logged)",
  "26.5":"inj. 6 peak charge long (Logged)",
  "26.6":"topside switch failed post injection (Logged)",
  "27.0":"inj. 1 peak charge short (Logged)",
  "27.1":"inj. 2 peak charge short (Logged)",
  "27.2":"inj. 3 peak charge short (Logged)",
  "27.3":"inj. 4 peak charge short (Logged)",
  "27.4":"inj. 5 peak charge short (Logged)",
  "27.5":"inj. 6 peak charge short (Logged)",
  "27.6":"topside switch failed pre injection (Logged)",
  "28.0":"inj. 1 peak charge long (Current)",
  "28.1":"inj. 2 peak charge long (Current)",
  "28.2":"inj. 3 peak charge long (Current)",
  "28.3":"inj. 4 peak charge long (Current)",
  "28.4":"inj. 5 peak charge long (Current)",
  "28.5":"inj. 6 peak charge long (Current)",
  "28.6":"topside switch failed post injection (Current)",
  "29.0":"inj. 1 peak charge short (Current)",
  "29.1":"inj. 2 peak charge short (Current)",
  "29.2":"inj. 3 peak charge short (Current)",
  "29.3":"inj. 4 peak charge short (Current)",
  "29.4":"inj. 5 peak charge short (Current)",
  "29.5":"inj. 6 peak charge short (Current)",
  "29.6":"topside switch failed pre injection (Current)",
  "30.0":"inj. 1 open circuit (Logged)",
  "30.1":"inj. 2 open circuit (Logged)",
  "30.2":"inj. 3 open circuit (Logged)",
  "30.3":"inj. 4 open circuit (Logged)",
  "30.4":"inj. 5 open circuit (Logged)",
  "30.5":"inj. 6 open circuit (Logged)",
  "31.0":"inj. 1 short circuit (Logged)",
  "31.1":"inj. 2 short circuit (Logged)",
  "31.2":"inj. 3 short circuit (Logged)",
  "31.3":"inj. 4 short circuit (Logged)",
  "31.4":"inj. 5 short circuit (Logged)",
  "31.5":"inj. 6 short circuit (Logged)",
  "32.0":"inj. 1 open circuit (Current)",
  "32.1":"inj. 2 open circuit (Current)",
  "32.2":"inj. 3 open circuit (Current)",
  "32.3":"inj. 4 open circuit (Current)",
  "32.4":"inj. 5 open circuit (Current)",
  "32.5":"inj. 6 open circuit (Current)",
  "33.0":"inj. 1 short circuit (Current)",
  "33.1":"inj. 2 short circuit (Current)",
  "33.2":"inj. 3 short circuit (Current)",
  "33.3":"inj. 4 short circuit (Current)",
  "33.4":"inj. 5 short circuit (Current)",
  "33.5":"inj. 6 short circuit (Current)",
  "34.0":"inj. 1 partial short circuit (Logged)",
  "34.1":"inj. 2 partial short circuit (Logged)",
  "34.2":"inj. 3 partial short circuit (Logged)",
  "34.3":"inj. 4 partial short circuit (Logged)",
  "34.4":"inj. 5 partial short circuit (Logged)",
  "34.5":"inj. 6 partial short circuit (Logged)"
};

let SIG = [];                 
let cells = [];               
let sniffing = false;
let curPage = 'conn';
let lastSt = null;          
let curMod = 'ECU';           
let bcuSnapshot = null;
let bcuSettingsCatalog = null;
let bcuActionButtons = [];
let ecuActionButtons = [];
let bcuActionNames = [];
let bcuActionSending = false;
let latestBcuState = null;

function esc(text){
  return String(text).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}



const PAGE_LABELS=[
  {id:'08 01',name:'BODY',slots:['Side lights','Main beam','Dipped','Front fog','Rear fog',
    'Left indicator','Right indicator','Hazard','Daytime run light','Passenger door',
    'Driver door','Bonnet','Key lock','Key unlock','CDL lock','CDL unlock','Inertia',
    'Ignition key inserted','Transfer box neutral','Park/neutral','Reverse idle',
    'Transfer neutral switch','Autobox W','Autobox X','Autobox Y','Autobox Z','Park Neutral switch',
    'Front left down','Front left up','Front right up','Front right down','Front intermit',
    'Front wash','Front wiper parked','Front wiper speed','Rear wiper','Rear wash',
    'Heated screen','Ignition 2','Engine speed signal']},
  {id:'08 02',name:'INSTRUMENTS',slots:['LH DI','RH DI','LH Tailor DI','RH Tailor DI','Seat belt',
    'Diff lock','Transfer neutral','Autobox manual','Autobox sport','Offroad level','ABS',
    'Traction control','SRS','HDC select','Glow plug','Brake','Oil pressure','Alternator',
    'Check engine','Fuel filter','Transmission temp','Check ACE','Check HDC','Check SLS',
    'Instr. mileage (Km)','BCU mileage (Km)','IP trip switch']},
  {id:'08 03',name:'POWER',slots:['BCU ignition pos.1','BCU ignition pos.2','BCU ignition pos.3',
    'IP ignition pos.2','IDM ignition pos.2','BCU switch power','BCU relay power','IDM battery (V)']}
];


function renderBcuPages(st){
  const sec=document.getElementById('bcuPagesSec');
  const pages=st.bcuPages;
  if(!pages || !pages.some(p=>p)){ sec.style.display='none'; return; }
  sec.style.display='';
  let html='';
  for(let p=0;p<3;p++){
    const meta=PAGE_LABELS[p], raw=(pages[p]||'').trim();
    html+='<div style="margin-top:12px"><h3>'+meta.id+' · '+meta.name+'</h3>';
    html+='<code class="raw" style="display:block;margin-top:0">'+esc(raw||'—')+'</code>';
    const by=raw.split(/\s+/).filter(x=>/^[0-9A-Fa-f]{2}$/.test(x));
    
    if(by.length>=4 && by[0].toUpperCase()==='62'){
      const data=by.slice(3);
      html+='<div class="bits">';
      for(let s=0;s<meta.slots.length;s++){
        const bidx=s>>3, bit=s&7;
        let v=null;
        if(bidx<data.length) v=(parseInt(data[bidx],16)>>bit)&1;
        html+='<div class="bit'+(v?' one':'')+'"><span><span class="n">'+(s+1)+'</span>'+esc(meta.slots[s])+
          '</span><b>'+(v===null?'—':v)+'</b></div>';
      }
      html+='</div>';
    } else if(raw){
      html+="<div class=\"hint\">Response is not in 62 08 0x format: no bit expansion (see raw data).</div>";
    }
    html+='</div>';
  }
  if(st.bcuPagesAge!==null && st.bcuPagesAge!==undefined)
    html+="<div class=\"hint\" style=\"margin-top:10px\">Reading from "+st.bcuPagesAge+" s ago.</div>";
  document.getElementById('bcuPagesBox').innerHTML=html;
}

function renderBcu(st){
  const scan=st.bcuScan;
  if(!scan) return;
  bcuSnapshot={savedAt:new Date().toISOString(),module:st.mod,connection:st.state,
    uptime:st.up,init:st.bcuInit,identity:st.bcuId,security:!!st.sec,scan:scan,settingsCatalog:bcuSettingsCatalog,
    action:{index:st.bcuLastAction,status:st.bcuActionStatus,reply:st.bcuActionReply}};
  const running=scan.state==='running';
  const ready=st.mod==='BCU' && st.state==='CONNECTED' && !running && !st.bcuBusy;
  
  
  const panel=document.getElementById('bcuUnlockPanel');
  if(panel){
    panel.style.display=st.bcuKeygen?'block':'none';
    const unlocked=st.mod==='BCU' && st.sec;
    const sb=document.getElementById('bcuSecStatus');
    if(sb) sb.textContent=unlocked?"Status: SecurityAccess confirmed.":
      (st.bcuBusy?"Status: negotiating…":
       st.secFail?"Status: failed, reads without authentication.":
                  "Status: not run, reads without authentication.");
    // Optional SecurityAccess: only on request, reads work without it.
    const sbtn=document.getElementById('bcuSecBtn');
    if(sbtn) sbtn.disabled=!ready || unlocked || fullAccessSent;
  }
  document.getElementById('bcuInputsBtn').disabled=!ready;
  document.getElementById('bcuSettingsBtn').disabled=!ready;
  document.getElementById('bcuStopBtn').disabled=!running;
  document.getElementById('bcuPagesBtn').disabled=!ready;
  renderBcuPages(st);
  document.getElementById('bcuSaveBtn').disabled=!scan.rows.some(r=>r.age!==null);
  const labels={idle:"No readings yet",running:"Reading in progress",
    complete:"Scan complete",stopped:"Reading stopped"};
  document.getElementById('bcuReadStatus').textContent=(labels[scan.state]||scan.state)+
    (scan.total?' — '+scan.done+'/'+scan.total+" requests completed":'');
  let html='';
  for(const [group,label] of [['inputs',"Inputs"],['settings',"Configuration"]]){
    const rows=scan.rows.filter(r=>r.group===group);
    if(!rows.length) continue;
    html+='<section><h2>'+label+'</h2><div class="c rows">';
    for(const r of rows){
      let note=r.zero?"All-zero data: meaning unverified":
        (r.ok?"Positive response, data needs decoding":r.status);
      if(r.ok && r.authRequired) note="Unauthenticated: this LID may return previous data; meaning unverified.";
      if(r.possibleEcho) note+=' '+"Possible echo: same data as previous scan read; not proof.";
      if(r.authenticated!==null && r.authenticated!==undefined)
        note+=' '+"SecurityAccess at read: "+(r.authenticated?"confirmed":"unconfirmed");
      const bytes=(r.raw||'').trim().split(/\s+/);
      if(r.lid==='21' && r.ok && !r.possibleEcho && bytes.length===6 && bytes[0]==='61' && bytes[1]==='21')
        note+=' '+"Driver door (candidate): "+((parseInt(bytes[2],16)&1)?"open":"closed");
      html+='<div class="row"><div class="rowHead"><b>21 '+esc(r.lid)+'</b><span class="hint">'+
        (r.age===null?"not read":r.age+" s ago")+'</span></div>'+
        (r.raw?'<code>'+esc(r.raw)+'</code>':'')+
        '<div class="hint'+(r.ok&&!r.zero&&!r.authRequired&&!r.possibleEcho?' ok1':'')+'">'+esc(note)+'</div></div>';
    }
    html+='</div></section>';
  }
  document.getElementById('bcuReadRows').innerHTML=html;
}

// Export stable protocol data alongside localized, human-readable metadata.
function localizeSnapshot(value, key='') {
  if(Array.isArray(value)) return value.map(v=>localizeSnapshot(v,key));
  if(value && typeof value==='object') return Object.fromEntries(Object.entries(value).map(([k,v])=>[k,localizeSnapshot(v,k)]));
  if(typeof value==='string' && ['label','note','options','status','init','group'].includes(key) && !['inputs','settings'].includes(value)) return I18n.t(value);
  return value;
}
function saveBcu(){
  if(!bcuSnapshot) return;
  const blob=new Blob([JSON.stringify({...bcuSnapshot,language:I18n.language,display:localizeSnapshot(bcuSnapshot)},null,2)],{type:'application/json'});
  const url=URL.createObjectURL(blob), a=document.createElement('a');
  a.href=url; a.download='bcu-'+bcuSnapshot.savedAt.replace(/[:.]/g,'-')+'.json';
  document.body.appendChild(a); a.click(); a.remove();
  setTimeout(()=>URL.revokeObjectURL(url),1000);
}

async function buildBcuSettings(){
  const target=document.getElementById('bcuSettingsCatalog');
  try{
    const response=await fetch('/api/bcu_settings_catalog');
    if(!response.ok) throw new Error("catalog unavailable");
    const catalog=await response.json();
    const groups=[...new Set(catalog.fields.map(f=>f.group))];
    let html='';
    for(const group of groups){
      const fields=catalog.fields.filter(f=>f.group===group);
      html+='<details><summary><span>'+esc(group)+'</span></summary>';
      for(const f of fields){
        html+='<div class="set">'+esc(f.label)+
          (f.note?'<div class="hint">'+esc(f.note)+'</div>':'')+
          "<div class=\"hint\">Options: "+esc(f.options.join(' / ')||"unidentified")+'</div></div>';
      }
      html+='</details>';
    }
    target.className='';
    target.innerHTML=html;
    bcuSettingsCatalog=catalog;
    if(bcuSnapshot) bcuSnapshot.settingsCatalog=catalog;
  }catch(e){
    target.textContent="Catalog unavailable. Reload the page to retry.";
  }
}
const ICO={
  motore:'M4 16a8 8 0 1 1 16 0M12 16l4-5',
  turbo:'M12 4a8 8 0 1 0 0 16a8 8 0 1 0 0-16M12 12c0-4 2-6 5-6M12 12c-4 0-6-2-6-5M12 12c0 4-2 6-5 6M12 12c4 0 6 2 6 5',
  temp:'M10 4a2 2 0 0 1 4 0v10a4 4 0 1 1-4 0zM12 9v7',
  inie:'M12 3c4 5 6 8 6 11a6 6 0 0 1-12 0c0-3 2-6 6-11z',
  bolt:'M13 2L4 14h7l-1 8 9-12h-7z',
  sosp:'M12 3v18M8 7l4-4 4 4M8 17l4 4 4-4M5 12h14',
  ingr:'M4 8h16M4 16h16M9 5v6M15 13v6',
  list:'M8 6h12M8 12h12M8 18h12M4 6h.01M4 12h.01M4 18h.01',
  read:'M4 5h16v14H4zM8 9h8M8 13h5',
  pag:'M6 3h9l4 4v14H6zM14 3v5h5',
  conf:'M4 6h16M4 12h16M4 18h16M8 4v4M16 10v4M11 16v4'
};
const GROUPS={
  ECU:[
    {id:'motore',label:'Engine',icon:ICO.motore,g:[
      {sig:'rpm',label:'ENGINE SPEED',scale:'×1000 rpm',unit:'rpm',min:0,max:5000,major:1000,minor:5,red:4500,div:1000,dec:0},
      {sig:'speed',label:'SPEED',scale:'km/h · mph',unit:'km/h',min:0,max:180,major:20,minor:2,inner:{k:1.609,max:110,major:20,minor:2},dec:0}],
     tiles:[{sig:'ect',l:'Coolant'},{sig:'ext_t',l:'Outside'},{calc:'boost',l:'Turbo'},{sig:'batt',l:'Battery',dec:1}]},
    {id:'turbo',label:'Turbo',icon:ICO.turbo,g:[
      {sig:'map',label:'MANIFOLD PRESSURE',scale:'bar absolute',unit:'bar',min:0,max:3,major:0.5,minor:5,red:2.5,dec:2,sub:'boost'},
      {sig:'maf',label:'AIR FLOW',scale:'kg/h',unit:'kg/h',min:0,max:700,major:100,minor:2,dec:0}],
     tiles:[{sig:'amb',l:'Ambient press.'},{sig:'wg_pos',l:'Wastegate'},{sig:'egr_pos',l:'EGR position'},{sig:'egr_mod',l:'EGR modulator'}]},
    {id:'temp',label:'Temperatures',icon:ICO.temp,g:[
      {sig:'ect',label:'COOLANT',scale:'°C',unit:'°C',min:0,max:130,major:20,minor:2,red:110,blue:40,dec:0},
      {sig:'fuel_t',label:'FUEL',scale:'°C',unit:'°C',min:0,max:100,major:20,minor:2,red:80,dec:0}],
     tiles:[{sig:'iat',l:'Intake air'},{sig:'ect_v',l:'Coolant sensor'},{sig:'fuel_v',l:'Fuel sensor'},{sig:'iat_v',l:'Air sensor'}]},
    {id:'inie',label:'Injection',icon:ICO.inie,g:[
      {sig:'inj',label:'INJECTED QUANTITY',scale:'mg/stroke',unit:'mg',min:0,max:60,major:10,minor:2,dec:1},
      {sig:'ped_pct',label:'PEDAL',scale:'%',unit:'%',min:0,max:100,major:20,minor:2,dec:0}],
     tiles:[{sig:'smoke',l:'Smoke limit'},{sig:'torque',l:'Torque limit'},{calc:'bal',l:'Cyl. balance 1–5'},{sig:'ped_sup',l:'Pedal supply'}]},
    {id:'all',label:'All',icon:ICO.list}
  ],
  SLABS:[
    {id:'sosp',label:'Suspension',icon:ICO.sosp,g:[
      {sig:'sl_h_l',label:'REAR LEFT HEIGHT',scale:'raw · normal 135–165',unit:'',min:0,max:250,major:50,minor:5,red:230,redLo:20,dec:0},
      {sig:'sl_h_r',label:'REAR RIGHT HEIGHT',scale:'raw · normal 135–165',unit:'',min:0,max:250,major:50,minor:5,red:230,redLo:20,dec:0}],
     tiles:[{sig:'sl_batt',l:'Battery',dec:1},{sig:'sl_door',l:'Doors'},{sig:'sl_low',l:'Low range'},{sig:'sl_cdl',l:'Diff. lock'}]},
    {id:'ingr',label:'Inputs',icon:ICO.ingr,lights:['sl_door','sl_rev','sl_neutral','sl_cdl','sl_low','sl_brake']},
    {id:'elet',label:'Electrical',icon:ICO.bolt,g:[
      {sig:'sl_batt',label:'BATTERY',scale:'V',unit:'V',min:8,max:16,major:1,minor:5,red:15,redLo:11,dec:1},
      {sig:'sl_supply',label:'SUPPLY',scale:'V control unit',unit:'V',min:8,max:16,major:1,minor:5,red:15,redLo:11,dec:1}],
     tiles:[{sig:'sl_h_l',l:'Left height'},{sig:'sl_h_r',l:'Right height'},{sig:'sl_door',l:'Doors'},{sig:'sl_neutral',l:'Neutral'}]},
    {id:'all',label:'All',icon:ICO.list}
  ],
  BCU:[
    {id:'bread',label:'Readings',icon:ICO.read},
    {id:'bpages',label:'Pages 08',icon:ICO.pag},
    {id:'bcat',label:'Settings',icon:ICO.conf}
  ]
};
const ACT_GROUPS=[
  {h:'Supply and warning lamps',i:[0,1,5,6]},
  {h:'Climate and starting',i:[2,3,4]},
  {h:'Air and turbo',i:[7,8]},
  {h:'Injectors',i:[9,10,11,12,13]}
];

let SIGIDX={};
let curGroup=null, groupsKey='', gaugeKey='';
const maxSeen={};

function show(id,on){ const e=document.getElementById(id); if(e) e.style.display=on?'':'none'; }
function svgIco(d){ return '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+d+'"/></svg>'; }
function sigVal(st,id){
  for(const i of SIGIDX[id]||[]) if(st.v && st.v[i]!==null && st.v[i]!==undefined) return [i,st.v[i]];
  return null;
}
function num(st,id){ const r=sigVal(st,id); return r?r[1]:null; }

function gaugeAng(c,v){ const x=Math.max(c.min,Math.min(c.max,v)); return 150+240*(x-c.min)/(c.max-c.min); }
function gaugeSvg(c,gid){
  const C=100,R=88, P=(a,r)=>{const t=a*Math.PI/180;return (C+r*Math.cos(t)).toFixed(1)+' '+(C+r*Math.sin(t)).toFixed(1);};
  const arc=(v0,v1,r)=>{ if(v1<=v0) return ''; const a0=gaugeAng(c,v0),a1=gaugeAng(c,v1);
    return '<path d="M'+P(a0,r)+' A'+r+' '+r+' 0 '+(a1-a0>180?1:0)+' 1 '+P(a1,r)+'" fill="none" stroke-width="4" stroke="'; };
  let s='<svg viewBox="0 0 200 200" role="img" aria-label="'+esc(c.label)+'">'+
    '<circle cx="100" cy="100" r="98" fill="#2b2d30"/><circle cx="100" cy="100" r="94" fill="#050505" stroke="#46494d" stroke-width="1.5"/>';
  if(c.red!=null) s+=arc(c.red,c.max,R)+'#e0322b"/>';
  if(c.redLo!=null) s+=arc(c.min,c.redLo,R)+'#e0322b"/>';
  if(c.blue!=null) s+=arc(c.min,c.blue,R)+'#3d7be0"/>';
  const step=c.major/c.minor; let ticks='',big='',nums='';
  for(let i=0;c.min+i*step<=c.max+1e-9;i++){
    const v=c.min+i*step, a=gaugeAng(c,v), M=i%c.minor===0;
    const seg='M'+P(a,M?R*.70:R*.76)+' L'+P(a,R*.82)+' ';
    if(M){ big+=seg; const hot=(c.red!=null&&v>=c.red)||(c.redLo!=null&&v<=c.redLo);
      const q=P(a,R*.57).split(' ');
      nums+='<text x="'+q[0]+'" y="'+(+q[1]+4.5).toFixed(1)+'" fill="'+(hot?'#ff5b50':'#f4f1ea')+'">'+(Math.round(v/(c.div||1)*10)/10)+'</text>'; }
    else ticks+=seg;
  }
  s+='<path d="'+ticks+'" fill="none" stroke="#bfbfba" stroke-width="1.3"/><path d="'+big+'" fill="none" stroke="#f4f1ea" stroke-width="3"/>';
  s+='<g font-size="13" font-weight="600" text-anchor="middle" font-family="system-ui,sans-serif">'+nums+'</g>';
  if(c.inner){
    const k=c.inner.k, st2=c.inner.major/c.inner.minor; let it='',iv='';
    for(let i=0;i*st2<=c.inner.max+1e-9;i++){ const w=i*st2; if(w*k>c.max) break;
      const a=gaugeAng(c,w*k), M=i%c.inner.minor===0;
      it+='M'+P(a,R*.38)+' L'+P(a,M?R*.45:R*.42)+' ';
      if(M&&w>0){ const q=P(a,R*.29).split(' '); iv+='<text x="'+q[0]+'" y="'+(+q[1]+2.6).toFixed(1)+'">'+w+'</text>'; } }
    s+='<path d="'+it+'" fill="none" stroke="#55d36a" stroke-width="1.2"/><g font-size="7.5" fill="#55d36a" text-anchor="middle" font-family="system-ui,sans-serif">'+iv+'</g>';
  }
  const cap=(c.scale||'').split(' · ');
  s+=c.inner
    ? '<text x="100" y="'+(C-R*.12).toFixed(1)+'" font-size="7.5" font-style="italic" fill="#d8d6cf" text-anchor="middle" font-family="system-ui,sans-serif">'+esc(cap[0])+'<tspan fill="#55d36a"> '+esc(cap[1]||'')+'</tspan></text>'
    : '<text x="100" y="'+(C-R*.30).toFixed(1)+'" font-size="9" font-style="italic" fill="#d8d6cf" text-anchor="middle" font-family="system-ui,sans-serif">'+esc(c.scale||'')+'</text>';
  s+='<g id="'+gid+'n" style="transform-origin:100px 100px;transform:rotate('+gaugeAng(c,c.min)+'deg);transition:transform .3s ease-out">'+
     '<path d="M'+(C+R*.80)+' 100 L100 97.6 L'+(C-R*.14)+' 100 L100 102.4 Z" fill="#f4f1ea"/></g>';
  s+='<circle cx="100" cy="100" r="9" fill="#0b0b0b" stroke="#2e3033" stroke-width="2"/>';
  s+='<rect x="66" y="114" width="68" height="34" rx="4" fill="#9fc785" stroke="#2b2d30" stroke-width="2"/>'+
     '<text id="'+gid+'v" x="100" y="136" font-size="19" fill="#13240f" text-anchor="middle" font-family="ui-monospace,monospace">--</text>'+
     '<text x="100" y="145" font-size="7.5" fill="#13240f" fill-opacity=".8" text-anchor="middle" font-family="system-ui,sans-serif">'+esc(c.unit)+'</text>';
  s+='<text x="100" y="166" font-size="11" font-weight="700" letter-spacing=".6" fill="#f4f1ea" text-anchor="middle" font-family="system-ui,sans-serif">'+esc(c.label)+'</text>'+
     '<text id="'+gid+'s" x="100" y="179" font-size="9" fill="#9b9ea2" text-anchor="middle" font-family="system-ui,sans-serif"></text>';
  return s+'</svg>';
}
function boost(st){ const m=num(st,'map'), a=num(st,'amb'); return m===null||a===null?null:m-a; }
function gaugeSet(gid,c,st){
  const v=num(st,c.sig), n=document.getElementById(gid+'n'), t=document.getElementById(gid+'v'), s=document.getElementById(gid+'s');
  if(n) n.style.transform='rotate('+gaugeAng(c,v===null?c.min:v).toFixed(1)+'deg)';
  if(t) t.textContent=v===null?'--':v.toFixed(c.dec);
  if(v!==null) maxSeen[c.sig]=Math.max(maxSeen[c.sig]??v,v);
  let sub='';
  if(c.sub==='boost'){ const b=boost(st); sub=b===null?'':'boost '+b.toFixed(2)+' bar'; }
  else if(maxSeen[c.sig]!==undefined) sub='max '+maxSeen[c.sig].toFixed(c.dec);
  if(s) s.textContent=sub;
}
function tileHtml(t,st){
  let txt=null, cand=false;
  if(t.calc==='boost'){ const b=boost(st); if(b!==null) txt=b.toFixed(2)+'<span class="u">bar</span>'; }
  else if(t.calc==='bal'){
    const vals=[1,2,3,4,5].map(k=>num(st,'bal'+k));
    if(vals.some(x=>x!==null)) txt=vals.map(x=>x===null?'–':(x>0?'+':'')+x.toFixed(0)).join(' ');
  } else {
    const r=sigVal(st,t.sig);
    if(r){ const s=SIG[r[0]]; txt=fmt(t.dec!=null&&!s.bit?{...s,dec:t.dec}:s,r[1]); cand=s.cand; }
    else { const i=(SIGIDX[t.sig]||[])[0]; cand=i!==undefined && SIG[i].cand; }
  }
  return '<div class="c tile'+(cand?' cand':'')+'"><div class="l">'+t.l+'</div><div class="v'+(txt===null?' na':'')+'">'+(txt===null?'n/a':txt)+'</div></div>';
}
function lightHtml(id,st){
  const r=sigVal(st,id), i=(SIGIDX[id]||[])[0];
  if(i===undefined) return '';
  const on=!!(r && SIG[r[0]].bit && r[1]);
  return '<div class="c light"><span class="dot'+(on?' on':'')+'"></span><div><div class="l">'+SIG[i].label+
    '</div><div class="v'+(r?'':' na')+'">'+(r?fmt(SIG[r[0]],r[1]):'n/a')+'</div></div></div>';
}
function groupsFor(st){ return st.state==='CONNECTED' ? (GROUPS[st.mod]||[]) : []; }
function renderGroups(st){
  const list=groupsFor(st), key=list.length?st.mod:'';
  if(key===groupsKey) return;
  groupsKey=key; gaugeKey='';
  curGroup=list.length?list[0].id:null;
  for(const k in maxSeen) delete maxSeen[k];
  document.getElementById('groups').innerHTML=list.map(g=>
    '<button class="gtab'+(g.id===curGroup?' sel':'')+'" id="gt-'+g.id+'" onclick="selectGroup(\''+g.id+'\')">'+svgIco(g.icon)+'<span>'+g.label+'</span></button>').join('');
}
function selectGroup(id){
  const prev=document.getElementById('gt-'+curGroup); if(prev) prev.classList.toggle('sel',false);
  curGroup=id;
  const cur=document.getElementById('gt-'+id); if(cur) cur.classList.toggle('sel',true);
  selectTab('inst');
  if(lastSt) renderInst(lastSt);
  I18n.localize();
}
function renderInst(st){
  const g=groupsFor(st).find(x=>x.id===curGroup);
  const kind=!g ? '' : st.mod==='BCU' ? 'bcu' : g.id==='all' ? 'all' : g.lights ? 'lights' : 'gauges';
  show('instEmpty',!g); show('gview',kind==='gauges'); show('lview',kind==='lights');
  show('allGroups',kind==='all'); show('mainBcu',kind==='bcu');
  if(kind==='bcu'){ show('bcuGread',g.id==='bread'); show('bcuGpages',g.id==='bpages'); show('bcuGcat',g.id==='bcat'); }
  if(kind==='gauges'){
    const key=st.mod+'/'+g.id;
    if(key!==gaugeKey){ gaugeKey=key; g.g.forEach((c,i)=>{ document.getElementById('g'+(i+1)).innerHTML=gaugeSvg(c,'g'+(i+1)); }); }
    g.g.forEach((c,i)=>gaugeSet('g'+(i+1),c,st));
    document.getElementById('tiles').innerHTML=g.tiles.map(t=>tileHtml(t,st)).join('');
  }
  if(kind==='lights') document.getElementById('lview').innerHTML=g.lights.map(id=>lightHtml(id,st)).join('');
}

function popcount(hex){ let n=0; for(let b=0;b+1<hex.length;b+=2){ let x=parseInt(hex.substr(b,2),16)||0; while(x){ n+=x&1; x>>=1; } } return n; }
function faultCount(st){
  if(st.state!=='CONNECTED') return 0;
  if(st.mod==='ECU' && st.faultAge!==null && st.faults) return popcount(st.faults);
  if(st.mod==='SLABS' && st.slFaultAge!==null && st.slLogged){
    let h='';
    for(let b=0;b+1<st.slLogged.length;b+=2)
      h+=((parseInt(st.slLogged.substr(b,2),16)||0)|(parseInt((st.slCurrent||'').substr(b,2),16)||0)).toString(16).padStart(2,'0');
    return popcount(h);
  }
  return 0;
}
function renderFaultLamp(st){
  const n=faultCount(st), b=document.getElementById('faultBadge');
  document.getElementById('tabFaults').classList.toggle('warn',n>0);
  b.textContent=n; b.style.display=n>0?'':'none';
}

function cardFor(i, into){
  const s = SIG[i];
  const c = document.createElement('div');
  c.className = 'c' + (s.cand ? ' cand' : '');
  c.innerHTML = '<div class="l">' + s.label + '</div><div class="v na">n/a</div>';
  into.appendChild(c);
  (cells[i] = cells[i] || []).push(c.querySelector('.v'));
}

async function build(){
  SIG = await (await fetch('/api/signals')).json();
  SIGIDX = {};
  for(let i=0;i<SIG.length;i++){ cells[i]=[]; (SIGIDX[SIG[i].id]=SIGIDX[SIG[i].id]||[]).push(i); }
  const root = document.getElementById('allGroups'), groups={}, seen={};
  SIG.forEach((s,i)=>{
    if(seen[s.id]!==undefined){ cells[i].push(...cells[seen[s.id]].slice(-1)); return; }
    seen[s.id]=i;
    if(!groups[s.group]){
      const sec=document.createElement('section');
      sec.innerHTML='<h2>'+s.group+'</h2><div class="grid"></div>';
      root.appendChild(sec); groups[s.group]=sec.querySelector('.grid');
    }
    cardFor(i,groups[s.group]);
  });
}

function fmt(s,v){
  if(v===null) return null;
  if(s.bit){ const t=BIT_TEXT[s.id]; return t?t[v?1:0]:String(v); }
  return v.toFixed(s.dec)+(s.unit?'<span class="u">'+s.unit+'</span>':'');
}

function renderCanonical(st){
  lastSt=st;
  const el=document.getElementById('state');
  const names={CONNECTED:"Connected",CLOSING:"Closing...",CONNECTING:"Connecting...",WAITING:"Waiting",STOPPED:"Stop",SNIFFING:"Listening"};
  curMod=st.mod;
  el.textContent=(names[st.state]||st.state)+(st.state==='STOPPED'||st.state==='SNIFFING'?'':' · '+st.mod);
  el.className='pill '+st.state;
  document.getElementById('devBanner').style.display = st.dev ? '' : 'none';
  document.getElementById('devPill').style.display = st.dev ? '' : 'none';
  fwSync(st);
  const dchk=document.getElementById('devChk');
  if(dchk && dchk.checked!==!!st.dev && Date.now()-devChangedAt>2000) dchk.checked=!!st.dev;
  const live=st.state!=='STOPPED' && st.state!=='SNIFFING';
  document.getElementById('connStop').style.display = live ? '' : 'none';
  if(prevState && prevState!=='STOPPED' && st.state==='STOPPED') selectTab('conn');
  if(st.state==='CONNECTED' && prevState!=='CONNECTED' && curPage==='conn') selectTab('inst');
  prevState=st.state;
  renderGroups(st);
  renderHome(st);
  renderSecAsk(st);
  renderBcu(st);
  const cb=document.getElementById('clearBtn');
  cb.textContent = st.mod==='BCU' ? "BCU fault clearing unavailable" : "Clear faults "+st.mod;
  cb.disabled = st.mod==='BCU' || !st.dev || st.state!=='CONNECTED';

  document.getElementById('bcuBox').innerHTML = st.bcuInit ? kv("Last attempt", st.bcuInit) +
    kv("Expected", '55 E5 8F BF') + (st.bcuId ? kv('1A 80', '<code>'+esc(st.bcuId)+'</code>') : '') :
    '<span class="hint">No attempts yet.</span>';
  document.getElementById('msg').textContent=st.msg;
  sniffing=(st.state==='SNIFFING');
  document.getElementById('sniffBtn').textContent=sniffing?"Stop listening":"Start listening";

  const filled=new Set();
  st.v.forEach((v,i)=>{
    const t=fmt(SIG[i],v);
    (cells[i]||[]).forEach(c=>{
      if(t!==null && !filled.has(c)){ c.innerHTML=t; c.className='v'; filled.add(c); }
    });
  });
  cells.flat().forEach(c=>{ if(!filled.has(c)){ c.textContent='n/a'; c.className='v na'; } });

  document.getElementById('sessBox').innerHTML =
    kv("Status", names[st.state]||st.state) + kv("Control unit", st.mod) + kv("Key bytes", st.kw) +
    kv('SecurityAccess', st.mod==='SLABS'?"not required":
      st.mod==='BCU'?(st.bcuKeygen?(st.sec?"confirmed":(st.secFail?"failed":"optional, not run")):"unavailable (read-only)"):
      (st.sec?"unlocked":"unauthenticated")) +
    kv("Valid responses", st.ok) + kv("Errors", st.err) + kv("Uptime", st.up+' s');

  const immo = st.immob===null ? "unknown" : (st.immob===3 ? "not immobilised" : "immobilised ("+st.immob+')');
  const idBox=document.getElementById('idBox');
  let idHtml='';
  if(st.mod==='ECU' && (st.vin||st.part))
    idHtml = kv("VIN", st.vin||'-') + kv("Build date", st.build||'-') +
             kv('Software', st.sw||'-') + kv("ECU part number", st.part||'-') +
             kv("Immobiliser", immo);
  if(st.mod==='BCU' && st.kw!=='00 00') idHtml += kv("BCU key bytes", st.kw);
  if(st.mod==='SLABS' && st.slId)
    idHtml += kv('SLABS 1A 8A', '<code>'+esc(st.slId)+'</code>');
  idBox.innerHTML = idHtml || "<span class=\"hint\">Identification unavailable.</span>";

  renderBcuActions(st);
  document.getElementById('actLocked').style.display   = st.dev ? 'none' : 'block';
  document.getElementById('actUnlocked').style.display = st.dev ? 'block' : 'none';

  renderFaults(st);
  renderFaultLamp(st);
  renderInst(st);
  renderImuCanonical(st);
}
function kv(k,v){ return '<div class="kv"><span class="l">'+k+'</span><span class="val">'+v+'</span></div>'; }

const TILT_LIM=45;
const sgnDeg=v=>{ const r=Math.round(v)||0; return (r>0?'+':'')+r+'°'; };
let imuStyleCur='car';
try{ imuStyleCur=localStorage.getItem('imuStyle')||'car'; }catch(e){}
function applyImuStyle(){
  const car=imuStyleCur==='car';
  const cw=document.getElementById('imuCarsWrap'), bw=document.getElementById('imuBubbleWrap');
  if(cw) cw.style.display=car?'block':'none';
  if(bw) bw.style.display=car?'none':'block';
  const sc=document.getElementById('styCar'), sb=document.getElementById('styBub');
  if(sc) sc.classList.toggle('sel',car);
  if(sb) sb.classList.toggle('sel',!car);
}
function imuStyle(s){ imuStyleCur=s; try{localStorage.setItem('imuStyle',s);}catch(e){} applyImuStyle(); }
function gP(cx,cy,r,v){const a=v*Math.PI/180;return [cx+r*Math.sin(a),cy-r*Math.cos(a)];}
function gArc(cx,cy,r,v1,v2){const a=gP(cx,cy,r,v1),b=gP(cx,cy,r,v2);return 'M'+a[0].toFixed(1)+' '+a[1].toFixed(1)+' A'+r+' '+r+' 0 0 1 '+b[0].toFixed(1)+' '+b[1].toFixed(1);}
function buildGauge(gid,limit){
  const el=document.getElementById(gid); if(!el) return;
  const cx=110,cy=138,R=96,VMAX=65,g=limit*0.6; let s='';
  const zone=(a,b,c)=>'<path d="'+gArc(cx,cy,R,a,b)+'" fill="none" stroke="'+c+'" stroke-width="7"/>';
  s+=zone(-g,g,'#55d36a')+zone(g,limit,'#ffa31a')+zone(-limit,-g,'#ffa31a')+zone(limit,VMAX,'#e0322b')+zone(-VMAX,-limit,'#e0322b');
  const lab=[0,20,-20,60,-60,limit,-limit];
  for(let v=-VMAX;v<=VMAX;v+=5){const lim=Math.abs(v)===limit, maj=lab.includes(v);
    const p1=gP(cx,cy,R-4,v),p2=gP(cx,cy,R-(lim?17:maj?14:9),v);
    s+='<line x1="'+p1[0].toFixed(1)+'" y1="'+p1[1].toFixed(1)+'" x2="'+p2[0].toFixed(1)+'" y2="'+p2[1].toFixed(1)+'" stroke="'+(lim?'#e0322b':'#f4f1ea')+'" stroke-opacity="'+(maj?1:.55)+'" stroke-width="'+(lim?3:maj?2:1)+'"/>';
    if(maj){const lp=gP(cx,cy,R-(lim?24:21),v);s+='<text x="'+lp[0].toFixed(1)+'" y="'+(lp[1]+3).toFixed(1)+'" text-anchor="middle" font-size="9" font-weight="'+(lim?700:500)+'" fill="'+(lim?'#ff5b50':'#f4f1ea')+'">'+Math.abs(v)+'</text>';}}
  el.innerHTML=s;
}
buildGauge('gaugeSide',TILT_LIM); buildGauge('gaugeRear',TILT_LIM);
function renderImuCanonical(st){
  const im=st.imu||{on:false,pref:false};
  const detected=!!(im.on && im.ok);
  document.getElementById('tabImu').style.display = detected ? '' : 'none';
  if(!detected && curPage==='imu') selectTab(lastSt && lastSt.state==='CONNECTED' ? 'inst' : 'conn');
  document.getElementById('imuOff').style.display = im.on ? 'none' : 'block';
  document.getElementById('imuOnCtl').style.display  = im.on ? 'block' : 'none';
  if(!im.on) return;
  const warn=document.getElementById('imuWarn');
  warn.style.display = im.ok ? 'none' : 'block';
  document.getElementById('imuOnTx').textContent = im.ok ? "Sensor active: the Attitude tab is available." : "IMU enabled but the sensor does not respond.";
  if(!im.ok) return;
  const set=(id,txt)=>document.getElementById(id).textContent=txt;
  set('imuPitch', im.pitch.toFixed(1)+'°');
  set('imuRoll',  im.roll.toFixed(1)+'°');
  set('imuYaw',   im.yaw.toFixed(1)+' °/s');
  set('imuAx',    im.ax.toFixed(2)+' g');
  set('imuAy',    im.ay.toFixed(2)+' g');
  set('imuAz',    im.az.toFixed(2)+' g');
  const maxA=50, travel=76;
  let dx=Math.max(-1,Math.min(1,-im.roll/maxA))*travel;
  let dy=Math.max(-1,Math.min(1,-im.pitch/maxA))*travel;
  const m=Math.hypot(dx,dy); if(m>travel){dx*=travel/m; dy*=travel/m;}
  document.getElementById('imuBubbleG').setAttribute('transform','translate('+dx.toFixed(1)+','+dy.toFixed(1)+')');
  const sev=Math.max(Math.abs(im.roll), Math.abs(im.pitch))/TILT_LIM;
  document.getElementById('imuBubble').setAttribute('fill', sev<0.6?'url(#bubG)':sev<1?'url(#bubA)':'url(#bubR)');
  const tilt=Math.hypot(im.pitch,im.roll);
  document.getElementById('imuLvlRead').textContent="total tilt "+tilt.toFixed(1)+'°'+(sev>=0.9?" — near the limit":'');
  const cls=s=> 'lcd'+(s<0.6?'':s<1?' amber':' red');
  document.getElementById('carSideG').setAttribute('transform','rotate('+(-im.pitch).toFixed(1)+' 110 139)');
  document.getElementById('carRearG').setAttribute('transform','rotate('+(im.roll).toFixed(1)+' 110 141)');
  const p2=document.getElementById('imuPitch2'), r2=document.getElementById('imuRoll2');
  p2.textContent=sgnDeg(im.pitch); p2.className=cls(Math.abs(im.pitch)/TILT_LIM);
  r2.textContent=sgnDeg(im.roll); r2.className=cls(Math.abs(im.roll)/TILT_LIM);
  document.getElementById('needleSide').setAttribute('transform','rotate('+Math.max(-60,Math.min(60,im.pitch)).toFixed(1)+' 110 138)');
  document.getElementById('needleRear').setAttribute('transform','rotate('+Math.max(-60,Math.min(60,im.roll)).toFixed(1)+' 110 138)');
  const q=document.getElementById('imuQ');
  if(q){ const good=(im.q==null?1:im.q)>=0.6; q.textContent=good?"Stable estimate — accelerometer active":"Dynamic estimate — gyroscope dominant (possible drift)"; q.style.color=good?'#6fd47a':'#ffa31a'; }
  if(im.maxp!=null) document.getElementById('imuMaxP').textContent=im.maxp.toFixed(0)+'°';
  if(im.maxr!=null) document.getElementById('imuMaxR').textContent=im.maxr.toFixed(0)+'°';
  applyImuStyle();
}
async function imuToggle(on){
  const msg = on ? "Enable IMU? The board will restart and the serial console will be disabled."
                 : "Disable IMU? The board will restart and the serial console will be restored.";
  if(!td5Confirm(msg)) return;
  try{ await fetch('/api/imu?en='+(on?1:0),{method:'POST'}); }catch(e){}
  td5Alert("Restarting. Reconnect to D2LENS in a few seconds.");
}
async function imuZero(){
  try{ await fetch('/api/imu_zero',{method:'POST'}); }catch(e){}
}
async function imuMaxReset(){ try{ await fetch('/api/imu_maxreset',{method:'POST'}); }catch(e){} }
let fwBusy=false, fwOk=false;
function fwSync(st){
  const dev=!!(st && st.dev), f=document.getElementById('fwFile');
  f.disabled=fwBusy || !dev;
  document.getElementById('fwBtn').disabled=fwBusy || !dev || !fwOk || !f.files.length;
  document.getElementById('fwLock').style.display=dev ? 'none' : '';
}
function fwMsg(text,bad){
  const e=document.getElementById('fwStatus');
  e.textContent=I18n.t(text);
  e.className='hint'+(bad?' badTx':'');
}
async function fwPick(){
  fwMsg('');
  const f=document.getElementById('fwFile');
  fwOk=false;
  if(f.files.length){
    const head=new Uint8Array(await f.files[0].slice(0,1).arrayBuffer());
    fwOk=head[0]===0xE9;
    if(!fwOk){ fwMsg("The selected file is not an ESP32 firmware image.",true); f.value=''; }
  }
  fwSync(lastSt);
}
function fwFail(text){
  fwBusy=false;
  document.getElementById('fwProg').style.display='none';
  fwMsg(text,true);
  fwSync(lastSt);
}
function fwSend(){
  const f=document.getElementById('fwFile').files[0];
  if(!f || !fwOk || fwBusy) return;
  if(!td5Confirm("Upload "+f.name+" ("+Math.round(f.size/1024)+" kB)? The K-line session is closed and the board restarts.")) return;
  fwBusy=true; fwSync(lastSt);
  const prog=document.getElementById('fwProg');
  prog.value=0; prog.style.display='';
  fwMsg("Sending firmware...");
  const fd=new FormData();
  fd.append('firmware', f, f.name);
  const x=new XMLHttpRequest();
  x.open('POST','/api/update');
  x.upload.onprogress=e=>{ if(e.lengthComputable) prog.value=Math.round(e.loaded*100/e.total); };
  x.onload=()=>{
    let r={};
    try{ r=JSON.parse(x.responseText); }catch(e){}
    if(x.status===200 && r.ok){
      prog.value=100;
      fwMsg("Firmware written; the board is restarting. The page reloads in 15 seconds (reconnect to D2LENS if needed).");
      setTimeout(()=>location.reload(),15000);
    } else if(r.error==='dev') fwFail("Update rejected: developer mode is required.");
    else fwFail("Update rejected ("+(r.error||'HTTP '+x.status)+"). The current firmware is kept.");
  };
  x.onerror=()=>fwFail("Connection lost while sending. If the board does not restart, the current firmware is kept.");
  x.send(fd);
}
function faultBits(hex, map, unknown){
  const list=[];
  for(let b=0;b<hex.length/2;b++){
    const byte=parseInt(hex.substr(b*2,2),16);
    for(let bit=0;bit<8;bit++)
      if(byte&(1<<bit)) list.push(map[b+'.'+bit]||(unknown+' (byte '+b+', bit '+bit+')'));
  }
  return list;
}
function faultList(list, none){
  return list.length ? '<ul class="flist">'+list.map(x=>'<li>'+x+'</li>').join('')+'</ul>' : '<div class="none">'+none+'</div>';
}
function hexSpaced(hex){ return hex.match(/../g).join(' '); }


function renderSlabsFaults(st){
  if(st.slFaultAge===null) return;
  const unk="fault not yet decoded";
  document.getElementById('slFaultBox').innerHTML =
    "<div class=\"l\">Read "+st.slFaultAge+" s ago</div>" +
    "<h3 style=\"margin-top:10px\">Currently present</h3>" + faultList(faultBits(st.slCurrent,SLABS_FAULTS,unk),"None.") +
    "<h3 style=\"margin-top:12px\">Stored</h3>" + faultList(faultBits(st.slLogged,SLABS_FAULTS,unk),"None.") +
    '<code class="raw" style="display:block">21 11: '+hexSpaced(st.slLogged)+
    '<br>21 47: '+hexSpaced(st.slCurrent)+'</code>';
}


function renderFaults(st){
  renderSlabsFaults(st);
  if(st.bcuFaultAge!==null)
    document.getElementById('bcuFaultBox').innerHTML = "<div class=\"l\">Read "+st.bcuFaultAge+" s ago (18 00 FF 00)</div>"+
      '<code class="raw" style="display:block">'+esc(st.bcuFaults||'—')+'</code>';
  else document.getElementById('bcuFaultBox').innerHTML="<span class=\"hint\">No BCU fault readings in this session.</span>";
  if(st.faultAge===null) return;
  const hex=st.faults, list=[];
  for(let b=0;b<hex.length/2;b++){
    const byte=parseInt(hex.substr(b*2,2),16);
    for(let bit=0;bit<8;bit++)
      if(byte&(1<<bit)) list.push(FAULTS[b+'.'+bit]||("undescribed fault (byte "+b+', bit '+bit+')'));
  }
  document.getElementById('faultBox').innerHTML =
    "<div class=\"l\">Read "+st.faultAge+" s ago</div>" +
    faultList(list,"No stored faults.");
}

async function cmd(c){ try{ await fetch('/api/cmd?c='+c,{method:'POST'}); }catch(e){} }
function toggleSniff(){ cmd(sniffing?'sniff_off':'sniff_on'); }

let devChangedAt=0;               
async function setDev(on){
  
  if(on && !td5Confirm('Enable developer mode?\n\nEnables actuators, fault clearing, '+
     "BCU SecurityAccess and writes. It stays active until disabled or the board restarts.")){
    document.getElementById('devChk').checked=false;
    return;
  }
  devChangedAt=Date.now();
  try{ await fetch('/api/dev?en='+(on?'1':'0'),{method:'POST'}); }catch(e){}
}
async function buildActuators(){
  const list=await (await fetch('/api/actuators')).json();
  const g=document.getElementById('actGrid');
  g.innerHTML=''; ecuActionButtons=[];
  const byI={}; list.forEach(a=>byI[a.i]=a);
  const used=new Set();
  const groups=ACT_GROUPS.map(gr=>({h:gr.h,items:gr.i.filter(i=>byI[i]).map(i=>{used.add(i);return byI[i];})}));
  groups.push({h:'Other',items:list.filter(a=>!used.has(a.i))});
  groups.filter(gr=>gr.items.length).forEach(gr=>{
    const h=document.createElement('div'); h.className='actHead'; h.textContent=gr.h; g.appendChild(h);
    gr.items.forEach(a=>{
      const b=document.createElement('button');
      b.textContent=a.label;
      b.onclick=()=>doAct(a.i, "Command \""+a.label+"\": acts on the vehicle. Continue?");
      g.appendChild(b); ecuActionButtons.push(b);
    });
  });
  const bcuList=await (await fetch('/api/bcu_actuators')).json();
  const bg=document.getElementById('bcuActGrid'); bg.innerHTML=''; bcuActionButtons=[];
  bcuList.forEach(a=>{
    const b=document.createElement('button');
    b.textContent=a.label;
    const sub=document.createElement('small');
    sub.textContent="candidate"+(a.duplicate?" · shared command":'');
    b.appendChild(sub);
    b.title=a.group+' | '+a.frame;
    b.disabled=true;
    b.onclick=()=>doBcuAct(a.i,a.label,a.duplicate);
    bg.appendChild(b); bcuActionButtons.push(b); bcuActionNames[a.i]=a.label;
  });
  if(latestBcuState) renderBcuActions(latestBcuState);
}
function renderBcuActions(st){
  latestBcuState=st;
  document.getElementById('actGrid').style.display=st.mod==='ECU'?'':'none';
  document.getElementById('bcuActPanel').style.display=st.mod==='BCU'?'':'none';
  ecuActionButtons.forEach(b=>b.disabled=!(st.mod==='ECU' && st.state==='CONNECTED' && st.dev));
  const ready=st.mod==='BCU' && st.state==='CONNECTED' && st.sec && st.dev && !st.bcuBusy && !bcuActionSending;
  bcuActionButtons.forEach(b=>b.disabled=!ready);
  const result=document.getElementById('bcuActResult');
  result.textContent=st.bcuLastAction>=0 ?
    (bcuActionNames[st.bcuLastAction]||("Action "+(st.bcuLastAction+1)))+' — '+
    st.bcuActionStatus+" | response: "+(st.bcuActionReply||"none") : "No actions sent in this session.";
}
async function doBcuAct(i,label,duplicate){
  const st=latestBcuState;
  if(!st || st.mod!=='BCU' || st.state!=='CONNECTED' || !st.sec || !st.dev || st.bcuBusy || bcuActionSending) return;
  if(!td5Confirm("BCU command \""+label+"\" (candidate name). "+
    (duplicate?"Shares a frame with another function. ":'')+"Acts on the vehicle. Continue?")) return;
  bcuActionSending=true; renderBcuActions(st);
  try{
    const response=await fetch('/api/bcu_act',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'i='+i});
    if(!response.ok) td5Alert("Command not accepted. Check connection and permissions.");
    else st.bcuBusy=true;
  }catch(e){ td5Alert("Transmission outcome unknown: check the log before retrying."); }
  finally{ bcuActionSending=false; renderBcuActions(latestBcuState); }
}
async function doAct(i,question){
  if(!td5Confirm(question)) return;
  try{ await fetch('/api/act?i='+i,{method:'POST'}); }catch(e){}
}
function selectTab(p){
  curPage=p;
  document.querySelectorAll('.tab').forEach(t=>t.classList.toggle('sel',t.dataset.p===p));
  document.querySelectorAll('.page').forEach(x=>x.classList.toggle('sel',x.id===p));
  const app=document.getElementById('app'); if(app) app.setAttribute('data-page',p);
  window.scrollTo(0,0);
}
document.getElementById('tabs').addEventListener('click',e=>{
  const b=e.target.closest('.tab'); if(b) selectTab(b.dataset.p);
});

let secRetrySent=null;         
function renderSecAsk(st){
  const show=st.state==='CONNECTED' && !!st.secFail && st.mod==='ECU';   // BCU: full-access bar
  document.getElementById('secAsk').style.display = show ? '' : 'none';
  if(!show){ secRetrySent=null; return; }
  document.getElementById('secAskWhy').textContent = st.secFail;
  
  const b=document.getElementById('secAskBtn');
  b.disabled = secRetrySent===st.secFailN;
  b.textContent = b.disabled ? "Attempt in progress…" : "Retry";
}
// Full BCU access = SecurityAccess. Optional: reads work without it. With developer
// mode off it asks for confirmation, enables it, then unlocks.
let fullAccessSent=false, fullAccessN=null;
async function fullAccess(){
  const st=lastSt;
  if(!st || st.mod!=='BCU' || st.state!=='CONNECTED' || st.sec || st.bcuBusy || fullAccessSent) return;
  if(!st.dev){
    if(!td5Confirm("Enable full BCU access?\n\nThis enables developer mode (actuators, fault clearing, writes) and runs SecurityAccess. Developer mode stays active until disabled or the board restarts.")) return;
    devChangedAt=Date.now();
    document.getElementById('devChk').checked=true;
    try{ await fetch('/api/dev?en=1',{method:'POST'}); }catch(e){}
  }
  fullAccessSent=true; fullAccessN=st.secFailN;
  renderFullAccess(st);
  await cmd('bcu_sec');
  // If the board rejects the request nothing changes: re-enable the button
  setTimeout(()=>{ fullAccessSent=false; if(lastSt) renderFullAccess(lastSt); },4000);
}
function renderFullAccess(st){
  const conn=st.mod==='BCU' && st.state==='CONNECTED';
  if(fullAccessSent && (!conn || st.sec || st.bcuBusy || st.secFailN!==fullAccessN)) fullAccessSent=false;
  const show=conn && st.bcuKeygen && !st.sec;
  const busy=st.bcuBusy || fullAccessSent;
  const label=busy?"Unlocking…":st.secFail?"Retry full access":"Enable full access";
  const why=st.secFail?"Last attempt failed: "+st.secFail:
    (st.dev?"Full access = SecurityAccess: needed for some reads and for commands.":
            "Full access = SecurityAccess: needed for some reads and for commands; it also enables developer mode.");
  document.getElementById('bcuFull').style.display=show?'':'none';
  document.getElementById('bcuFullWhy').textContent=why;
  for(const id of ['bcuFullBtn','modBCUfull']){
    const b=document.getElementById(id);
    b.disabled=busy; b.textContent=label;
  }
  document.getElementById('modBCUfull').style.display=show?'':'none';
  document.getElementById('modBCUfullWhy').style.display=show?'':'none';
  document.getElementById('modBCUfullWhy').textContent=why;
  document.getElementById('modBCUfullOk').style.display=conn && st.sec?'':'none';
}
async function secRetry(){
  const st=lastSt; if(!st) return;
  secRetrySent=st.secFailN;
  document.getElementById('secAskBtn').disabled=true;
  await cmd('sec_retry');
}
let prevState=null;
function homeConn(m){
  const st=lastSt;
  const busy=st && st.mod===m && (st.state==='CONNECTING' || st.state==='WAITING' || st.state==='CONNECTED');
  if(m==='BCU' && !busy && !td5Confirm('BCU diagnostics: vehicle stationary, engine OFF. Even read-only sessions may interrupt the instrument cluster and indicators.')) return;
  cmd(busy ? 'disconnect' : m==='ECU' ? 'connect' : m==='SLABS' ? 'connect_slabs' : 'connect_bcu');
}
function renderHome(st){
  document.getElementById('sniffBar').style.display = st.state==='SNIFFING' ? '' : 'none';
  const pending=st.state==='CONNECTING' || st.state==='WAITING';
  for(const m of ['ECU','SLABS','BCU']){
    const card=document.getElementById('mod'+m), btn=document.getElementById('mod'+m+'btn');
    const busy=pending && st.mod===m, on=st.state==='CONNECTED' && st.mod===m;
    card.classList.toggle('busy',busy);
    card.classList.toggle('on',on);
    document.getElementById('mod'+m+'st').textContent =
      busy ? (st.state==='CONNECTING' ? "Connecting…" : "Waiting for the next attempt") : on ? "● Connected" : '';
    btn.textContent = busy ? "Cancel" : on ? "Disconnect" : "Connect";
    btn.className = busy ? '' : on ? 'danger' : 'pri';
  }
  document.getElementById('modBCUreq').textContent = st.dev
    ? "Developer mode active · cycling the ignition first may help"
    : "Read-only (SecurityAccess and commands need developer mode) · cycling the ignition first may help";
  renderFullAccess(st);
  const scan=st.bcuScan;
  document.getElementById('homeBcuSaved').style.display =
    st.mod==='BCU' && scan && scan.rows.some(r=>r.age!==null) ? '' : 'none';
}

async function tick(){
  try{ render(await (await fetch('/api/state')).json()); }
  catch(e){ document.getElementById('msg').textContent=I18n.t("Board unreachable"); }
  setTimeout(tick,500);
}
async function logTick(){
  if(curPage==='diag'){
    try{
      const lines=await (await fetch('/api/log')).json();
      document.getElementById('log').textContent=lines.map(line=>I18n.t(line)).join('\n')||"(empty)";
    }catch(e){}
  }
  setTimeout(logTick,1000);
}
async function imuTick(){
  if(curPage==='imu'){
    try{ const d=await (await fetch('/api/imu_state')).json(); renderImu({imu:d}); }catch(e){}
  }
  setTimeout(imuTick,150);
}

// Localize after each render; protocol objects and command identifiers stay canonical.
function render(st) { renderCanonical(st); I18n.localize(); }
function renderImu(st) { renderImuCanonical(st); I18n.localize(document.getElementById('imu')); }
I18n.initialize();
build().then(buildActuators).then(()=>{ I18n.localize(); tick(); logTick(); imuTick(); buildBcuSettings().then(()=>I18n.localize()); });
</script>
</body>
</html>
)HTML";
