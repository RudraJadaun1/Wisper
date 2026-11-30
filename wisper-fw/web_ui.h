#pragma once
#include <pgmspace.h>

const char WISPER_WEB_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wisper Desk Dashboard</title>
<style>
  :root{--bg:#0f1419;--card:#19222c;--fg:#e6edf3;--mut:#8b949e;--acc:#38bdf8;--ok:#22c55e;--err:#ef4444;--bdr:#2b3643}
  *{box-sizing:border-box}
  body{margin:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg);padding:14px}
  .wrap{max-width:760px;margin:0 auto;display:grid;gap:12px}
  .card{background:var(--card);border:1px solid var(--bdr);border-radius:10px;padding:14px}
  h1{margin:0 0 4px;font-size:1.25rem}
  h2{margin:0 0 10px;font-size:1rem;color:var(--acc)}
  .sub{font-size:.82rem;color:var(--mut)}
  .row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
  input,select,textarea{background:#0d1117;color:var(--fg);border:1px solid var(--bdr);border-radius:6px;padding:8px;font:inherit}
  textarea{width:100%;min-height:66px;resize:vertical}
  button{background:var(--acc);color:#06121a;border:0;border-radius:6px;padding:8px 14px;font-weight:600;cursor:pointer}
  button:disabled{opacity:.5;cursor:not-allowed}
  button.sec{background:#2b3643;color:var(--fg)}
  button.warn{background:#b91c1c;color:#fff}
  .kv{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:8px;font-size:.86rem}
  .kv div{background:#111820;padding:8px;border-radius:6px;border:1px solid #222c37}
  .ans{white-space:pre-wrap;background:#111820;padding:10px;border-radius:6px;border:1px solid #222c37;margin-top:8px;font-size:.9rem}
  .ok{color:var(--ok)} .err{color:var(--err)}
  .alarm-item{display:flex;justify-content:space-between;align-items:center;padding:6px 0;border-bottom:1px solid #222c37;font-size:.88rem}
</style>
</head>
<body>
<div class="wrap">
  <div class="card">
    <h1>Wisper Desk Device</h1>
    <div class="sub" id="hdrStatus">Loading status...</div>
    <div class="row" style="margin-top:10px">
      <input id="localPin" type="password" placeholder="Local PIN (from secrets.h)" oninput="savePin()">
      <span class="sub">Required for all dashboard data &amp; actions. Trusted private LAN only.</span>
    </div>
  </div>

  <div class="card">
    <h2>Ask Wisper (Q&amp;A)</h2>
    <textarea id="qInput" maxlength="240" placeholder="Ask a short question (max 240 chars)..."></textarea>
    <div class="row" style="margin-top:8px">
      <button id="askBtn" onclick="submitAsk()">Ask</button>
      <span class="sub" id="askState">Idle</span>
    </div>
    <div class="ans" id="askAns" style="display:none"></div>
  </div>

  <div class="card">
    <h2>Weather &amp; Air Quality — Etawah, UP</h2>
    <div class="kv" id="wxGrid"><div>Loading...</div></div>
    <p class="sub" style="margin:8px 0 0">
      Source: <a href="https://open-meteo.com/" style="color:var(--acc)">Open-Meteo</a> (CC BY 4.0).
      Air quality values are CAMS Global modelled estimates (~45 km resolution), not a local physical sensor or Indian CPCB reading.
    </p>
  </div>

  <div class="card">
    <h2>Alarms</h2>
    <div id="alarmList"></div>
    <div class="row" style="margin-top:10px">
      <select id="alIdx"><option value="0">Slot 1</option><option value="1">Slot 2</option><option value="2">Slot 3</option><option value="3">Slot 4</option><option value="4">Slot 5</option><option value="5">Slot 6</option></select>
      <input id="alHour" type="number" min="0" max="23" value="7" style="width:66px">
      <input id="alMin" type="number" min="0" max="59" value="0" style="width:66px">
      <select id="alDays"><option value="0">Once</option><option value="127">Daily</option><option value="62">Mon-Fri</option><option value="65">Weekend</option></select>
      <input id="alLabel" type="text" maxlength="16" placeholder="Label" value="Alarm" style="width:120px">
      <button onclick="saveAlarm(true)">Save/Enable</button>
      <button class="sec" onclick="saveAlarm(false)">Disable</button>
    </div>
    <div class="row" style="margin-top:8px">
      <button class="sec" onclick="postCmd('/api/alarm/snooze')">Snooze Active</button>
      <button class="sec" onclick="postCmd('/api/alarm/dismiss')">Dismiss Active</button>
    </div>
  </div>

  <div class="card">
    <h2>System</h2>
    <div class="kv" id="sysGrid"></div>
    <p class="sub" style="margin:8px 0">Wi-Fi credentials are configured exclusively on the device OLED via the 3-button keyboard.</p>
    <div class="row">
      <button class="sec" onclick="refreshAll()">Refresh</button>
      <button class="warn" onclick="rebootDev()">Safe Reboot</button>
    </div>
    <p class="sub" style="margin:8px 0 0">Security notice: This local HTTP dashboard is for a trusted private Wi-Fi network only. Never expose it to the public internet.</p>
  </div>
</div>

<script>
const pinEl=document.getElementById('localPin');
pinEl.value=sessionStorage.getItem('wisperPin')||'';
function savePin(){sessionStorage.setItem('wisperPin',pinEl.value);refreshAll();}
function hdrs(json){
  const h={'X-Wisper-Pin':pinEl.value||''};
  if(json)h['Content-Type']='application/json';
  return h;
}
async function getJson(u){const r=await fetch(u,{headers:hdrs(false)});if(!r.ok){const j=await r.json().catch(()=>({}));throw new Error(j.error||r.status);}return r.json();}
async function postJson(u,b){const r=await fetch(u,{method:'POST',headers:hdrs(true),body:JSON.stringify(b)});return r.json();}
async function postCmd(u){
  const r=await fetch(u,{method:'POST',headers:hdrs(false)});
  if(!r.ok){const j=await r.json().catch(()=>({}));alert(j.error||'Action failed');return;}
  setTimeout(refreshAll,600);
}

async function submitAsk(){
  const q=document.getElementById('qInput').value.trim();
  if(!q)return;
  const btn=document.getElementById('askBtn');
  btn.disabled=true;
  document.getElementById('askState').textContent='Submitting...';
  try{
    const res=await postJson('/api/ask',{question:q});
    if(res.error){document.getElementById('askState').textContent=res.error;btn.disabled=false;return;}
    pollAsk();
  }catch(e){document.getElementById('askState').textContent='Request failed';btn.disabled=false;}
}

async function pollAsk(){
  try{
    const s=await getJson('/api/ask/status');
    document.getElementById('askState').textContent=s.state+(s.error?': '+s.error:'');
    const ans=document.getElementById('askAns');
    if(s.answer){ans.style.display='block';ans.textContent=s.answer;}
    if(s.state==='THINKING'){setTimeout(pollAsk,1000);}
    else{document.getElementById('askBtn').disabled=false;}
  }catch(e){document.getElementById('askBtn').disabled=false;}
}

async function saveAlarm(en){
  const r=await postJson('/api/alarms',{
    index:+document.getElementById('alIdx').value,
    hour:+document.getElementById('alHour').value,
    minute:+document.getElementById('alMin').value,
    daysMask:+document.getElementById('alDays').value,
    label:document.getElementById('alLabel').value||'Alarm',
    enabled:en
  });
  if(r.error){alert(r.error);return;}
  refreshAll();
}

async function rebootDev(){
  if(!confirm('Reboot Wisper now?'))return;
  await postCmd('/api/system/reboot');
}

async function refreshAll(){
  try{
    const st=await getJson('/api/status');
    document.getElementById('hdrStatus').textContent=
      `${st.deviceName} v${st.firmware} | ${st.time} (${st.date}) | Wi-Fi: ${st.ssid||'Offline'} (${st.rssi} dBm)`;
    document.getElementById('sysGrid').innerHTML=
      `<div>IP: ${st.ip}</div><div>Free Heap: ${st.freeHeap} B</div><div>Frag: ${st.heapFrag}%</div>`+
      `<div>LittleFS: ${st.fsUsedKB}/${st.fsTotalKB} KB</div><div>Certs: ${st.certCount}</div><div>Uptime: ${st.uptimeSec}s</div>`;

    const wx=st.weather;
    document.getElementById('wxGrid').innerHTML=wx.valid?
      `<div>Temp: ${wx.tempC.toFixed(1)} °C</div><div>Feels: ${wx.feelsLikeC.toFixed(1)} °C</div>`+
      `<div>Humidity: ${wx.humidity}%</div><div>Wind: ${wx.windKmh.toFixed(1)} km/h</div>`+
      `<div>EU AQI: ${wx.euAqi}</div><div>US AQI: ${wx.usAqi}</div>`+
      `<div>PM2.5: ${wx.pm25.toFixed(1)} µg/m³</div><div>PM10: ${wx.pm10.toFixed(1)} µg/m³</div>`
      :`<div>Unavailable (${wx.lastError||'waiting'})</div>`;

    const al=await getJson('/api/alarms');
    document.getElementById('alarmList').innerHTML=(al.items||[]).map((a,i)=>
      `<div class="alarm-item"><span>#${i+1} ${String(a.hour).padStart(2,'0')}:${String(a.minute).padStart(2,'0')} — ${a.label}</span>`+
      `<span class="${a.enabled?'ok':'sub'}">${a.enabled?'ON':'OFF'}</span></div>`).join('');
  }catch(e){
    document.getElementById('hdrStatus').textContent='Locked: '+e.message;
    document.getElementById('askAns').style.display='none';
  }
}
refreshAll();
setInterval(refreshAll,15000);
</script>
</body>
</html>)rawliteral";
