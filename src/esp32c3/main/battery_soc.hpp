#pragma once
namespace openosc::companion::web {
inline constexpr char BatterySoc[] = R"html(<!doctype html>
<html lang="pl"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Battery SoC · OpenOSC</title>
<style>
:root{color-scheme:dark;font:16px/1.5 system-ui,sans-serif;background:#0b100f;color:#eef6f1;--mint:#a9f5cb;--ink:#13201a;--muted:#a1b4ab;--line:#293933;--mono:"Cascadia Mono",Consolas,monospace}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0;background:radial-gradient(ellipse at 42% 0%,#152a21 0%,transparent 55%)}
a{color:inherit;text-decoration:none}a:hover{color:var(--mint)}:focus-visible{outline:2px solid var(--mint);outline-offset:3px}
main,.top-inner{width:min(1120px,100% - 48px);margin-inline:auto}
.top{border-bottom:1px solid var(--line);background:#0b100fe8}
.top-inner{display:flex;align-items:center;justify-content:space-between;gap:12px;min-height:64px}
.brand{font-weight:760;letter-spacing:.02em;display:flex;align-items:center;gap:10px}
.brand-mark{width:24px;height:24px;display:grid;place-items:center;border-radius:6px;background:var(--mint);color:#13251b;font-size:15px}
.nav,.actions,.catalogs{display:flex;flex-wrap:wrap;gap:10px}
.nav{font-size:.875rem;color:var(--muted);gap:clamp(12px,3vw,30px)}
.title{padding:42px 0 25px}h1,h2,p{margin:0}
h1{font-size:clamp(2.65rem,6.6vw,4.7rem);line-height:1;letter-spacing:-.07em;font-weight:730}
.title p{margin-top:12px;color:var(--muted)}
.dashboard{display:grid;grid-template-columns:minmax(0,1.8fr) minmax(0,1fr);gap:16px;align-items:stretch}
.card{min-width:0;border:1px solid var(--line);border-radius:20px;background:#121b17;padding:clamp(16px,3.2vw,28px)}
h2{font-size:1.04rem;letter-spacing:-.01em}
.screen{background:linear-gradient(180deg,#172820,#101a15);overflow:hidden}
.screen-head{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
.mode{display:flex;align-items:center;gap:7px;color:var(--muted);font:700 .7rem var(--mono);letter-spacing:.09em;text-transform:uppercase}
.mode::before{content:"";width:7px;height:7px;border-radius:50%;background:#7d9488}
.screen[data-mode="demo"] .mode::before{background:#ffcf80}
.screen[data-mode="live"] .mode::before{background:var(--mint);box-shadow:0 0 12px #a9f5cb98}
.readouts{margin:20px 0 14px;padding:22px 15px;display:grid;grid-template-columns:minmax(0,1fr) auto;gap:10px;align-items:end;border:1px solid #a9f5cb23;border-radius:13px;
 background:radial-gradient(ellipse at 85% 50%,#407c4d2e,transparent 65%),linear-gradient(90deg,#a9f5cb0c 1px,transparent 1px) 0 0/24px 24px,linear-gradient(#a9f5cb0c 1px,transparent 1px) 0 0/24px 24px,#0b1610}
.caption{display:block;color:#a6c0b0;font-size:.78rem;margin-bottom:8px}
.charge{text-align:right}
#volts,#soc{display:block;font:600 clamp(1.35rem,4.2vw,3.5rem)/1.07 var(--mono);letter-spacing:-.065em;white-space:nowrap}
#soc{color:var(--mint)}
.gauge{position:relative;margin:7px 0 0;--threshold:60%;--segments:repeating-linear-gradient(90deg,transparent 0 calc(5% - 2px),#101a15 calc(5% - 2px) 5%)}
progress{display:block;width:100%;height:15px;appearance:none;border:0;border-radius:4px;overflow:hidden;background:var(--segments),#283c30}
progress::-webkit-progress-bar{background:var(--segments),#283c30}
progress::-webkit-progress-value{background:var(--segments),linear-gradient(90deg,#60c993,#cbffdd)}
progress::-moz-progress-bar{background:var(--segments),linear-gradient(90deg,#60c993,#cbffdd)}
.setpoint{position:absolute;top:-5px;height:25px;width:2px;left:var(--threshold);transform:translateX(-1px);background:#ffce85;box-shadow:0 0 0 1px #101a15;pointer-events:none}
.scale{display:flex;justify-content:space-between;margin-top:8px;color:var(--muted);font:.72rem var(--mono)}
.result-line{display:flex;align-items:center;gap:8px;min-height:32px;margin:12px 0;color:var(--muted);font-size:.85rem}
.badge{color:#c6d9cd;border:1px solid currentColor;border-radius:6px;padding:3px 8px;font:700 .72rem var(--mono)}
.pass{color:#a9f5cb;background:#a9f5cb14}.fail{color:#ffc1ab;background:#ffc1ab12}
#status{margin-top:12px;min-height:1.5em;color:var(--muted);font-size:.82rem}
.settings h2{margin-bottom:20px}
.fields{display:grid;gap:15px}.sound-fields,.search-fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
label{display:grid;gap:6px;color:#c7d7ce;font-size:.83rem}
select,input:not([type=hidden]),button{min-height:44px;font:inherit;border:1px solid #3a5044;border-radius:8px;padding:8px 11px;background:#0e1612;color:inherit;width:100%;min-width:0}
input::placeholder{color:#8e9f96}
button{width:auto;cursor:pointer;font-size:.85rem;font-weight:640}
button:hover:not(:disabled){border-color:var(--mint);background:#243a2f}
button.primary{background:var(--mint);color:#12241a;border-color:transparent}
button.primary:hover:not(:disabled){background:#c9ffe0}
button:disabled{opacity:.55;cursor:default}
.settings button{margin-top:16px}
.datasheets{display:grid;grid-template-columns:minmax(0,1.8fr) minmax(0,1fr);gap:24px;margin-top:16px}
.datasheets h2{margin-bottom:10px}.datasheets .actions{margin-top:10px}
.catalogs{align-content:start}
.catalogs a{border:1px solid #3a5044;border-radius:7px;padding:6px 9px;color:#c9e6d5;font-size:.8rem}
.catalogs a:hover{border-color:var(--mint)}
.hint,.method{color:var(--muted);font-size:.83rem}.hint{margin-top:10px}.method{margin:16px 0 32px;max-width:84ch}
@media(max-width:800px){.dashboard,.datasheets{grid-template-columns:1fr}.settings .fields{grid-template-columns:repeat(2,minmax(0,1fr))}.sound-fields{grid-column:1/-1}}
@media(max-width:460px){main,.top-inner{width:calc(100% - 28px)}.top-inner{padding:10px 0;align-items:flex-start;flex-direction:column}.title{padding:26px 0 20px}.readouts{padding:18px 10px}.settings .fields,.search-fields{grid-template-columns:1fr}}
</style>
<header class="top"><div class="top-inner">
<a class="brand" href="/"><span class="brand-mark" aria-hidden="true">⌁</span>OpenOSC</a>
<nav class="nav" aria-label="Nawigacja"><a href="/">Ustawienia ESP32</a><a href="/panel/">OpenOSC Panel</a><a href="/live-lcd">Live LCD</a></nav>
</div></header>
<main>
<header class="title"><h1>Battery SoC</h1><p>Ocena naładowania baterii na podstawie napięcia spoczynkowego z ZOYI.</p></header>
<div class="dashboard">
<section class="card screen" id="screen" aria-labelledby="readout-title">
<div class="screen-head"><h2 id="readout-title">Pomiar baterii</h2><span class="mode" id="mode">Rozłączono</span></div>
<div class="readouts">
<div><span class="caption" id="volts-label">Napięcie DC</span><output id="volts" aria-labelledby="volts-label">—</output></div>
<div class="charge"><span class="caption" id="soc-label">Szacowane naładowanie</span><output id="soc" aria-labelledby="soc-label">—</output></div>
</div>
<div class="gauge" id="gauge">
<progress id="bar" max="100" aria-label="Szacowany poziom naładowania"></progress>
<span class="setpoint" id="setpoint" title="Próg PASS" aria-hidden="true"></span>
</div>
<div class="scale" aria-hidden="true"><span>0%</span><span>25%</span><span>50%</span><span>75%</span><span>100%</span></div>
<div class="result-line"><strong id="verdict" class="badge">—</strong><span id="detail"></span></div>
<div class="actions"><button id="connect" class="primary">Połącz z ZOYI</button><button id="demo">Tryb demo</button></div>
<p id="status" role="status">Ustaw miernik na napięcie DC i wybierz profil zgodny z oznaczeniem baterii.</p>
</section>
<section class="card settings" aria-labelledby="settings-title">
<h2 id="settings-title">Ustawienia pomiaru</h2>
<div class="fields">
<label>Profil baterii <select id="profile"></select></label>
<label>Minimalny poziom dla PASS (%) <input id="threshold" type="number" min="0" max="100" step="1" value="60" required></label>
<div class="sound-fields">
<label>Dźwięk PASS <select id="passSound"></select></label>
<label>Dźwięk FAIL <select id="failSound"></select></label>
</div></div>
<button id="sound">Odsłuchaj dźwięki</button>
</section>
</div>
<section class="card datasheets" aria-labelledby="datasheets-title">
<div><h2 id="datasheets-title">Karty katalogowe</h2>
<form id="datasheet-search" action="https://www.google.com/search" method="get" target="_blank" rel="noopener noreferrer">
<div class="search-fields">
<label>Marka <input id="datasheet-brand" type="search" placeholder="np. Molicel" maxlength="60" required></label>
<label>Model lub typ <input id="datasheet-model" type="search" placeholder="np. INR-18650-P28A" maxlength="80" required></label>
</div>
<input type="hidden" name="q" id="datasheet-query">
<div class="actions"><button type="submit" class="primary">Szukaj karty</button><button type="submit" value="pdf">Szukaj PDF</button></div>
</form>
<p class="hint">Wyniki otworzą się w nowej karcie.</p></div>
<div><h2>Katalogi online</h2><nav class="catalogs" aria-label="Katalogi baterii">
<a href="https://lemonergy.com/data/batteries/" target="_blank" rel="noopener noreferrer">Lemonergy ↗</a>
<a href="https://data.energizer.com/" target="_blank" rel="noopener noreferrer">Energizer / EVEREADY ↗</a>
<a href="https://www.molicel.com/product/" target="_blank" rel="noopener noreferrer">Molicel ↗</a>
<a href="https://energy.panasonic.com/eu/business/products/lithium/coin-cr-standard" target="_blank" rel="noopener noreferrer">Panasonic CR ↗</a>
</nav></div></section>
<p class="method">Odczyt procentowy jest orientacyjny. Użyj napięcia po odłączeniu baterii od obciążenia i ładowarki.
PASS oznacza osiągnięcie ustawionego progu. Pojemność i kondycja wymagają osobnego testu.
NiMH, NiCd i LiFePO₄ mają płaskie krzywe napięcia, więc ich wynik jest szczególnie przybliżony.</p>
</main>
<script>
const el = id => document.getElementById(id);
el('datasheet-search').addEventListener('submit', event => {
  const fields = [el('datasheet-brand'), el('datasheet-model')];
  for (const field of fields) {
    field.value = field.value.trim();
    if (!field.reportValidity()) { event.preventDefault(); return; }
  }
  const [brand,model] = fields.map(field => field.value.replaceAll('"',''));
  el('datasheet-query').value = brand + ' "' + model + '" battery datasheet' +
    (event.submitter?.value === 'pdf' ? ' filetype:pdf' : '');
});
const curves = {
  alkaline:[1.00,1.20,1.33,1.46,1.60], zinc:[1.00,1.17,1.28,1.42,1.58],
  lifes2:[1.20,1.40,1.50,1.64,1.80], nimh:[1.05,1.19,1.23,1.28,1.42],
  nicd:[1.05,1.17,1.22,1.27,1.40], liion:[3.00,3.55,3.74,3.92,4.20],
  lfp:[2.80,3.20,3.28,3.32,3.45], limno2:[2.00,2.60,2.83,2.98,3.20],
  silver:[1.20,1.45,1.51,1.55,1.60], lead:[1.92,1.98,2.03,2.08,2.13]
};
const profiles = [
  ['AA alkaliczna · 1,5 V','alkaline'],['AAA alkaliczna · 1,5 V','alkaline'],
  ['C alkaliczna · 1,5 V','alkaline'],['D alkaliczna · 1,5 V','alkaline'],
  ['6LR61 alkaliczna · 9 V','alkaline',6],['3LR12 alkaliczna · 4,5 V','alkaline',3],
  ['AA cynkowo-węglowa · 1,5 V','zinc'],['AAA cynkowo-węglowa · 1,5 V','zinc'],
  ['6F22 cynkowo-węglowa · 9 V','zinc',6],['AA litowa Li-FeS₂ · 1,5 V','lifes2'],
  ['AAA litowa Li-FeS₂ · 1,5 V','lifes2'],['AA NiMH · 1,2 V','nimh'],
  ['AAA NiMH · 1,2 V','nimh'],['NiMH 4S · 4,8 V','nimh',4],
  ['NiMH 6S · 7,2 V','nimh',6],['AA NiCd · 1,2 V','nicd'],
  ['18650 Li-ion · 4,20 V maks.','liion'],['21700 Li-ion · 4,20 V maks.','liion'],
  ['LiPo 1S · 4,20 V maks.','liion'],['LiPo 2S · 8,40 V maks.','liion',2],
  ['LiFePO₄ 1S · 3,2 V nominalnie','lfp'],['LiFePO₄ 2S · 6,4 V nominalnie','lfp',2],
  ['CR2032 · 3 V','limno2'],['CR2450 · 3 V','limno2'],['CR123A · 3 V','limno2'],
  ['SR44 srebrowa · 1,55 V','silver'],['AGM 6 V','lead',3],['AGM 12 V','lead',6]
];
const sounds = {off:['Wyłączony',[]], up:['Rosnący',[530,790]], down:['Opadający',[510,300]], single:['Krótki sygnał',[660]]};
for (const [index,[name]] of profiles.entries()) el('profile').add(new Option(name,index));
for (const [id,fallback] of [['passSound','up'],['failSound','down']]) {
  for (const [key,[name]] of Object.entries(sounds)) el(id).add(new Option(name,key));
  el(id).value = fallback;
}
const settings = ['profile','threshold','passSound','failSound'];
try {
  const saved = JSON.parse(localStorage.getItem('openosc-battery-soc')) || {};
  for (const id of settings) {
    if (saved[id] !== undefined) {
      const field = el(id), before = field.value;
      field.value = saved[id];
      if (!field.value || !field.checkValidity()) field.value = before;
    }
  }
} catch {}
function profile() {
  const [,chemistry,cells = 1] = profiles[el('profile').selectedIndex];
  return {curve:curves[chemistry], cells};
}
function estimate(voltage, curve, cells) {
  const v = voltage / cells;
  if (v <= curve[0]) return 0;
  for (let i = 1; i < curve.length; i++) {
    if (v <= curve[i]) return Math.round(25 * (i - 1 + (v - curve[i-1]) / (curve[i] - curve[i-1])));
  }
  return 100;
}
const formatter = new Intl.NumberFormat('pl-PL',{minimumFractionDigits:3,maximumFractionDigits:3});
let audio, socket, timer, watchdog, demoTimer, voltage, last, pending, votes = 0;
function enableAudio() {
  const Audio = window.AudioContext || window.webkitAudioContext;
  if (!Audio) return;
  audio ||= new Audio();
  audio.resume().catch(() => {});
}
function tone(id, delay = 0) {
  if (audio?.state !== 'running') return;
  sounds[el(id).value][1].forEach((frequency,i) => {
    const start = audio.currentTime + delay + i * .15;
    const oscillator = audio.createOscillator(), gain = audio.createGain();
    oscillator.frequency.value = frequency;
    oscillator.connect(gain); gain.connect(audio.destination);
    gain.gain.setValueAtTime(.001,start);
    gain.gain.exponentialRampToValueAtTime(.09,start+.015);
    gain.gain.exponentialRampToValueAtTime(.001,start+.12);
    oscillator.start(start); oscillator.stop(start+.13);
  });
}
function showMode(mode, label) {
  el('screen').dataset.mode = mode;
  el('mode').textContent = label;
}
function display(value, sample = false) {
  voltage = value;
  const {curve,cells} = profile(), threshold = el('threshold');
  const valid = Number.isFinite(value);
  el('setpoint').hidden = !threshold.checkValidity();
  if (!el('setpoint').hidden) el('gauge').style.setProperty('--threshold', threshold.valueAsNumber + '%');
  el('volts').textContent = valid ? formatter.format(value) + ' V' : '—';
  let note = '', percent, verdict = '';
  if (valid) {
    if (value <= 0.02) note = value < -0.02 ? 'Odwrócona polaryzacja' : 'Brak napięcia baterii';
    else if (value / cells > curve.at(-1) + .25) note = 'Napięcie za wysokie dla tego profilu';
    else {
      percent = estimate(value,curve,cells);
      if (threshold.checkValidity()) verdict = percent >= threshold.valueAsNumber ? 'PASS' : 'FAIL';
      else note = 'Podaj próg od 0 do 100%';
    }
  }
  el('soc').textContent = percent === undefined ? '—' : '≈ ' + percent + '%';
  if (percent === undefined) el('bar').removeAttribute('value');
  else el('bar').value = percent;
  el('verdict').textContent = verdict || '—';
  el('verdict').className = 'badge ' + verdict.toLowerCase();
  el('detail').textContent = note || (verdict ? 'Próg ' + threshold.value + '%' : '');
  if (!verdict) { last = pending = undefined; votes = 0; }
  else if (sample) {
    if (pending !== verdict) { pending = verdict; votes = 1; }
    else if (++votes === 3 && last !== verdict) {
      last = verdict;
      if (!demoTimer) tone(verdict === 'PASS' ? 'passSound' : 'failSound');
    }
  }
}
function reading(line) {
  const [fn, number, health,,,,,hold,relative,,timestamp] = line.trim().split(',');
  if (fn !== '0' && fn !== '8') return 'Wybierz na ZOYI pomiar napięcia DC.';
  if (hold === '1' || relative === '1') return 'Wyłącz HOLD i REL na mierniku.';
  if (health !== '0' || !number || !Number.isFinite(Number(number)) || !Number(timestamp)) return 'Oczekiwanie na aktualny odczyt DC…';
  display(Number(number),true);
  return 'Pomiar na żywo z ZOYI';
}
for (const id of settings) el(id).addEventListener('change', () => {
  try { localStorage.setItem('openosc-battery-soc',JSON.stringify(Object.fromEntries(settings.map(key => [key,el(key).value])))); } catch {}
  last = pending = undefined; votes = 0; display(voltage);
});
el('sound').onclick = () => {
  enableAudio();
  if (audio) audio.resume().then(() => { tone('passSound'); tone('failSound',.55); }).catch(() => {});
};
function stopDemo() {
  clearInterval(demoTimer); demoTimer = undefined; el('demo').textContent = 'Tryb demo'; showMode('idle','Rozłączono'); display();
}
el('demo').onclick = () => {
  if (demoTimer) { stopDemo(); el('status').textContent = 'Zakończono tryb demo.'; return; }
  if (socket) return;
  let index = 0;
  const tick = () => {
    const {curve,cells} = profile();
    display(curve[index++ % curve.length] * cells);
  };
  tick(); demoTimer = setInterval(tick,1600);
  el('demo').textContent = 'Zakończ demo';
  showMode('demo','Symulacja');
  el('status').textContent = 'Tryb demo · symulowane napięcie';
};
el('connect').onclick = () => {
  if (socket) { socket.close(); return; }
  stopDemo(); enableAudio();
  el('demo').disabled = true;
  el('connect').textContent = 'Rozłącz';
  showMode('idle','Łączenie');
  el('status').textContent = 'Łączenie…';
  const address = new URL(location.href);
  address.protocol = 'ws:'; address.port = '5026'; address.pathname = '/scpi'; address.search = ''; address.hash = '';
  const ws = socket = new WebSocket(address);
  const decoder = new TextDecoder();
  let buffer = '', failure = '', awaiting = false;
  function timeout() {
    failure = 'Brak odpowiedzi. Sprawdź usługę SCPI WebSocket i zamknij pozostałych klientów SCPI.';
    ws.close(4000);
  }
  function query() {
    if (ws.readyState !== WebSocket.OPEN) return;
    awaiting = true; ws.send('SYST:DMM:RES?\n'); watchdog = setTimeout(timeout,3500);
  }
  watchdog = setTimeout(timeout,3500);
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => { clearTimeout(watchdog); query(); };
  ws.onmessage = event => {
    if (!awaiting) return;
    buffer += typeof event.data === 'string' ? event.data : decoder.decode(event.data,{stream:true});
    const end = buffer.indexOf('\n');
    if (buffer.length > 1024) { failure = 'Nieprawidłowa odpowiedź SCPI.'; ws.close(4001); return; }
    if (end < 0) return;
    awaiting = false; clearTimeout(watchdog);
    const status = reading(buffer.slice(0,end));
    const live = status === 'Pomiar na żywo z ZOYI';
    showMode(live ? 'live' : 'idle', live ? 'Pomiar na żywo' : 'Oczekiwanie');
    if (!live) display();
    el('status').textContent = status;
    buffer = ''; timer = setTimeout(query,350);
  };
  ws.onclose = event => {
    clearTimeout(watchdog); clearTimeout(timer);
    socket = null; showMode('idle','Rozłączono'); display();
    el('connect').textContent = 'Połącz z ZOYI'; el('demo').disabled = false;
    el('status').textContent = failure || (event.wasClean ? 'Rozłączono.' : 'Sprawdź połączenie i usługę SCPI WebSocket.');
  };
};
window.addEventListener('pagehide', () => { socket?.close(); stopDemo(); });
display();
</script></html>)html";
}
