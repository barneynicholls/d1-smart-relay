// Phone web UI (Control / Settings / Device), stored in flash. Talks to /rest/*.
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0F1115">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="apple-touch-icon" href="/apple-touch-icon.png"><link rel="icon" href="/icon-192.png"><link rel="manifest" href="/manifest.webmanifest">
<title>Lights</title>
<link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600&family=Space+Grotesk:wght@500;600;700&display=swap" rel="stylesheet">
<style>
:root{--bg:#0F1115;--card:#1A1D23;--line:#2A2E36;--line2:#262A31;--fld:#2F343D;--tx:#ECEEF1;--tx2:#B8BEC7;--dim:#9AA1AC;--amber:#FFB547;--ink:#2A1A00;--blue:#6AA6FF;--green:#4ADE80;--red:#FF8A80;--hd:'Space Grotesk',system-ui,sans-serif}
*{box-sizing:border-box}html{background:var(--bg)}
body{margin:0;background:var(--bg);color:var(--tx);font:15px/1.4 Inter,system-ui,-apple-system,Segoe UI,Roboto,sans-serif;-webkit-tap-highlight-color:transparent}
button,input,select{font:inherit;color:inherit}button{cursor:pointer}
main{max-width:480px;margin:0 auto;padding:0 0 calc(96px + env(safe-area-inset-bottom))}
.view{display:none}.view.on{display:block}
header{display:flex;align-items:center;gap:12px;justify-content:space-between;padding:calc(18px + env(safe-area-inset-top)) 20px 8px}
h1{margin:0;font:700 24px var(--hd);letter-spacing:-.01em}
.st{display:flex;align-items:center;gap:6px;font-size:13px;color:var(--dim)}.dot{width:8px;height:8px;border-radius:50%;background:var(--green)}
.ib{width:44px;height:44px;border-radius:12px;background:var(--card);border:1px solid var(--line);display:flex;align-items:center;justify-content:center;color:var(--tx);flex:none}
.hero{display:flex;flex-direction:column;align-items:center;gap:14px;padding:18px 20px 8px}
.ring{position:relative;width:200px;height:200px;display:flex;align-items:center;justify-content:center}
.ring::before{content:"";position:absolute;inset:-18px;border-radius:50%;background:radial-gradient(circle,rgba(255,181,71,.35),rgba(255,181,71,0) 70%);opacity:0;transition:opacity .3s}
.ring.on::before{opacity:1}
#pw{position:relative;width:180px;height:180px;border-radius:50%;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:6px;background:var(--card);border:2px solid var(--line);color:var(--tx);transition:all .2s}
.ring.on #pw{background:var(--amber);border-color:var(--amber);color:var(--ink);box-shadow:0 0 0 6px rgba(255,181,71,.18),0 18px 40px rgba(255,181,71,.25)}
#pwl{font:700 26px var(--hd);letter-spacing:.04em}
#sub{margin:0;font-size:14px;color:var(--tx2);text-align:center;min-height:20px}
.chips{display:flex;gap:8px;padding:6px 16px 16px;justify-content:center;flex-wrap:wrap}
.chip{min-height:44px;padding:0 16px;border-radius:22px;font-size:14px;font-weight:500;background:var(--card);border:1px solid var(--line)}
.chip.sel{background:var(--amber);border-color:var(--amber);color:var(--ink)}
.card{margin:0 16px;background:var(--card);border:1px solid var(--line);border-radius:18px;padding:16px}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px}
.t{font-size:15px;font-weight:600}.s{font-size:13px;color:var(--dim)}.xs{font-size:12px;color:var(--dim)}
.bar{position:relative;height:28px;border-radius:8px;background:repeating-linear-gradient(135deg,#2C313A 0 6px,#23272F 6px 12px);overflow:hidden;margin:12px 0 6px}
.bar i{position:absolute;top:0;bottom:0;background:var(--amber)}.bar b{position:absolute;top:-2px;bottom:-2px;width:2px;background:#fff}
.ticks{display:flex;justify-content:space-between;font-size:11px;color:var(--dim)}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:12px 16px 0}
.tile{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px;display:flex;flex-direction:column;gap:8px}
.cap{font-size:12px;color:var(--dim);text-transform:uppercase;letter-spacing:.06em}
.big{font:600 24px var(--hd)}
.meter{height:6px;border-radius:3px;background:var(--line)}.meter i{display:block;height:6px;border-radius:3px;background:var(--green)}
.sig{display:flex;align-items:flex-end;gap:4px;height:30px}.sig i{width:7px;border-radius:2px;background:var(--line)}.sig i.on{background:var(--blue)}
.sw{appearance:none;-webkit-appearance:none;width:46px;height:28px;border-radius:14px;background:#3A3F48;position:relative;margin:0;cursor:pointer;flex:none}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:50%;background:#fff;transition:left .2s}
.sw:checked{background:var(--amber)}.sw:checked::after{left:21px}
h2{margin:24px 20px 8px;font-size:12px;font-weight:600;color:var(--dim);text-transform:uppercase;letter-spacing:.08em}
.list{margin:0 16px;background:var(--card);border:1px solid var(--line);border-radius:16px;padding:4px 16px}
.li{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:12px 0;border-bottom:1px solid var(--line2);font-size:15px}
.li:last-child{border-bottom:0}.li.col{flex-direction:column;align-items:stretch;gap:8px}
.li .lb{display:flex;flex-direction:column;gap:2px}.li .lb span{font-size:12px;color:var(--dim)}
.li .k{font-size:14px;color:var(--tx2)}
.fld{background:var(--bg);color:var(--tx);border:1px solid var(--fld);border-radius:10px;padding:0 12px;height:44px;font-size:15px;min-width:0}
.seg{display:flex;background:var(--bg);border:1px solid var(--fld);border-radius:12px;padding:3px}
.seg button{flex:1;min-height:40px;border:0;border-radius:9px;font-size:14px;font-weight:500;background:transparent;color:var(--tx2)}
.seg button.sel{background:var(--amber);color:var(--ink)}
.opt{display:flex;align-items:center;justify-content:space-between;gap:12px;width:100%;min-height:56px;padding:8px 12px;border-radius:12px;background:var(--bg);border:1px solid var(--fld);text-align:left}
.opt.sel{background:#2A2414;border:1.5px solid var(--amber)}.opt b{font:600 14px var(--hd);white-space:nowrap}
.savebar{position:fixed;left:0;right:0;bottom:calc(66px + env(safe-area-inset-bottom));display:none;justify-content:center;padding:0 12px 10px;pointer-events:none}
.savebar.on{display:flex}
.savebar div{pointer-events:auto;max-width:456px;width:100%;display:flex;align-items:center;gap:12px;padding:12px 14px;border-radius:16px;background:#1F232AF5;border:1px solid var(--line);box-shadow:0 10px 30px #0008}
.btn{min-height:48px;padding:0 22px;border-radius:14px;border:0;background:var(--amber);color:var(--ink);font-weight:600;font-size:15px}
.btn.w{width:100%}.btn.ghost{background:transparent;color:var(--tx);border:1px solid var(--fld)}.btn.dim{background:var(--line);color:var(--tx2)}
.btn.blue{background:var(--blue);color:#0B1A33}.btn.danger{background:#2A1717;border:1px solid #5A2A2A;color:var(--red)}.btn.plain{background:var(--card);border:1px solid var(--line);color:var(--tx)}
.badge{font-size:12px;font-weight:600;color:var(--ink);background:var(--amber);border-radius:10px;padding:4px 10px}
.drop{margin:12px 16px 0;border:1.5px dashed #3A3F48;border-radius:18px;padding:18px 16px;display:flex;align-items:center;gap:14px;cursor:pointer}
.drop.over{border-color:var(--amber);background:#2A241455}
.prog{height:8px;border-radius:4px;background:var(--line);overflow:hidden}.prog i{display:block;height:8px;background:var(--amber);width:0;transition:width .3s}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;justify-content:center;border-top:1px solid #23272F;background:#13161B;padding:8px 8px calc(10px + env(safe-area-inset-bottom))}
nav div{display:flex;max-width:480px;width:100%}
nav a{flex:1;display:flex;flex-direction:column;align-items:center;gap:4px;padding:6px 0;color:var(--dim);text-decoration:none;font-size:12px}
nav a.on{color:var(--amber);font-weight:600}
#toast{position:fixed;left:50%;top:calc(14px + env(safe-area-inset-top));transform:translateX(-50%);background:#000D;padding:10px 16px;border-radius:12px;font-size:14px;display:none;z-index:9;max-width:90vw;text-align:center}
details summary{cursor:pointer;color:var(--tx2);font-size:14px;padding:12px 0}
</style></head><body><main>

<!-- ============ CONTROL ============ -->
<section class="view on" id="v-control">
<header><div style="display:flex;flex-direction:column;gap:2px;min-width:0"><h1 id="name">Lights</h1><div class="st"><span class="dot" id="dot"></span><span id="online">Connecting…</span></div></div>
<a class="ib" href="#device" aria-label="Device and firmware"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><rect x="5" y="5" width="14" height="14" rx="2"/><path d="M9 1v4M15 1v4M9 19v4M15 19v4M1 9h4M1 15h4M19 9h4M19 15h4"/></svg></a></header>
<div class="hero"><div class="ring" id="ring"><button id="pw" aria-label="Toggle" aria-pressed="false" onclick="toggle()">
<svg width="44" height="44" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M12 3v8"/><path d="M6.3 6.8a8 8 0 1 0 11.4 0"/></svg><span id="pwl">…</span></button></div>
<p id="sub"></p></div>
<div class="chips" id="chips"></div>
<div class="card" id="schedCard">
<div class="row"><div style="display:flex;flex-direction:column;gap:2px"><span class="t">Schedule</span><span class="s" id="schedTxt"></span></div>
<input type="checkbox" class="sw" id="schedSw" aria-label="Schedule enabled" onchange="quickSchedule(this.checked)"></div>
<div class="bar" id="bar"></div>
<div class="ticks"><span>00:00</span><span>06:00</span><span>12:00</span><span>18:00</span><span>24:00</span></div>
</div>
<div class="grid2">
<div class="tile"><span class="cap">Battery</span><span class="big" id="batBig">–</span><div class="meter"><i id="batBar" style="width:0"></i></div><span class="xs" id="batTxt">Reading…</span></div>
<div class="tile"><span class="cap">Wi-Fi</span><div class="sig"><i id="s1" style="height:9px"></i><i id="s2" style="height:16px"></i><i id="s3" style="height:23px"></i><i id="s4" style="height:30px"></i><span class="big" id="sigTxt" style="font-size:20px;margin-left:8px">–</span></div><span class="xs" id="wifiTxt"></span></div>
</div>
</section>

<!-- ============ SETTINGS ============ -->
<section class="view" id="v-settings">
<header style="justify-content:flex-start"><a class="ib" href="#control" aria-label="Back"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M15 6l-6 6 6 6"/></svg></a><h1>Settings</h1></header>
<form id="cfg" novalidate style="padding-bottom:84px" onsubmit="return save(event)" oninput="dirty()" onchange="dirty()">
<h2>Device</h2><div class="list">
<label class="li col"><span class="k">Name · also what you say to Alexa</span><input class="fld" name="deviceName" maxlength="32" required></label>
<label class="li col"><span class="k">Password (user “admin”)</span><input class="fld" name="password" type="password" maxlength="32" autocomplete="new-password"></label>
<label class="li" id="clearRow" style="display:none"><span>Remove the password</span><input type="checkbox" class="sw" name="clearPassword"></label>
</div>

<h2>What it switches</h2><div class="list">
<div class="li col"><span class="k">Output</span><div class="seg" data-name="mode"><button type="button" data-v="switch">Switch</button><button type="button" data-v="pulse">Pulse</button></div><span class="xs" id="modeHint"></span></div>
<label class="li" id="pulseRow"><span class="lb">Pulse length<span>How long the contact closes</span></span><span style="display:flex;align-items:center;gap:6px"><input class="fld" name="pulseMs" type="number" min="0" max="60000" style="width:96px;text-align:right">ms</span></label>
<label class="li">Pin<select class="fld" name="relayPin" style="width:150px"><option value="12">D6 (GPIO12)</option><option value="13">D7 (GPIO13)</option><option value="14">D5 (GPIO14)</option><option value="5">D1 (GPIO5)</option><option value="4">D2 (GPIO4)</option><option value="16">D0 (GPIO16)</option></select></label>
<label class="li"><span class="lb">Inverted signal<span>Tick if it’s on when it should be off</span></span><input type="checkbox" class="sw" name="relayActiveLow"></label>
<div class="li col"><span class="k">After a power cut</span><div class="seg" data-name="powerOnState"><button type="button" data-v="0">Off</button><button type="button" data-v="1">On</button><button type="button" data-v="2">As before</button></div></div>
<label class="li"><span class="lb">Auto-off<span>Minutes after switching on, 0 = never</span></span><input class="fld" name="autoOffMin" type="number" min="0" max="1440" style="width:84px;text-align:right"></label>
</div>

<h2>Schedule</h2><div class="list">
<label class="li">Run on a schedule<input type="checkbox" class="sw" name="scheduleEnabled"></label>
<div class="li" style="display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px">
<label style="display:flex;flex-direction:column;gap:6px;font-size:14px;color:var(--tx2)">On at<input class="fld" name="on" type="time"></label>
<label style="display:flex;flex-direction:column;gap:6px;font-size:14px;color:var(--tx2)">Off at<input class="fld" name="off" type="time"></label></div>
<label class="li">Time zone<select class="fld" name="tzSel" style="width:170px" onchange="tzPick()"></select></label>
<label class="li" id="tzRow"><span class="k">POSIX TZ</span><input class="fld" name="tz" maxlength="47" style="width:190px"></label>
</div>

<h2>Battery life</h2><div class="list">
<div class="li col"><span class="k">Wi-Fi power mode</span>
<button type="button" class="opt" data-pm="2"><span class="lb"><span style="font-size:15px;font-weight:600;color:var(--tx)">Light sleep</span><span>Reachable, replies a moment slower</span></span><b>≈ 8 mA</b></button>
<button type="button" class="opt" data-pm="1"><span class="lb"><span style="font-size:15px;font-weight:600;color:var(--tx)">Modem sleep</span><span>Quicker replies</span></span><b>≈ 20 mA</b></button>
<button type="button" class="opt" data-pm="0"><span class="lb"><span style="font-size:15px;font-weight:600;color:var(--tx)">Always awake</span><span>Fastest, drains the battery</span></span><b>≈ 75 mA</b></button>
<span class="xs">Rough figures for the ESP8266 alone; a relay coil adds 70–90 mA while on.</span></div>
<label class="li"><span class="lb">Sleep through “off” hours<span>Unreachable until the next “on” time</span></span><input type="checkbox" class="sw" name="sleepWhenOff"></label>
<label class="li"><span class="lb">D0 is wired to RST<span>Needed to wake from timed sleep</span></span><input type="checkbox" class="sw" name="deepSleepWired"></label>
<label class="li"><span class="lb">Low-battery cut-off<span>Switches off and sleeps below the voltage below</span></span><input type="checkbox" class="sw" name="batteryMonitor"></label>
<label class="li"><span class="lb">Switch off below<span>Protects the 18650</span></span><span style="display:flex;align-items:center;gap:6px"><input class="fld" name="batteryCutoff" type="number" min="2.8" max="4" step="0.05" style="width:84px;text-align:right">V</span></label>
<details class="li" style="display:block"><summary>Advanced</summary>
<label class="li"><span class="lb">Transmit power<span>0–20.5 dBm, lower saves a little</span></span><input class="fld" name="txPowerDbm" type="number" min="0" max="20.5" step="0.5" style="width:84px;text-align:right"></label>
<label class="li"><span class="lb">Battery scale<span>Volts at full ADC reading</span></span><input class="fld" name="batteryScale" type="number" min="1" max="10" step="0.01" style="width:84px;text-align:right"></label>
</details>
</div>

<h2>Connections</h2><div class="list">
<label class="li">Alexa<input type="checkbox" class="sw" name="alexaEnabled"></label>
<label class="li">Updates from GitHub<input type="checkbox" class="sw" name="githubUpdates"></label>
</div>
<div class="savebar" id="savebar"><div><span class="s" style="flex:1" id="saveTxt"></span><button type="button" class="btn ghost" style="padding:0 14px" onclick="loadCfg()">Undo</button><button class="btn">Save</button></div></div>
</form>
</section>

<!-- ============ DEVICE ============ -->
<section class="view" id="v-device">
<header style="justify-content:flex-start"><a class="ib" href="#control" aria-label="Back"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M15 6l-6 6 6 6"/></svg></a><h1>Device</h1></header>
<div class="card" style="margin-top:8px;display:flex;flex-direction:column;gap:12px">
<div class="row"><div style="display:flex;flex-direction:column;gap:2px"><span class="cap">Firmware</span><span class="big" style="font-size:22px" id="fwVer">–</span></div><span class="badge" id="fwBadge" style="display:none"></span></div>
<ul id="fwNotes" style="margin:0;padding-left:18px;font-size:13px;color:var(--tx2);display:none;flex-direction:column;gap:4px"></ul>
<div id="fwProg" style="display:none;flex-direction:column;gap:6px"><div class="prog"><i id="fwBar"></i></div><span class="xs" id="fwProgTxt"></span></div>
<button class="btn w" id="fwBtn" onclick="fwAction()">Check for updates</button>
<span class="xs" id="fwSrc"></span>
</div>
<label class="drop" id="drop"><input type="file" accept=".bin" id="binFile" style="display:none" onchange="upload(this.files[0])">
<span class="ib" style="border:0"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="#B8BEC7" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M12 16V4M7 9l5-5 5 5M5 20h14"/></svg></span>
<span style="display:flex;flex-direction:column;gap:2px;flex:1"><span class="t">Upload a .bin file</span><span class="xs" id="upTxt">Drop it here or tap to choose</span></span></label>
<div class="card" style="margin-top:12px;display:flex;flex-direction:column;gap:10px">
<div style="display:flex;align-items:center;gap:12px"><span class="ib" style="background:#1E2A3D;border:0"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="#6AA6FF" stroke-width="2" stroke-linecap="round" aria-hidden="true"><rect x="9" y="3" width="6" height="11" rx="3"/><path d="M5 11a7 7 0 0 0 14 0M12 18v3"/></svg></span>
<span style="display:flex;flex-direction:column;gap:2px;flex:1"><span class="t">Alexa</span><span class="xs" id="alexaTxt"></span></span></div>
<button class="btn w ghost" id="pairBtn" onclick="pair()">Pairing mode</button>
</div>
<div class="grid2"><button class="btn plain" onclick="confirm('Restart the device?')&&post('/rest/reboot').then(()=>toast('Restarting…'))">Restart</button>
<button class="btn danger" onclick="confirm('Forget Wi-Fi? Join the D1-Relay-Setup hotspot afterwards to set it up again.')&&post('/rest/wifi-reset').then(()=>toast('Join the D1-Relay-Setup Wi-Fi to reconfigure'))">Forget Wi-Fi</button></div>
<p class="xs" id="info" style="margin:14px 20px 0;line-height:1.5"></p>
<p class="xs" style="margin:6px 20px 0;line-height:1.5">Tip: add this page to your home screen – Share › Add to Home Screen (iPhone) or ⋮ › Add to Home screen (Android).</p>
</section>
</main>

<nav><div>
<a href="#control" data-v="control"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M12 3v8"/><path d="M6.3 6.8a8 8 0 1 0 11.4 0"/></svg>Control</a>
<a href="#settings" data-v="settings"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M4 6h10M18 6h2M4 12h4M12 12h8M4 18h12"/><circle cx="16" cy="6" r="2"/><circle cx="10" cy="12" r="2"/><circle cx="18" cy="18" r="2"/></svg>Settings</a>
<a href="#device" data-v="device"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><rect x="5" y="5" width="14" height="14" rx="2"/><path d="M9 1v4M15 1v4M9 19v4M15 19v4"/></svg>Device</a>
</div></nav>
<div id="toast" role="status"></div>
<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)],F=$('#cfg');
let st=null,cfg=null,snap='',latest=null,lastOk=0;
const TZ=[["UK / Ireland","GMT0BST,M3.5.0/1,M10.5.0"],["Central Europe","CET-1CEST,M3.5.0,M10.5.0/3"],["Eastern Europe","EET-2EEST,M3.5.0/3,M10.5.0/4"],["US Eastern","EST5EDT,M3.2.0,M11.1.0"],["US Central","CST6CDT,M3.2.0,M11.1.0"],["US Mountain","MST7MDT,M3.2.0,M11.1.0"],["US Pacific","PST8PDT,M3.2.0,M11.1.0"],["Australia East","AEST-10AEDT,M10.1.0,M4.1.0/3"],["New Zealand","NZST-12NZDT,M9.5.0,M4.1.0/3"],["UTC","UTC0"],["Custom…",""]];
TZ.forEach(([n,v])=>F.tzSel.add(new Option(n,v)));
const hm=m=>{m=((m%1440)+1440)%1440;return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')};
const mins=v=>{const[a,b]=(v||'0:0').split(':');return(+a)*60+(+b)};
const dur=s=>{const h=Math.floor(s/3600),m=Math.ceil(s%3600/60);return h?`${h} h ${m%60?m%60+' min':''}`.trim():`${m} min`};
function toast(t){const m=$('#toast');m.textContent=t;m.style.display='block';clearTimeout(m.t);m.t=setTimeout(()=>m.style.display='none',3500)}
function post(u,o){return fetch(u,{method:'POST',body:new URLSearchParams(o||{})})}

/* ---------- routing ---------- */
function route(){const v=(location.hash||'#control').slice(1);
 $$('.view').forEach(e=>e.classList.toggle('on',e.id=='v-'+v));$$('nav a').forEach(a=>a.classList.toggle('on',a.dataset.v==v));
 if(v=='settings'&&!cfg)loadCfg();if(v=='device')ghLatest();window.scrollTo(0,0)}
addEventListener('hashchange',route);

/* ---------- battery: 18650 voltage -> % (resting, approximate) ---------- */
const CURVE=[[4.2,100],[4.1,92],[4.0,82],[3.9,70],[3.8,55],[3.7,38],[3.6,20],[3.5,10],[3.4,5],[3.3,0]];
function pct(v){if(v>=4.2)return 100;for(let i=1;i<CURVE.length;i++){const[a,pa]=CURVE[i-1],[b,pb]=CURVE[i];if(v>=b)return Math.round(pb+(v-b)/(a-b)*(pa-pb))}return 0}

/* ---------- control ---------- */
function render(){
 const s=st,on=s.relay,sc=s.sched,pulse=s.pulseMs>0,now=sc.now;
 $('#name').textContent=s.name;document.title=s.name;
 $('#ring').classList.toggle('on',on);$('#pw').setAttribute('aria-pressed',on);
 $('#pwl').textContent=pulse?'PULSE':on?'ON':'OFF';
 let sub;
 if(pulse)sub=`Momentary: closes for ${s.pulseMs} ms`;
 else if(on&&s.timer.active)sub=now>=0?`Off at ${hm(now+Math.ceil(s.timer.left/60))} · ${dur(s.timer.left)} left`:`Off in ${dur(s.timer.left)}`;
 else if(on)sub=(now>=0?`On since ${hm(now-Math.floor(s.onFor/60))}`:'On')+(sc.enabled?` · schedule turns off at ${hm(sc.off)}`:'');
 else sub=sc.enabled?`Off · schedule turns on at ${hm(sc.on)}`:'Off';
 $('#sub').textContent=sub;
 // timer chips
 const t=s.timer,chips=pulse?[]:[[60,'On for 1 h'],[120,'On for 2 h'],sc.enabled&&now>=0?['sched',`Until ${hm(sc.off)}`]:[240,'On for 4 h']];
 const sel=c=>on&&t.active&&(c=='sched'?t.sched:!t.sched&&t.min==c);
 $('#chips').innerHTML=chips.map(([c,l])=>`<button class="chip${sel(c)?' sel':''}" data-c="${c}">${l}</button>`).join('');
 // schedule card
 $('#schedSw').checked=sc.enabled;
 $('#schedTxt').textContent=`On ${hm(sc.on)} · Off ${hm(sc.off)}`+(sc.sleep?' · deep sleep overnight':'');
 const P=m=>m/1440*100,seg=(a,b)=>`<i style="left:${P(a)}%;width:${P(b-a)}%"></i>`;
 $('#bar').innerHTML=(sc.on<sc.off?seg(sc.on,sc.off):seg(sc.on,1440)+seg(0,sc.off))+(now>=0?`<b style="left:${P(now)}%"></b>`:'');
 $('#bar').style.opacity=sc.enabled?1:.4;
 // battery
 if(s.battery==null){$('#batBig').textContent='–';$('#batBar').style.width=0;
  $('#batTxt').textContent=s.batteryRaw==null?'Reading…':`No battery on A0 – bridge the shield’s J2 jumper (reads ${s.batteryRaw.toFixed(2)} V)`}
 else{const p=pct(s.battery);$('#batBig').textContent=p+'%';$('#batBar').style.width=p+'%';
  $('#batBar').style.background=p<20?'var(--red)':p<40?'var(--amber)':'var(--green)';$('#batTxt').textContent=s.battery.toFixed(2)+' V'}
 // wifi
 const r=s.rssi,bars=r>=-55?4:r>=-67?3:r>=-75?2:1;[1,2,3,4].forEach(i=>$('#s'+i).classList.toggle('on',i<=bars));
 $('#sigTxt').textContent=['','Weak','Fair','Good','Strong'][bars];$('#wifiTxt').textContent=`${r} dBm · ${s.ip}`;
 // device page
 $('#fwVer').textContent=s.version;
 $('#fwSrc').textContent=s.ghEnabled?`From github.com/${s.repo}`:'GitHub updates are turned off in Settings';
 $('#alexaTxt').textContent=!s.alexa?'Turned off in Settings':s.boost?`Listening for ${Math.floor(s.boost/60)}:${String(s.boost%60).padStart(2,'0')} – say “Alexa, discover devices”`:`Appears as “${s.name}”`;
 $('#pairBtn').className='btn w '+(s.boost?'blue':'ghost');$('#pairBtn').textContent=s.boost?'Listening…':'Pairing mode';$('#pairBtn').disabled=!s.alexa;
 const up=s.uptime,d=Math.floor(up/86400),h=Math.floor(up%86400/3600);
 $('#info').textContent=`${s.host}.local · ${s.ip} · up ${d?d+' d ':''}${h} h ${Math.floor(up%3600/60)} m · free memory ${Math.round(s.heap/1024)} KB`;
 fwRender();
}
async function refresh(){
 try{const r=await fetch('/rest/status',{cache:'no-store'});st=await r.json();lastOk=Date.now();
  $('#dot').style.background='var(--green)';$('#online').textContent='Online · '+['always awake','modem sleep','light sleep'][st.powerMode];render();if(location.hash=='#device')ghLatest()}
 catch(e){if(Date.now()-lastOk>12000){$('#dot').style.background='var(--red)';$('#online').textContent='Offline – asleep or out of range'}}
}
async function toggle(){if(!st)return;const on=!st.relay;st.relay=on||st.pulseMs>0;st.timer.active=false;render();
 await post('/rest/relay',{state:st.pulseMs>0?'on':on?'on':'off'});setTimeout(refresh,400)}
$('#chips').onclick=async e=>{const b=e.target.closest('.chip');if(!b)return;const c=b.dataset.c,t=st.timer;
 const active=st.relay&&t.active&&(c=='sched'?t.sched:!t.sched&&t.min==c);
 await post('/rest/relay',active?{state:'off'}:c=='sched'?{state:'on',until:'schedule'}:{state:'on',minutes:c});setTimeout(refresh,400)};
async function quickSchedule(on){toast(on?'Schedule on – restarting…':'Schedule off – restarting…');await post('/rest/config',{scheduleEnabled:on?1:0});setTimeout(refresh,7000)}

/* ---------- settings ---------- */
function segSet(name,v){$$(`.seg[data-name="${name}"] button`).forEach(b=>b.classList.toggle('sel',b.dataset.v==String(v)))}
function segGet(name){const b=$(`.seg[data-name="${name}"] .sel`);return b?b.dataset.v:''}
function pmSet(v){$$('.opt').forEach(b=>b.classList.toggle('sel',b.dataset.pm==String(v)))}
$$('.seg button').forEach(b=>b.onclick=()=>{segSet(b.parentNode.dataset.name,b.dataset.v);modeUi();dirty()});
$$('.opt').forEach(b=>b.onclick=()=>{pmSet(b.dataset.pm);dirty()});
function modeUi(){const p=segGet('mode')=='pulse';$('#pulseRow').style.display=p?'':'none';
 $('#modeHint').textContent=p?'Closes briefly, then releases – garage doors, bells.':'Stays on until switched off – lights, fans, pumps, MOSFET-switched LEDs.';
 if(p&&!(+F.pulseMs.value))F.pulseMs.value=500}
function tzPick(){if(F.tzSel.value)F.tz.value=F.tzSel.value;$('#tzRow').style.display=F.tzSel.value?'none':''}
function values(){const o={};
 for(const e of F.elements){if(!e.name||['tzSel','on','off','mode'].includes(e.name))continue;o[e.name]=e.type=='checkbox'?(e.checked?'1':'0'):e.value}
 o.onMinute=mins(F.on.value);o.offMinute=mins(F.off.value);o.powerOnState=segGet('powerOnState');
 o.powerMode=($('.opt.sel')||{dataset:{pm:2}}).dataset.pm;if(segGet('mode')!='pulse')o.pulseMs=0;return o}
function dirty(){if(!cfg)return;const a=JSON.parse(snap),b=values();let n=0;for(const k in b)if(String(a[k])!==String(b[k]))n++;
 $('#savebar').classList.toggle('on',n>0);$('#saveTxt').textContent=`${n} change${n==1?'':'s'} · restarts to apply (≈5 s)`}
async function loadCfg(){
 try{cfg=await (await fetch('/rest/config',{cache:'no-store'})).json()}catch(e){toast('Could not load settings');return}
 for(const k in cfg){const e=F.elements[k];if(!e||!e.name)continue;if(e.type=='checkbox')e.checked=cfg[k];else e.value=cfg[k]}
 F.password.value='';F.password.placeholder=cfg.hasPassword?'Set – leave blank to keep it':'Not set – open to anyone on your Wi-Fi';
 F.clearPassword.checked=false;$('#clearRow').style.display=cfg.hasPassword?'':'none';
 F.on.value=hm(cfg.onMinute);F.off.value=hm(cfg.offMinute);
 F.tzSel.value=TZ.some(t=>t[1]==cfg.tz)?cfg.tz:'';$('#tzRow').style.display=F.tzSel.value?'none':'';
 segSet('mode',cfg.pulseMs>0?'pulse':'switch');segSet('powerOnState',cfg.powerOnState);pmSet(cfg.powerMode);modeUi();
 snap=JSON.stringify(values());dirty()}
async function save(e){e.preventDefault();
 if(!F.deviceName.value.trim()){toast('Give the device a name');F.deviceName.focus();return}
 let r;try{r=await post('/rest/config',values())}catch(err){toast('Could not reach the device – try again');return}
 if(r.ok){toast('Saved – restarting…');$('#savebar').classList.remove('on');cfg=null;setTimeout(()=>{loadCfg();refresh()},8000)}else toast('Save failed')}

/* ---------- firmware ---------- */
async function ghLatest(){if(latest||!st||!st.ghEnabled)return;
 try{const r=await fetch(`https://api.github.com/repos/${st.repo}/releases/latest`);if(!r.ok)throw 0;const j=await r.json();
  latest={tag:j.tag_name,notes:(j.body||'').split('\n').map(l=>l.replace(/^[-*]\s+/,'').trim()).filter(l=>l&&!l.startsWith('#')&&!/^\*\*Full Changelog/.test(l)).slice(0,4)};fwRender()}
 catch(e){latest={tag:null}}}
function fwRender(){if(!st)return;const prog=st.ghProgress>=0,newer=latest&&latest.tag&&latest.tag!=st.version;
 $('#fwBadge').style.display=newer&&!prog?'':'none';if(newer)$('#fwBadge').textContent=latest.tag+' available';
 const n=$('#fwNotes');n.style.display=newer&&latest.notes.length&&!prog?'flex':'none';if(newer)n.innerHTML='';
 if(newer)latest.notes.forEach(t=>{const li=document.createElement('li');li.textContent=t;n.appendChild(li)});
 $('#fwProg').style.display=prog?'flex':'none';$('#fwBar').style.width=Math.max(0,st.ghProgress)+'%';
 $('#fwProgTxt').textContent=`Downloading from GitHub… ${st.ghProgress}% · it restarts when done`;
 const b=$('#fwBtn');b.disabled=!st.ghEnabled||prog;
 b.className='btn w'+(prog||!st.ghEnabled?' dim':newer?'':' ghost');
 b.textContent=prog?'Installing…':newer?`Install ${latest.tag}`:latest&&latest.tag?'Up to date – reinstall':'Install latest from GitHub';
 if(!prog&&st.github&&/fail/i.test(st.github))$('#fwProgTxt').textContent=st.github}
async function fwAction(){if(!confirm('Download and install the latest release from GitHub? The device restarts when done.'))return;
 const r=await post('/rest/github',{action:'install'});toast(r.ok?'Starting download…':'GitHub updates are turned off');setTimeout(refresh,1500)}
async function pair(){await post('/rest/pair');toast('Say “Alexa, discover devices”');setTimeout(refresh,800)}
function upload(f){if(!f)return;if(!/\.bin$/i.test(f.name)){toast('Choose a .bin firmware file');return}
 const x=new XMLHttpRequest(),d=new FormData();d.append('firmware',f);
 x.upload.onprogress=e=>{if(e.lengthComputable)$('#upTxt').textContent=`Uploading… ${Math.round(e.loaded/e.total*100)}%`};
 x.onload=()=>{const ok=x.status==200;$('#upTxt').textContent=ok?'Done – restarting…':'Upload failed';toast(ok?'Updated – restarting…':'Upload failed');if(ok)setTimeout(()=>location.reload(),12000)};
 x.onerror=()=>{$('#upTxt').textContent='Upload failed'};x.open('POST','/update');x.send(d)}
const dz=$('#drop');['dragenter','dragover'].forEach(t=>dz.addEventListener(t,e=>{e.preventDefault();dz.classList.add('over')}));
['dragleave','drop'].forEach(t=>dz.addEventListener(t,e=>{e.preventDefault();dz.classList.remove('over')}));
dz.addEventListener('drop',e=>upload(e.dataTransfer.files[0]));

route();refresh();setInterval(()=>{if(!document.hidden)refresh()},4000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)refresh()});
</script></body></html>)HTML";
