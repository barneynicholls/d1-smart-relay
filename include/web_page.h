// Single-page web UI, stored in flash. Talks to the /rest/* endpoints.
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#14161a"><meta name="apple-mobile-web-app-capable" content="yes">
<title>D1 Smart Relay</title>
<style>
:root{--bg:#14161a;--card:#1e2127;--line:#2c3038;--text:#e8eaed;--dim:#9aa0a6;--on:#34c759;--accent:#4c8dff;--warn:#ff9f0a}
*{box-sizing:border-box}body{margin:0;font:16px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--text)}
main{max-width:520px;margin:auto;padding:16px}
h1{font-size:20px;margin:4px 0 16px}h2{font-size:15px;margin:0 0 12px;color:var(--dim);text-transform:uppercase;letter-spacing:.06em}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:16px;margin-bottom:14px}
#power{width:100%;height:120px;border:0;border-radius:14px;font-size:26px;font-weight:600;background:#2c3038;color:var(--text);cursor:pointer;transition:background .2s}
#power.on{background:var(--on);color:#06210f}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:6px 12px;font-size:14px}.grid span:nth-child(odd){color:var(--dim)}
label{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:8px 0;border-bottom:1px solid var(--line);font-size:15px}
label:last-of-type{border-bottom:0}
input,select{background:#14161a;color:var(--text);border:1px solid var(--line);border-radius:8px;padding:8px;font:inherit;max-width:60%}
input[type=checkbox]{width:22px;height:22px;accent-color:var(--accent)}
button.b{background:var(--accent);color:#fff;border:0;border-radius:10px;padding:10px 14px;font:inherit;font-weight:600;cursor:pointer;margin:6px 6px 0 0}
button.g{background:#2c3038}
small{color:var(--dim);display:block;margin-top:6px}
details summary{cursor:pointer;font-weight:600;padding:4px 0}
#msg{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#000c;padding:10px 16px;border-radius:10px;display:none}
</style></head><body><main>
<h1 id="title">D1 Smart Relay</h1>
<div class="card"><button id="power" onclick="toggle()">…</button></div>

<div class="card"><h2>Status</h2><div class="grid" id="status"></div></div>

<div class="card"><details><summary>Settings</summary>
<form id="cfg" onsubmit="return save(event)">
<h2 style="margin-top:12px">General</h2>
<label>Name (also the Alexa name)<input name="deviceName" maxlength="32"></label>
<label>New password (user “admin”)<input name="password" type="password" maxlength="32" placeholder="unchanged"></label>
<label>Remove password<input type="checkbox" name="clearPassword"></label>
<label>Alexa<input type="checkbox" name="alexaEnabled"></label>
<label>Allow updates from GitHub<input type="checkbox" name="githubUpdates"></label>

<h2 style="margin-top:16px">Relay</h2>
<label>Pin<select name="relayPin"><option value="12">D6 (GPIO12)</option><option value="13">D7 (GPIO13)</option><option value="14">D5 (GPIO14)</option><option value="5">D1 (GPIO5)</option><option value="4">D2 (GPIO4)</option><option value="16">D0 (GPIO16)</option></select></label>
<label>Active LOW module<input type="checkbox" name="relayActiveLow"></label>
<label>After power loss<select name="powerOnState"><option value="0">Off</option><option value="1">On</option><option value="2">Last state</option></select></label>
<label>Auto-off after (min, 0 = never)<input name="autoOffMin" type="number" min="0" max="1440"></label>
<label>Momentary pulse (ms, 0 = normal switch)<input name="pulseMs" type="number" min="0" max="60000"></label>

<h2 style="margin-top:16px">Schedule</h2>
<label>Enabled<input type="checkbox" name="scheduleEnabled"></label>
<label>On at<input name="on" type="time"></label>
<label>Off at<input name="off" type="time"></label>
<label>Time zone<select name="tzSel" onchange="tzPick()"></select></label>
<label>POSIX TZ<input name="tz" maxlength="47"></label>

<h2 style="margin-top:16px">Power saving</h2>
<label>Wi-Fi mode<select name="powerMode"><option value="2">Light sleep (lowest)</option><option value="1">Modem sleep</option><option value="0">Always on (fastest)</option></select></label>
<label>Transmit power (dBm)<input name="txPowerDbm" type="number" min="0" max="20.5" step="0.5"></label>
<label>D0 is wired to RST<input type="checkbox" name="deepSleepWired"></label>
<label>Deep sleep while scheduled off<input type="checkbox" name="sleepWhenOff"></label>
<small>Deep sleep switches Wi-Fi off completely, so the device can’t be reached until the next “on” time. Remove power briefly to wake it early.</small>

<h2 style="margin-top:16px">Battery</h2>
<label>Monitor battery (A0 jumper)<input type="checkbox" name="batteryMonitor"></label>
<label>Cut-off voltage<input name="batteryCutoff" type="number" min="2.8" max="4" step="0.05"></label>
<label>Scale (V at full ADC)<input name="batteryScale" type="number" min="1" max="10" step="0.01"></label>
<button class="b" type="submit">Save &amp; restart</button>
</form></details></div>

<div class="card"><details><summary>Firmware &amp; tools</summary>
<p id="gh" style="font-size:14px;color:var(--dim)"></p>
<button class="b" onclick="gh('check')">Check GitHub</button><button class="b" onclick="gh('install')">Install latest</button>
<form id="up" style="margin-top:14px" onsubmit="return upload(event)"><input type="file" name="firmware" accept=".bin"><button class="b" type="submit">Upload .bin</button></form>
<div style="margin-top:10px"><button class="b g" onclick="post('/rest/pair').then(()=>note('Alexa pairing mode for 3 minutes — say “Alexa, discover devices”'))">Alexa pairing mode</button>
<button class="b g" onclick="post('/rest/reboot').then(()=>note('Restarting…'))">Restart</button>
<button class="b g" onclick="confirm('Forget Wi-Fi and open the setup hotspot?')&&post('/rest/wifi-reset').then(()=>note('Join the D1-Relay-Setup Wi-Fi to reconfigure'))">Reset Wi-Fi</button></div>
</details></div>
<div id="msg"></div>
</main><script>
const $=s=>document.querySelector(s),F=$('#cfg');let st={};
const TZ=[["UK / Ireland","GMT0BST,M3.5.0/1,M10.5.0"],["Central Europe","CET-1CEST,M3.5.0,M10.5.0/3"],["Eastern Europe","EET-2EEST,M3.5.0/3,M10.5.0/4"],["US Eastern","EST5EDT,M3.2.0,M11.1.0"],["US Central","CST6CDT,M3.2.0,M11.1.0"],["US Mountain","MST7MDT,M3.2.0,M11.1.0"],["US Pacific","PST8PDT,M3.2.0,M11.1.0"],["Australia East","AEST-10AEDT,M10.1.0,M4.1.0/3"],["New Zealand","NZST-12NZDT,M9.5.0,M4.1.0/3"],["UTC","UTC0"],["Custom…",""]];
TZ.forEach(([n,v])=>F.tzSel.add(new Option(n,v)));
function tzPick(){if(F.tzSel.value)F.tz.value=F.tzSel.value}
function note(t){const m=$('#msg');m.textContent=t;m.style.display='block';clearTimeout(m.t);m.t=setTimeout(()=>m.style.display='none',4000)}
function post(u,body){return fetch(u,{method:'POST',body:body||new URLSearchParams()})}
const hm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const mins=v=>{const[a,b]=v.split(':');return(+a)*60+(+b)};
function up(s){
 if(!s)return;
 return `${Math.floor(s/86400)}d ${Math.floor(s%86400/3600)}h ${Math.floor(s%3600/60)}m`}
async function refresh(){
 try{st=await (await fetch('/rest/status')).json()}catch(e){return}
 $('#title').textContent=st.name;document.title=st.name;
 const p=$('#power');p.textContent=st.relay?'ON':'OFF';p.classList.toggle('on',st.relay);
 const rows=[['Time',st.time||'syncing…'],['Battery',st.battery==null?'not monitored':st.battery.toFixed(2)+' V'],['Wi-Fi',st.rssi+' dBm'],['Address',st.ip+' / '+st.host+'.local'],['Up',up(st.uptime)||'0m'],['Firmware',st.version],['Free memory',st.heap+' B']];
 if(st.boost)rows.push(['Full power',st.boost+' s left']);
 $('#status').innerHTML=rows.map(r=>`<span>${r[0]}</span><span>${r[1]}</span>`).join('');
 $('#gh').textContent=(st.github||'Updates come from github.com/'+st.repo+' releases.');
}
async function toggle(){await post('/rest/relay',new URLSearchParams({state:st.relay?'off':'on'}));setTimeout(refresh,300)}
async function loadCfg(){
 const c=await (await fetch('/rest/config')).json();
 for(const k in c){const e=F.elements[k];if(!e)continue;if(e.type=='checkbox')e.checked=c[k];else e.value=c[k]}
 F.on.value=hm(c.onMinute);F.off.value=hm(c.offMinute);
 F.tzSel.value=TZ.some(t=>t[1]==c.tz)?c.tz:'';
}
async function save(e){e.preventDefault();
 const b=new URLSearchParams();
 for(const e of F.elements){if(!e.name||e.name=='tzSel'||e.name=='on'||e.name=='off')continue;b.append(e.name,e.type=='checkbox'?(e.checked?'1':'0'):e.value)}
 b.append('onMinute',mins(F.on.value||'00:00'));b.append('offMinute',mins(F.off.value||'00:00'));
 const r=await post('/rest/config',b);note(r.ok?'Saved — restarting…':'Save failed');if(r.ok)setTimeout(()=>location.reload(),8000)}
async function gh(a){const r=await post('/rest/github',new URLSearchParams({action:a}));if(!r.ok){note('GitHub updates are disabled');return}
 note(a=='install'?'Installing — the device restarts when done':'Checking…');setTimeout(refresh,4000)}
async function upload(e){e.preventDefault();const f=$('#up').firmware.files[0];if(!f)return false;
 const d=new FormData();d.append('firmware',f);note('Uploading…');
 const r=await fetch('/update',{method:'POST',body:d});note(r.ok?'Done — restarting…':'Upload failed');if(r.ok)setTimeout(()=>location.reload(),10000)}
refresh();loadCfg();setInterval(()=>{if(!document.hidden)refresh()},5000);
</script></body></html>)HTML";
