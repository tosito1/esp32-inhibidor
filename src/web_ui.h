#pragma once
#include <pgmspace.h>

// Interfaz web ligera 100% offline (sin CDNs) con 5 módulos de análisis RF
static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>ESP32-S3 RF Lab</title>
<style>
  :root{--bg:#0b0f17;--card:#131a26;--border:#243044;--txt:#e6edf7;--muted:#8b9bb4;--ok:#22c55e;--err:#ef4444;--acc:#38bdf8;--warn:#f59e0b}
  *{box-sizing:border-box;margin:0;padding:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
  body{background:var(--bg);color:var(--txt);padding:12px;max-width:820px;margin:0 auto;line-height:1.4}
  header{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-bottom:12px;flex-wrap:wrap}
  h1{font-size:1.15rem;font-weight:700;letter-spacing:.3px}
  .badge{font-size:.72rem;font-weight:700;padding:4px 8px;border-radius:999px;background:#102a1d;color:var(--ok);border:1px solid #1e4d34}
  .tabs{display:grid;grid-template-columns:repeat(6,1fr);gap:6px;margin-bottom:12px}
  @media(max-width:600px){.tabs{grid-template-columns:repeat(3,1fr)}}
  .tab{background:var(--card);border:1px solid var(--border);color:var(--muted);padding:9px 5px;border-radius:10px;font-size:.78rem;font-weight:600;cursor:pointer;text-align:center}
  .tab.active{background:#16263b;border-color:var(--acc);color:var(--txt)}
  .panel{display:none}
  .panel.active{display:block}
  .card{background:var(--card);border:1px solid var(--border);border-radius:12px;padding:12px;margin-bottom:12px}
  .card h2{font-size:.95rem;margin-bottom:8px;display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap}
  .row{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #1c2536;font-size:.85rem;gap:8px}
  .row:last-child{border-bottom:none}
  .pill{padding:2px 8px;border-radius:999px;font-size:.73rem;font-weight:700;white-space:nowrap}
  .pill.ok{background:#102a1d;color:var(--ok)}
  .pill.err{background:#2d1215;color:var(--err)}
  .pill.warn{background:#3b2606;color:var(--warn)}
  .pill.info{background:#0c253a;color:var(--acc)}
  .sub{color:var(--muted);font-size:.75rem}
  .btns{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
  button{background:#1e293b;color:var(--txt);border:1px solid var(--border);padding:8px 12px;border-radius:8px;font-size:.82rem;font-weight:600;cursor:pointer}
  button:active{transform:scale(.98)}
  button.primary{background:#0284c7;border-color:#0ea5e9;color:#fff}
  button.warn{background:#78350f;border-color:#d97706;color:#fef3c7}
  .grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:8px 0}
  .metric{background:#0d131f;border:1px solid var(--border);border-radius:10px;padding:8px;text-align:center}
  .metric .val{font-size:1.12rem;font-weight:800;color:var(--acc)}
  .metric .lbl{font-size:.71rem;color:var(--muted)}
  canvas{width:100%;height:190px;background:#080c14;border:1px solid var(--border);border-radius:10px;display:block;margin-top:8px}
  .freq-bar{display:flex;gap:6px;align-items:center;margin-top:8px;flex-wrap:wrap}
  input[type=number],input[type=range]{background:#0d131f;color:var(--txt);border:1px solid var(--border);border-radius:8px;padding:7px 10px;font-size:.86rem}
  input[type=number]{width:105px}
  .ant-grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-top:8px}
  .ant-box{background:#0d131f;border:1px solid var(--border);border-radius:10px;padding:8px}
  .ant-box.best{border-color:var(--ok);background:#0c2017}
  .note{font-size:.78rem;color:var(--muted);background:#0d131f;border-left:3px solid var(--warn);padding:8px 10px;border-radius:6px;margin-top:8px}
</style>
</head>
<body>
<header>
  <h1>ESP32-S3 RF Lab</h1>
  <span class="badge">MODO ANÁLISIS (SOLO RX)</span>
</header>

<div class="tabs">
  <div class="tab active" onclick="showTab('diag',this)">1. SPI</div>
  <div class="tab" onclick="showTab('spec',this)">2. 2.4G</div>
  <div class="tab" onclick="showTab('subghz',this)">3. Sub-GHz</div>
  <div class="tab" onclick="showTab('wifi',this)">4. Wi-Fi</div>
  <div class="tab" onclick="showTab('ble',this)">5. BLE</div>
  <div class="tab" onclick="showTab('csi',this)">6. Presencia</div>
</div>

<!-- TAB 1: DIAGNÓSTICO SPI -->
<section id="tab-diag" class="panel active">
  <div class="card">
    <h2>Estado del Bus SPI <span class="sub" id="diagTime">--</span></h2>
    <div id="hwList"><div class="sub">Consultando módulos...</div></div>
    <div class="btns">
      <button class="primary" onclick="rescanHw()">Re-escanear bus SPI</button>
    </div>
    <div class="note">
      CC1101 estrictamente a <b>3.3 V</b>. Adaptadores YL-105 de los NRF24 a <b>5 V</b> (<code>5Vin</code> con puente <code>IN-OUT</code> soldado).
    </div>
  </div>
</section>

<!-- TAB 2: ANALIZADOR 2.4 GHz + WATERFALL + MONITOR DE CANAL FIJO -->
<section id="tab-spec" class="panel">
  <div class="card">
    <h2>Espectro 2.4 GHz (NRF24) <span class="sub" id="specInfo">--</span></h2>
    <div class="grid3">
      <div class="metric"><div class="val" id="specPeakMhz">--</div><div class="lbl">Pico más activo</div></div>
      <div class="metric"><div class="val" id="specBestWifi" style="color:var(--ok)">--</div><div class="lbl">Wi-Fi más libre</div></div>
      <div class="metric"><div class="val" id="specLoad" style="color:var(--warn)">--</div><div class="lbl">Actividad banda</div></div>
    </div>
    <canvas id="specCanvas" width="680" height="190"></canvas>
    <div class="sub" style="margin-top:8px">Cascada (Waterfall) 2400–2525 MHz en tiempo real:</div>
    <canvas id="wfCanvas" width="680" height="150"></canvas>
    <div class="btns">
      <button class="primary" id="btnSpecToggle" onclick="toggleSpectrum()">Pausar</button>
      <button onclick="resetSpecPeak()">Reiniciar pico</button>
      <button onclick="exportSpecCsv()">Exportar CSV</button>
    </div>
  </div>

  <div class="card">
    <h2>Monitor de Canal Fijo (Osciloscopio 2.4G) <span class="sub" id="chMonLabel">Inactivo</span></h2>
    <div class="freq-bar">
      <label class="sub">Canal (0–125):</label>
      <input type="number" id="chMonInput" min="0" max="125" value="37">
      <button class="primary" id="btnChMon" onclick="toggleChMon()">Activar monitor</button>
      <button onclick="setChPreset(12)">Wi-Fi 1 (2412)</button>
      <button onclick="setChPreset(37)">Wi-Fi 6 (2437)</button>
      <button onclick="setChPreset(62)">Wi-Fi 11 (2462)</button>
    </div>
    <div class="grid3">
      <div class="metric"><div class="val" id="chMonDuty">--</div><div class="lbl">Ocupación (%)</div></div>
      <div class="metric"><div class="val" id="chMonPeak" style="color:var(--warn)">--</div><div class="lbl">Pico (%)</div></div>
      <div class="metric"><div class="val" id="chMonHits" style="color:var(--ok)">--</div><div class="lbl">Ráfagas</div></div>
    </div>
    <canvas id="chMonCanvas" width="680" height="140"></canvas>
  </div>
</section>

<!-- TAB 3: SUB-GHZ CC1101 -->
<section id="tab-subghz" class="panel">
  <div class="card">
    <h2>CC1101 Sub-GHz (Solo RX) <span class="sub" id="ccState">--</span></h2>
    <div class="grid3">
      <div class="metric"><div class="val" id="rssiNow">--</div><div class="lbl">Actual (dBm)</div></div>
      <div class="metric"><div class="val" id="rssiPeak" style="color:var(--ok)">--</div><div class="lbl">Pico Máx (dBm)</div></div>
      <div class="metric"><div class="val" id="rssiMin" style="color:var(--muted)">--</div><div class="lbl">Suelo (dBm)</div></div>
    </div>
    <canvas id="rssiCanvas" width="680" height="170"></canvas>
    <div class="freq-bar">
      <input type="number" id="freqInput" step="0.01" min="300" max="928" value="433.92">
      <button class="primary" onclick="setFreq(document.getElementById('freqInput').value)">Sintonizar MHz</button>
      <button class="warn" onclick="autoScanSubGhz()">Auto-detectar ISM</button>
      <button onclick="resetCcPeak()">Reiniciar pico</button>
    </div>
    <div class="btns">
      <button onclick="setFreq(315.00)">315.00 MHz</button>
      <button onclick="setFreq(433.42)">433.42 MHz</button>
      <button onclick="setFreq(433.92)">433.92 MHz</button>
      <button onclick="setFreq(868.35)">868.35 MHz</button>
    </div>
  </div>

  <div class="card">
    <h2>Comparador de las 4 antenas cortas</h2>
    <div class="sub">Prueba cada antena corta en el CC1101 (RX) pulsando un mando 433 MHz a distancia fija y guarda su pico RSSI.</div>
    <div class="ant-grid" id="antGrid"></div>
    <div class="btns"><button onclick="clearAntennas()">Limpiar tabla</button></div>
  </div>
</section>

<!-- TAB 4: ESCÁNER WI-FI + PACKET MONITOR + DEAUTH DETECTOR (IDS) -->
<section id="tab-wifi" class="panel">
  <div class="card" id="pktMonCard">
    <h2>Packet Monitor & Deauth Detector (IDS) <span class="sub" id="pktMonState">Inactivo</span></h2>
    <div class="grid3">
      <div class="metric"><div class="val" id="pmPps">0</div><div class="lbl">Paquetes / s</div></div>
      <div class="metric"><div class="val" id="pmDeauth" style="color:var(--ok)">0</div><div class="lbl">Tramas Deauth</div></div>
      <div class="metric"><div class="val" id="pmBeacons" style="color:var(--muted)">0</div><div class="lbl">Beacons / Probes</div></div>
    </div>
    <canvas id="pktMonCanvas" width="680" height="120" style="height:120px"></canvas>
    <div class="btns">
      <button class="primary" id="btnPktMon" onclick="togglePktMon()">Activar Packet Monitor</button>
      <button onclick="resetPktMon()">Reiniciar contadores</button>
    </div>
    <div class="note">
      Escucha pasiva en el canal Wi-Fi actual (sin cortar la sesión web). Si las tramas <b>Deauth</b> suben bruscamente, indica un posible ataque de desautenticación cercano.
    </div>
  </div>

  <div class="card">
    <h2>Escáner & Auditoría Wi-Fi (2.4 GHz) <span class="sub" id="wifiMeta">Listo</span></h2>
    <div class="btns" style="margin-bottom:8px">
      <button class="primary" onclick="scanWifi()">Escanear redes Wi-Fi</button>
      <button onclick="exportWifiCsv()">Exportar CSV</button>
    </div>
    <div class="sub">Distribución de APs por canal Wi-Fi (1–13):</div>
    <canvas id="wifiChCanvas" width="680" height="120" style="height:120px;margin-bottom:10px"></canvas>
    <div id="wifiList"><div class="sub">Pulsa "Escanear redes Wi-Fi" para buscar puntos de acceso cercanos y detectar redes abiertas o SSIDs duplicados.</div></div>
  </div>
</section>

<!-- TAB 5: ESCÁNER BLE PASIVO + TRACKERS + BUSCADOR DE SEÑAL -->
<section id="tab-ble" class="panel">
  <div class="card" id="bleTrackerCard" style="display:none;border-color:var(--acc)">
    <h2>Buscador BLE ("Frío / Caliente") <span class="sub" id="trackMac">--</span></h2>
    <div class="grid3">
      <div class="metric"><div class="val" id="trackRssi">--</div><div class="lbl">RSSI (dBm)</div></div>
      <div class="metric"><div class="val" id="trackProx" style="color:var(--ok)">--</div><div class="lbl">Proximidad</div></div>
      <div class="metric"><div class="val" id="trackPeak" style="color:var(--warn)">--</div><div class="lbl">Más cerca</div></div>
    </div>
    <canvas id="bleTrackCanvas" width="680" height="130" style="height:130px"></canvas>
    <div class="btns"><button class="warn" onclick="stopBleTrack()">Detener buscador</button></div>
  </div>

  <div class="card">
    <h2>Escáner BLE Pasivo & Fabricantes <span class="sub" id="bleMeta">Listo</span></h2>
    <div class="btns" style="margin-bottom:8px">
      <button class="primary" id="btnBleScan" onclick="scanBle()">Escanear BLE (3 s)</button>
      <button onclick="exportBleCsv()">Exportar CSV</button>
    </div>
    <div id="bleList"><div class="sub">Pulsa "Escanear BLE" para detectar dispositivos cercanos, su fabricante (Apple, Samsung, Xiaomi, Google...) y trackers (AirTag / Tile / SmartTag).</div></div>
  </div>
</section>

<!-- TAB 6: DETECTOR DE PRESENCIA / MOVIMIENTO WI-FI CSI -->
<section id="tab-csi" class="panel">
  <div class="card" id="csiCard">
    <h2>Detector de Presencia Wi-Fi CSI <span class="sub" id="csiMeta">Inactivo</span></h2>
    <div id="csiBanner" style="padding:12px;border-radius:10px;text-align:center;font-weight:800;font-size:1rem;background:#0d131f;border:1px solid var(--border);margin-bottom:10px">
      PULSA "ACTIVAR DETECTOR CSI"
    </div>
    <div class="grid3">
      <div class="metric"><div class="val" id="csiScore">0</div><div class="lbl">Movimiento (0–100)</div></div>
      <div class="metric"><div class="val" id="csiActivity" style="color:var(--ok);font-size:.95rem">Quieto</div><div class="lbl">Actividad estimada</div></div>
      <div class="metric"><div class="val" id="csiPkts" style="color:var(--muted)">0</div><div class="lbl">Tramas CSI</div></div>
    </div>
    <div class="sub">Radar Visual de Sala (Zona de Fresnel Router ↔ ESP32-S3 en tiempo real):</div>
    <canvas id="csiRadarCanvas" width="680" height="250" style="height:250px"></canvas>
    <div class="sub" style="margin-top:8px">Mapa de Calor CSI — Espectrograma de personas moviéndose (52 subportadoras × tiempo):</div>
    <canvas id="csiHeatCanvas" width="680" height="170" style="height:170px"></canvas>
    <div class="sub" style="margin-top:8px">Espectro de Frecuencia del Movimiento (DFT en Hz — respiración / caminar / gestos):</div>
    <canvas id="csiFftCanvas" width="680" height="130" style="height:130px"></canvas>
    <div class="sub" style="margin-top:8px">Historial de movimiento CSI (línea discontinua = umbral):</div>
    <canvas id="csiHistCanvas" width="680" height="120" style="height:120px"></canvas>
    <div class="freq-bar">
      <button class="primary" id="btnCsiToggle" onclick="toggleCsi()">Activar detector CSI</button>
      <button onclick="calibrateCsi()">Calibrar sala vacía</button>
      <label class="sub">Umbral: <b id="csiThrVal">22</b></label>
      <input type="range" id="csiThr" min="5" max="80" value="22" onchange="setCsiThr(this.value)" oninput="document.getElementById('csiThrVal').textContent=this.value">
    </div>
    <div class="note">
      El <b>Mapa de Calor</b> muestra en tiempo real qué subportadoras Wi-Fi se perturban al moverse una persona (oscuro = quieto, azul→amarillo→rojo = onda de movimiento). El <b>Espectro DFT</b> separa movimientos lentos, pasos y gestos rápidos.
    </div>
  </div>
</section>

<script>
let currentTab = 'diag';
let specRunning = true;
let chMonActive = false;
let lastSpecData = null;
let lastPeakRssi = -120;
const rssiHist = new Array(120).fill(-110);
const chMonHist = new Array(120).fill(0);
const antScores = [null, null, null, null];
const antNames = ['Antena corta #1', 'Antena corta #2', 'Antena corta #3', 'Antena corta #4'];

function showTab(name, el) {
  currentTab = name;
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  document.querySelectorAll('.panel').forEach(p => p.classList.remove('active'));
  el.classList.add('active');
  document.getElementById('tab-' + name).classList.add('active');
  if (name === 'wifi') fetchWifi();
  if (name === 'ble') fetchBle();
}

async function fetchStatus() {
  try {
    const r = await fetch('/api/status');
    const d = await r.json();
    specRunning = d.spectrumRunning;
    document.getElementById('btnSpecToggle').textContent = specRunning ? 'Pausar' : 'Reanudar';
    document.getElementById('diagTime').textContent = new Date().toLocaleTimeString();

    let html = '';
    d.nrf.forEach(n => {
      const cls = n.ok ? 'ok' : 'err';
      const txt = n.ok ? (n.plus ? 'OK (nRF24L01+)' : 'OK (nRF24L01)') : 'NO RESPONDE';
      html += `<div class="row"><div><b>${n.label}</b><div class="sub">CE: GPIO ${n.ce} · CSN: GPIO ${n.csn}</div></div><span class="pill ${cls}">${txt}</span></div>`;
    });
    const ccCls = d.cc1101.ok ? 'ok' : 'err';
    const ccTxt = d.cc1101.ok ? `OK (${d.cc1101.freq.toFixed(2)} MHz)` : 'NO RESPONDE';
    html += `<div class="row"><div><b>CC1101 Sub-GHz (3.3 V)</b><div class="sub">CSN: GPIO 10 · GDO0: GPIO 2 · GDO2: GPIO 1</div></div><span class="pill ${ccCls}">${ccTxt}</span></div>`;
    document.getElementById('hwList').innerHTML = html;
  } catch (e) {}
}

async function rescanHw() {
  await fetch('/api/rescan', {method: 'POST'});
  fetchStatus();
}

// --- 2.4 GHz Espectro + Waterfall + Monitor de canal fijo ---
async function fetchSpectrum() {
  if (currentTab !== 'spec') return;
  try {
    if (chMonActive) {
      const r = await fetch('/api/channel');
      const d = await r.json();
      document.getElementById('chMonLabel').textContent = `${d.mhz} MHz (Ch ${d.ch})`;
      document.getElementById('chMonDuty').textContent = d.duty + '%';
      document.getElementById('chMonPeak').textContent = d.peak + '%';
      document.getElementById('chMonHits').textContent = d.hits;
      chMonHist.push(d.duty);
      if (chMonHist.length > 120) chMonHist.shift();
      drawChMon();
      return;
    }
    const r = await fetch('/api/spectrum');
    const d = await r.json();
    lastSpecData = d;
    document.getElementById('specInfo').textContent = `${d.activeNrf} NRF activos · ${d.sweeps} barridos`;
    drawSpectrum(d.cur, d.peak);
    drawWaterfall(d.cur);
    updateSpecStats(d.cur, d.peak);
  } catch (e) {}
}

function drawSpectrum(cur, peak) {
  const c = document.getElementById('specCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  const n = cur.length || 126, barW = w / n;
  ctx.strokeStyle = '#1f2937'; ctx.fillStyle = '#94a3b8'; ctx.font = '11px monospace';
  [{idx:12,lbl:'WiFi 1'},{idx:37,lbl:'WiFi 6'},{idx:62,lbl:'WiFi 11'},{idx:80,lbl:'2480'}].forEach(m => {
    const x = m.idx * barW;
    ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h - 18); ctx.stroke();
    ctx.fillText(m.lbl, x + 3, 13);
  });
  for (let i = 0; i < n; i++) {
    const bh = (cur[i] / 100) * (h - 24);
    ctx.fillStyle = '#0ea5e9';
    ctx.fillRect(i * barW, h - 18 - bh, Math.max(1.5, barW - 1), bh);
  }
  ctx.strokeStyle = '#f59e0b'; ctx.lineWidth = 1.6; ctx.beginPath();
  for (let i = 0; i < n; i++) {
    const x = i * barW + barW * 0.5, y = h - 18 - (peak[i] / 100) * (h - 24);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.stroke();
  ctx.fillStyle = '#64748b';
  ctx.fillText('2400 MHz', 4, h - 4);
  ctx.fillText('2462 MHz', w * 0.46, h - 4);
  ctx.fillText('2525 MHz', w - 58, h - 4);
}

function heatColor(v) {
  if (v <= 0) return '#080c14';
  if (v < 25) return `rgb(10,${30 + v * 4},${80 + v * 5})`;
  if (v < 60) return `rgb(${(v - 25) * 6},${140 + (v - 25) * 3},${200 - (v - 25) * 4})`;
  return `rgb(245,${Math.max(40, 220 - (v - 60) * 4)},30)`;
}

function drawWaterfall(cur) {
  const c = document.getElementById('wfCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.drawImage(c, 0, 0, w, h - 3, 0, 3, w, h - 3);
  const n = cur.length || 126, bw = w / n;
  for (let i = 0; i < n; i++) {
    ctx.fillStyle = heatColor(cur[i]);
    ctx.fillRect(i * bw, 0, Math.ceil(bw), 3);
  }
}

function updateSpecStats(cur, peak) {
  let maxVal = -1, maxCh = 0, sum = 0;
  for (let i = 0; i < cur.length; i++) {
    sum += cur[i];
    if (cur[i] > maxVal) { maxVal = cur[i]; maxCh = i; }
  }
  document.getElementById('specPeakMhz').textContent = maxVal > 0 ? `${2400 + maxCh} MHz` : 'Silencio';
  document.getElementById('specLoad').textContent = `${Math.round(sum / (cur.length || 1))}%`;
  const wifiChs = [{ch:1, c:12}, {ch:6, c:37}, {ch:11, c:62}];
  let best = wifiChs[0], bestScore = 1e9;
  wifiChs.forEach(w => {
    let s = 0;
    for (let i = Math.max(0, w.c - 10); i <= Math.min(125, w.c + 10); i++) s += (cur[i] + peak[i] * 0.3);
    if (s < bestScore) { bestScore = s; best = w; }
  });
  document.getElementById('specBestWifi').textContent = `Canal ${best.ch}`;
}

function drawChMon() {
  const c = document.getElementById('chMonCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  ctx.strokeStyle = '#22c55e'; ctx.lineWidth = 2; ctx.beginPath();
  chMonHist.forEach((v, i) => {
    const x = (i / (chMonHist.length - 1)) * w;
    const y = h - 8 - (v / 100) * (h - 16);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
}

async function toggleChMon() {
  chMonActive = !chMonActive;
  const ch = parseInt(document.getElementById('chMonInput').value || '37', 10);
  await fetch(`/api/channel?active=${chMonActive ? 1 : 0}&ch=${ch}`, {method: 'POST'});
  document.getElementById('btnChMon').textContent = chMonActive ? 'Detener monitor' : 'Activar monitor';
  if (!chMonActive) document.getElementById('chMonLabel').textContent = 'Inactivo';
  chMonHist.fill(0);
}

async function setChPreset(ch) {
  document.getElementById('chMonInput').value = ch;
  chMonActive = true;
  await fetch(`/api/channel?active=1&ch=${ch}`, {method: 'POST'});
  document.getElementById('btnChMon').textContent = 'Detener monitor';
  chMonHist.fill(0);
}

async function toggleSpectrum() {
  specRunning = !specRunning;
  await fetch('/api/spectrum/state?run=' + (specRunning ? '1' : '0'), {method: 'POST'});
  document.getElementById('btnSpecToggle').textContent = specRunning ? 'Pausar' : 'Reanudar';
}

async function resetSpecPeak() {
  await fetch('/api/spectrum/reset', {method: 'POST'});
}

function exportSpecCsv() {
  if (!lastSpecData) return;
  let csv = 'channel,freq_mhz,current,peak\n';
  for (let i = 0; i < lastSpecData.cur.length; i++) {
    csv += `${i},${2400 + i},${lastSpecData.cur[i]},${lastSpecData.peak[i]}\n`;
  }
  const blob = new Blob([csv], {type: 'text/csv'});
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = `espectro_24ghz_${Date.now()}.csv`;
  a.click();
}

// --- Sub-GHz CC1101 ---
async function fetchCc1101() {
  if (currentTab !== 'subghz') return;
  try {
    const r = await fetch('/api/cc1101');
    const d = await r.json();
    document.getElementById('ccState').textContent = d.ok ? `${d.freq.toFixed(2)} MHz · RX` : 'Sin conexión SPI';
    document.getElementById('rssiNow').textContent = d.ok ? d.rssi : '--';
    document.getElementById('rssiPeak').textContent = d.ok ? d.peak : '--';
    document.getElementById('rssiMin').textContent = d.ok ? d.min : '--';
    if (d.ok) {
      lastPeakRssi = d.peak;
      rssiHist.push(d.rssi);
      if (rssiHist.length > 120) rssiHist.shift();
      drawRssi();
    }
  } catch (e) {}
}

function drawRssi() {
  const c = document.getElementById('rssiCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  ctx.strokeStyle = '#1b2436'; ctx.fillStyle = '#64748b'; ctx.font = '11px monospace';
  [-30, -50, -70, -90, -110].forEach(dbm => {
    const y = h - ((dbm + 115) / 95) * h;
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
    ctx.fillText(dbm + ' dBm', 6, y - 3);
  });
  ctx.strokeStyle = '#38bdf8'; ctx.lineWidth = 2.2; ctx.beginPath();
  rssiHist.forEach((v, i) => {
    const clamped = Math.max(-115, Math.min(-20, v));
    const x = (i / (rssiHist.length - 1)) * w;
    const y = h - ((clamped + 115) / 95) * h;
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
}

async function setFreq(mhz) {
  document.getElementById('freqInput').value = mhz;
  await fetch('/api/cc1101/freq?mhz=' + encodeURIComponent(mhz), {method: 'POST'});
  rssiHist.fill(-110);
}

async function autoScanSubGhz() {
  const r = await fetch('/api/cc1101/autoscan', {method: 'POST'});
  const d = await r.json();
  document.getElementById('freqInput').value = d.freq.toFixed(2);
  rssiHist.fill(-110);
}

async function resetCcPeak() {
  await fetch('/api/cc1101/reset', {method: 'POST'});
  rssiHist.fill(-110);
}

function renderAntennas() {
  let bestIdx = -1, bestVal = -999;
  antScores.forEach((v, i) => { if (v !== null && v > bestVal) { bestVal = v; bestIdx = i; } });
  let html = '';
  antNames.forEach((name, i) => {
    const isBest = (i === bestIdx);
    const valTxt = antScores[i] !== null ? `${antScores[i]} dBm` : 'Sin medir';
    html += `<div class="ant-box ${isBest ? 'best' : ''}">
      <div style="font-size:.82rem;font-weight:700">${name} ${isBest ? '★' : ''}</div>
      <div style="font-size:1.05rem;font-weight:800;margin:4px 0;color:${isBest ? 'var(--ok)' : 'var(--acc)'}">${valTxt}</div>
      <button style="width:100%;padding:6px" onclick="saveAnt(${i})">Guardar pico</button>
    </div>`;
  });
  document.getElementById('antGrid').innerHTML = html;
}
function saveAnt(i) { antScores[i] = lastPeakRssi; renderAntennas(); }
function clearAntennas() { for (let i = 0; i < 4; i++) antScores[i] = null; renderAntennas(); }

// --- Wi-Fi Scanner + Auditoría + Packet Monitor / Deauth Detector ---
let lastWifiNets = [];
let lastBleDevs = [];
let pktMonActive = false;
const ppsHist = new Array(80).fill(0);
let trackingMac = null;
let trackingTimer = null;
let trackPeakRssi = -120;
const trackHist = new Array(60).fill(-110);

async function togglePktMon() {
  pktMonActive = !pktMonActive;
  const r = await fetch('/api/wifi/pktmon?active=' + (pktMonActive ? '1' : '0'), {method: 'POST'});
  updatePktMonUi(await r.json());
}

async function resetPktMon() {
  ppsHist.fill(0);
  const r = await fetch('/api/wifi/pktmon?reset=1', {method: 'POST'});
  updatePktMonUi(await r.json());
}

async function fetchPktMon() {
  if (currentTab !== 'wifi' || !pktMonActive) return;
  try {
    const r = await fetch('/api/wifi/pktmon');
    updatePktMonUi(await r.json());
  } catch (e) {}
}

function updatePktMonUi(d) {
  pktMonActive = d.active;
  document.getElementById('btnPktMon').textContent = d.active ? 'Detener Packet Monitor' : 'Activar Packet Monitor';
  document.getElementById('pktMonState').textContent = d.active ? `Canal ${d.ch} · Activo` : 'Inactivo';
  document.getElementById('pmPps').textContent = d.pps;
  document.getElementById('pmBeacons').textContent = `${d.beacons}/${d.probes}`;
  const deEl = document.getElementById('pmDeauth');
  deEl.textContent = d.deauth;
  deEl.style.color = d.deauth > 5 ? 'var(--err)' : (d.deauth > 0 ? 'var(--warn)' : 'var(--ok)');
  document.getElementById('pktMonCard').style.borderColor = d.deauth > 5 ? 'var(--err)' : 'var(--border)';
  if (d.active) {
    ppsHist.push(d.pps);
    if (ppsHist.length > 80) ppsHist.shift();
    drawPktMon();
  }
}

function drawPktMon() {
  const c = document.getElementById('pktMonCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  const maxP = Math.max(20, ...ppsHist);
  ctx.strokeStyle = '#38bdf8'; ctx.lineWidth = 2; ctx.beginPath();
  ppsHist.forEach((v, i) => {
    const x = (i / (ppsHist.length - 1)) * w;
    const y = h - 8 - (v / maxP) * (h - 16);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
}

async function scanWifi() {
  document.getElementById('wifiMeta').textContent = 'Escaneando...';
  await fetch('/api/wifi/scan', {method: 'POST'});
  setTimeout(pollWifi, 1200);
}

async function pollWifi() {
  const d = await fetchWifi();
  if (d && d.scanning) setTimeout(pollWifi, 800);
}

function drawWifiChannels(nets) {
  const c = document.getElementById('wifiChCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  const counts = new Array(14).fill(0);
  nets.forEach(n => { if (n.ch >= 1 && n.ch <= 13) counts[n.ch]++; });
  const maxC = Math.max(1, ...counts);
  const bw = w / 13;
  ctx.font = '11px monospace';
  for (let ch = 1; ch <= 13; ch++) {
    const x = (ch - 1) * bw;
    const bh = (counts[ch] / maxC) * (h - 28);
    ctx.fillStyle = counts[ch] >= 3 ? '#f59e0b' : '#38bdf8';
    ctx.fillRect(x + 8, h - 18 - bh, bw - 16, bh);
    ctx.fillStyle = '#94a3b8';
    ctx.fillText('C' + ch, x + bw * 0.3, h - 4);
    if (counts[ch] > 0) ctx.fillText(String(counts[ch]), x + bw * 0.4, h - 22 - bh);
  }
}

async function fetchWifi() {
  try {
    const r = await fetch('/api/wifi');
    const d = await r.json();
    lastWifiNets = d.nets || [];
    document.getElementById('wifiMeta').textContent = d.scanning ? 'Escaneando...' : `${d.count} redes`;
    drawWifiChannels(lastWifiNets);
    if (!lastWifiNets.length) {
      document.getElementById('wifiList').innerHTML = '<div class="sub">Sin resultados aún. Pulsa "Escanear redes Wi-Fi".</div>';
      return d;
    }
    const ssidCounts = {};
    lastWifiNets.forEach(n => { if (n.ssid !== '<Oculta>') ssidCounts[n.ssid] = (ssidCounts[n.ssid] || 0) + 1; });
    let html = '';
    lastWifiNets.forEach(n => {
      const cls = n.rssi > -60 ? 'ok' : (n.rssi > -78 ? 'warn' : 'err');
      let alerts = '';
      if (n.auth === 'OPEN' || n.auth === 'WEP') alerts += `<span class="pill err" style="margin-right:4px">${n.auth}</span>`;
      if (ssidCounts[n.ssid] > 1) alerts += `<span class="pill warn" style="margin-right:4px">SSID x${ssidCounts[n.ssid]}</span>`;
      html += `<div class="row"><div><b>${n.ssid}</b><div class="sub">${n.bssid} · Ch ${n.ch} · ${n.auth}</div></div><div>${alerts}<span class="pill ${cls}">${n.rssi} dBm</span></div></div>`;
    });
    document.getElementById('wifiList').innerHTML = html;
    return d;
  } catch (e) { return null; }
}

function exportWifiCsv() {
  if (!lastWifiNets.length) return;
  let csv = 'ssid,bssid,channel,rssi,auth\n';
  lastWifiNets.forEach(n => { csv += `"${n.ssid}",${n.bssid},${n.ch},${n.rssi},${n.auth}\n`; });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([csv], {type: 'text/csv'}));
  a.download = `wifi_scan_${Date.now()}.csv`;
  a.click();
}

// --- BLE Passive Scanner + Fabricantes + Buscador de señal ---
async function scanBle() {
  stopBleTrack();
  const btn = document.getElementById('btnBleScan');
  btn.disabled = true;
  document.getElementById('bleMeta').textContent = 'Escaneando 3 s...';
  try {
    const r = await fetch('/api/ble/scan', {method: 'POST'});
    renderBle(await r.json());
  } catch (e) {}
  btn.disabled = false;
}

async function fetchBle() {
  try {
    const r = await fetch('/api/ble');
    renderBle(await r.json());
  } catch (e) {}
}

function renderBle(d) {
  lastBleDevs = d.devs || [];
  document.getElementById('bleMeta').textContent = `${d.count} dispositivos`;
  if (!lastBleDevs.length) {
    document.getElementById('bleList').innerHTML = '<div class="sub">Sin dispositivos aún. Pulsa "Escanear BLE (3 s)".</div>';
    return;
  }
  let html = '';
  lastBleDevs.forEach(dev => {
    const vendorHtml = dev.vendor ? `<span class="pill info" style="margin-right:4px">${dev.vendor}</span>` : '';
    const tagHtml = dev.tag ? `<span class="pill warn" style="margin-right:4px">${dev.tag}</span>` : '';
    const cls = dev.rssi > -65 ? 'ok' : (dev.rssi > -82 ? 'info' : 'err');
    html += `<div class="row"><div><b>${dev.name}</b><div class="sub">${dev.mac}</div></div><div style="display:flex;align-items:center;gap:4px;flex-wrap:wrap;justify-content:flex-end">${vendorHtml}${tagHtml}<span class="pill ${cls}">${dev.rssi} dBm</span><button style="padding:4px 8px;font-size:.73rem" onclick="startBleTrack('${dev.mac}')">Rastrear</button></div></div>`;
  });
  document.getElementById('bleList').innerHTML = html;
}

function startBleTrack(mac) {
  stopBleTrack();
  trackingMac = mac;
  trackPeakRssi = -120;
  trackHist.fill(-110);
  document.getElementById('bleTrackerCard').style.display = 'block';
  document.getElementById('trackMac').textContent = mac;
  document.getElementById('trackRssi').textContent = '...';
  document.getElementById('trackProx').textContent = 'Buscando';
  document.getElementById('trackPeak').textContent = '--';
  pollBleTrack();
}

function stopBleTrack() {
  trackingMac = null;
  if (trackingTimer) { clearTimeout(trackingTimer); trackingTimer = null; }
  document.getElementById('bleTrackerCard').style.display = 'none';
}

async function pollBleTrack() {
  if (!trackingMac || currentTab !== 'ble') return;
  try {
    const r = await fetch('/api/ble/track?mac=' + encodeURIComponent(trackingMac), {method: 'POST'});
    const d = await r.json();
    if (d.found) {
      if (d.rssi > trackPeakRssi) trackPeakRssi = d.rssi;
      document.getElementById('trackRssi').textContent = d.rssi;
      document.getElementById('trackPeak').textContent = trackPeakRssi + ' dBm';
      document.getElementById('trackProx').textContent = d.rssi > -55 ? 'Muy cerca' : (d.rssi > -72 ? 'Cerca' : 'Lejos');
      trackHist.push(d.rssi);
    } else {
      document.getElementById('trackProx').textContent = 'Sin señal';
      trackHist.push(-110);
    }
    if (trackHist.length > 60) trackHist.shift();
    drawBleTrack();
  } catch (e) {}
  if (trackingMac) trackingTimer = setTimeout(pollBleTrack, 400);
}

function drawBleTrack() {
  const c = document.getElementById('bleTrackCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  ctx.strokeStyle = '#22c55e'; ctx.lineWidth = 2.4; ctx.beginPath();
  trackHist.forEach((v, i) => {
    const clamped = Math.max(-110, Math.min(-30, v));
    const x = (i / (trackHist.length - 1)) * w;
    const y = h - 8 - ((clamped + 110) / 80) * (h - 16);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
}

function exportBleCsv() {
  if (!lastBleDevs.length) return;
  let csv = 'name,mac,rssi,vendor,tracker_tag\n';
  lastBleDevs.forEach(d => { csv += `"${d.name}",${d.mac},${d.rssi},"${d.vendor}","${d.tag}"\n`; });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([csv], {type: 'text/csv'}));
  a.download = `ble_scan_${Date.now()}.csv`;
  a.click();
}

// --- Detector de Presencia Wi-Fi CSI + Radar Visual 60 FPS ---
let csiActive = false;
let csiLastMotion = false;
let csiTargetScore = 0;
let csiSmoothScore = 0;
let csiLastRssi = -60;
let csiLastDelta = new Array(52).fill(0);
let radarPhase = 0;
const csiHist = new Array(100).fill(0);

function drawHumanIcon(ctx, x, y, scale, alpha, color) {
  ctx.save();
  ctx.translate(x, y);
  ctx.scale(scale, scale);
  ctx.fillStyle = color;
  ctx.globalAlpha = alpha;
  // Cabeza
  ctx.beginPath(); ctx.arc(0, -24, 9, 0, Math.PI * 2); ctx.fill();
  // Torso
  ctx.beginPath();
  ctx.roundRect ? ctx.roundRect(-12, -12, 24, 28, 8) : ctx.fillRect(-12, -12, 24, 28);
  ctx.fill();
  // Piernas
  ctx.fillRect(-10, 14, 8, 22);
  ctx.fillRect(2, 14, 8, 22);
  ctx.restore();
}

function renderRadarLoop() {
  if (currentTab === 'csi') {
    const c = document.getElementById('csiRadarCanvas');
    if (c) {
      const ctx = c.getContext('2d');
      const w = c.width, h = c.height;
      const cy = h * 0.52;
      const rx = 68, ex = w - 68;

      radarPhase += 0.045;
      csiSmoothScore += (csiTargetScore - csiSmoothScore) * 0.14;
      const intensity = Math.min(1, csiSmoothScore / 85);

      ctx.fillStyle = '#060a12';
      ctx.fillRect(0, 0, w, h);

      // Rejilla táctica de la sala
      ctx.strokeStyle = '#111c2d';
      ctx.lineWidth = 1;
      for (let gx = 20; gx < w; gx += 34) {
        ctx.beginPath(); ctx.moveTo(gx, 14); ctx.lineTo(gx, h - 14); ctx.stroke();
      }
      for (let gy = 14; gy < h; gy += 34) {
        ctx.beginPath(); ctx.moveTo(20, gy); ctx.lineTo(w - 20, gy); ctx.stroke();
      }
      ctx.strokeStyle = csiLastMotion ? 'rgba(239,68,68,0.55)' : 'rgba(56,189,248,0.3)';
      ctx.strokeRect(18, 14, w - 36, h - 28);

      // Ondas concéntricas tipo sonar desde Router y ESP32
      for (let r = 0; r < 4; r++) {
        const rad = ((radarPhase * 38 + r * 55) % 220);
        const alpha = Math.max(0, 1 - rad / 220) * (csiActive ? 0.28 : 0.08);
        ctx.strokeStyle = csiLastMotion ? `rgba(245,158,11,${alpha})` : `rgba(56,189,248,${alpha})`;
        ctx.lineWidth = 1.5;
        ctx.beginPath(); ctx.arc(rx, cy, rad, -0.7, 0.7); ctx.stroke();
        ctx.beginPath(); ctx.arc(ex, cy, rad, Math.PI - 0.7, Math.PI + 0.7); ctx.stroke();
      }

      // Zona de Fresnel deformada en vivo por las 52 subportadoras CSI
      const n = csiLastDelta.length || 52;
      for (let layer = -1; layer <= 1; layer++) {
        ctx.beginPath();
        for (let i = 0; i < n; i++) {
          const t = i / (n - 1);
          const x = rx + t * (ex - rx);
          const env = Math.sin(t * Math.PI); // forma elíptica de Fresnel
          const dVal = csiActive ? (csiLastDelta[i] / 100) : 0;
          const wave = Math.sin(t * 14 - radarPhase * 2.2 + layer) * (4 + dVal * 42);
          const y = cy + layer * env * (36 + intensity * 26) + wave * env;
          if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.strokeStyle = csiLastMotion
          ? (layer === 0 ? 'rgba(248,113,113,0.9)' : 'rgba(245,158,11,0.45)')
          : (layer === 0 ? 'rgba(56,189,248,0.85)' : 'rgba(34,197,94,0.35)');
        ctx.lineWidth = layer === 0 ? 2.4 : 1.3;
        ctx.stroke();
      }

      // Calcular centroide espectral para desplazar suavemente el halo en el haz
      let wSum = 0, wPos = 0;
      for (let i = 0; i < n; i++) { wSum += csiLastDelta[i]; wPos += csiLastDelta[i] * i; }
      const centroid = wSum > 10 ? (wPos / wSum) / (n - 1) : 0.5;
      const px = rx + (0.22 + centroid * 0.56) * (ex - rx);
      const py = cy + Math.sin(radarPhase * 1.4) * (6 + intensity * 14);

      // Halo térmico + silueta humana cuando hay movimiento/presencia
      if (csiActive && intensity > 0.12) {
        const haloR = 32 + intensity * 58 + Math.sin(radarPhase * 3) * 6;
        const grad = ctx.createRadialGradient(px, py, 6, px, py, haloR);
        if (csiLastMotion) {
          grad.addColorStop(0, 'rgba(239,68,68,0.75)');
          grad.addColorStop(0.5, 'rgba(245,158,11,0.32)');
          grad.addColorStop(1, 'rgba(239,68,68,0)');
        } else {
          grad.addColorStop(0, 'rgba(56,189,248,0.45)');
          grad.addColorStop(1, 'rgba(56,189,248,0)');
        }
        ctx.fillStyle = grad;
        ctx.beginPath(); ctx.arc(px, py, haloR, 0, Math.PI * 2); ctx.fill();

        if (csiLastMotion) {
          drawHumanIcon(ctx, px, py, 0.85 + intensity * 0.35, 0.92, '#fef08a');
        }
      }

      // Nodo izquierdo: ROUTER
      ctx.fillStyle = '#0ea5e9';
      ctx.beginPath(); ctx.arc(rx, cy, 11, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#e2e8f0'; ctx.font = 'bold 11px monospace'; ctx.textAlign = 'center';
      ctx.fillText('ROUTER', rx, cy + 26);

      // Nodo derecho: ESP32-S3
      ctx.fillStyle = '#22c55e';
      ctx.beginPath(); ctx.arc(ex, cy, 11, 0, Math.PI * 2); ctx.fill();
      ctx.fillStyle = '#e2e8f0';
      ctx.fillText('ESP32-S3', ex, cy + 26);

      // HUD superior dentro del radar
      ctx.textAlign = 'left';
      ctx.fillStyle = '#94a3b8'; ctx.font = '11px monospace';
      ctx.fillText(`ZONA FRESNEL WI-FI · RSSI ${csiLastRssi} dBm`, 28, 32);
      ctx.textAlign = 'right';
      ctx.fillStyle = csiLastMotion ? '#f87171' : '#4ade80';
      ctx.fillText(csiActive ? (csiLastMotion ? `PRESENCIA (${Math.round(csiSmoothScore)}%)` : 'DESPEJADO') : 'EN ESPERA', w - 28, 32);
      ctx.textAlign = 'left';
    }
  }
  requestAnimationFrame(renderRadarLoop);
}
requestAnimationFrame(renderRadarLoop);

async function toggleCsi() {
  csiActive = !csiActive;
  const r = await fetch('/api/csi?active=' + (csiActive ? '1' : '0'), {method: 'POST'});
  updateCsiUi(await r.json());
}

async function calibrateCsi() {
  csiHist.fill(0);
  const r = await fetch('/api/csi?calibrate=1', {method: 'POST'});
  updateCsiUi(await r.json());
}

async function setCsiThr(v) {
  const r = await fetch('/api/csi?thr=' + encodeURIComponent(v), {method: 'POST'});
  updateCsiUi(await r.json());
}

async function fetchCsi() {
  if (currentTab !== 'csi') return;
  try {
    const r = await fetch('/api/csi');
    updateCsiUi(await r.json());
  } catch (e) {}
}

function updateCsiUi(d) {
  csiActive = d.active;
  csiLastMotion = !!d.motion;
  csiTargetScore = d.active ? d.score : 0;
  csiLastRssi = d.rssi;
  if (d.delta && d.delta.length) csiLastDelta = d.delta;
  document.getElementById('btnCsiToggle').textContent = d.active ? 'Desactivar CSI' : 'Activar detector CSI';
  document.getElementById('csiMeta').textContent = d.active ? `RSSI ${d.rssi} dBm · Activo` : 'Inactivo';
  document.getElementById('csiScore').textContent = d.score;
  document.getElementById('csiPkts').textContent = d.pkts;
  document.getElementById('csiThr').value = d.thr;
  document.getElementById('csiThrVal').textContent = d.thr;

  const ban = document.getElementById('csiBanner');
  const card = document.getElementById('csiCard');
  if (!d.active) {
    ban.textContent = 'PULSA "ACTIVAR DETECTOR CSI"';
    ban.style.background = '#0d131f'; ban.style.color = '#8b9bb4';
    card.style.borderColor = 'var(--border)';
    document.getElementById('csiActivity').textContent = 'Inactivo';
  } else if (d.motion) {
    ban.textContent = 'MOVIMIENTO / PRESENCIA DETECTADA';
    ban.style.background = '#3b1215'; ban.style.color = '#f87171';
    card.style.borderColor = 'var(--err)';
  } else {
    ban.textContent = 'HABITACIÓN QUIETA (SIN MOVIMIENTO)';
    ban.style.background = '#0d261a'; ban.style.color = '#4ade80';
    card.style.borderColor = 'var(--ok)';
  }

  if (d.active) {
    csiHist.push(d.score);
    if (csiHist.length > 100) csiHist.shift();
    drawCsiHeatmap(d.delta || d.sub || []);
    drawCsiFft(d.motion);
    drawCsiHist(d.thr);
  }
}

function drawCsiHeatmap(delta) {
  const c = document.getElementById('csiHeatCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  // Desplazar espectrograma hacia la izquierda (estilo radar/osciloscopio temporal)
  const colW = 5;
  ctx.drawImage(c, colW, 0, w - colW, h, 0, 0, w - colW, h);
  const n = delta.length || 52;
  const rowH = h / n;
  for (let i = 0; i < n; i++) {
    ctx.fillStyle = heatColor(delta[i]);
    ctx.fillRect(w - colW, h - (i + 1) * rowH, colW, Math.ceil(rowH));
  }
}

function drawCsiFft(isMotion) {
  const c = document.getElementById('csiFftCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);

  // DFT sobre las últimas 64 muestras (fs ≈ 4.55 Hz -> Nyquist ≈ 2.27 Hz)
  const N = 64;
  const slice = csiHist.slice(-N);
  let mean = 0;
  for (let i = 0; i < N; i++) mean += slice[i];
  mean /= N;

  const bins = N / 2; // 32 bins (0..2.27 Hz)
  const mags = [];
  let maxMag = 1, peakBin = 1;
  for (let k = 1; k < bins; k++) {
    let re = 0, im = 0;
    for (let n = 0; n < N; n++) {
      const ang = (2 * Math.PI * k * n) / N;
      const v = slice[n] - mean;
      re += v * Math.cos(ang);
      im -= v * Math.sin(ang);
    }
    const mag = Math.sqrt(re * re + im * im) / (N * 0.5);
    mags.push(mag);
    if (mag > maxMag) { maxMag = mag; peakBin = k; }
  }

  const fs = 1000 / 220; // ~4.55 Hz
  const peakHz = (peakBin * fs) / N;
  const actEl = document.getElementById('csiActivity');
  if (!isMotion) {
    actEl.textContent = 'Quieto';
    actEl.style.color = 'var(--ok)';
  } else if (peakHz < 0.55) {
    actEl.textContent = `Leve (${peakHz.toFixed(1)} Hz)`;
    actEl.style.color = 'var(--acc)';
  } else if (peakHz < 1.35) {
    actEl.textContent = `Caminando (${peakHz.toFixed(1)} Hz)`;
    actEl.style.color = 'var(--warn)';
  } else {
    actEl.textContent = `Rápido (${peakHz.toFixed(1)} Hz)`;
    actEl.style.color = 'var(--err)';
  }

  const bw = w / mags.length;
  ctx.font = '11px monospace';
  mags.forEach((m, idx) => {
    const bh = (m / Math.max(12, maxMag)) * (h - 24);
    const hz = ((idx + 1) * fs) / N;
    ctx.fillStyle = hz < 0.55 ? '#38bdf8' : (hz < 1.35 ? '#f59e0b' : '#ef4444');
    ctx.fillRect(idx * bw + 2, h - 18 - bh, Math.max(3, bw - 4), bh);
  });
  ctx.fillStyle = '#94a3b8';
  ctx.fillText('0.1 Hz (Leve)', 6, h - 4);
  ctx.fillText('1.0 Hz (Caminar)', w * 0.38, h - 4);
  ctx.fillText('2.2 Hz (Rápido)', w - 108, h - 4);
}

function drawCsiHist(thr) {
  const c = document.getElementById('csiHistCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);

  // Línea de umbral
  const ty = h - 8 - (thr / 100) * (h - 16);
  ctx.strokeStyle = '#f59e0b'; ctx.setLineDash([6, 4]); ctx.lineWidth = 1.4;
  ctx.beginPath(); ctx.moveTo(0, ty); ctx.lineTo(w, ty); ctx.stroke();
  ctx.setLineDash([]);

  // Curva de movimiento
  ctx.strokeStyle = '#38bdf8'; ctx.lineWidth = 2.4; ctx.beginPath();
  csiHist.forEach((v, i) => {
    const x = (i / (csiHist.length - 1)) * w;
    const y = h - 8 - (Math.min(100, v) / 100) * (h - 16);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  });
  ctx.stroke();
}

function drawCsiSub(sub) {
  const c = document.getElementById('csiSubCanvas');
  const ctx = c.getContext('2d');
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);
  const n = sub.length || 52, bw = w / n;
  for (let i = 0; i < n; i++) {
    const bh = (sub[i] / 100) * (h - 14);
    ctx.fillStyle = '#22c55e';
    ctx.fillRect(i * bw + 1, h - 6 - bh, Math.max(2, bw - 2), bh);
  }
}

renderAntennas();
fetchStatus();
setInterval(fetchStatus, 3000);
setInterval(fetchCc1101, 200);
setInterval(fetchSpectrum, 260);
setInterval(fetchPktMon, 1000);
setInterval(fetchCsi, 220);
</script>
</body>
</html>
)rawliteral";
