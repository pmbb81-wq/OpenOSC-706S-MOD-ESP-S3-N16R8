#pragma once

namespace openosc::companion::web {
inline constexpr char DmmPage[] = R"html(<!doctype html>
<html lang="pl">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Multimetr · OpenOSC</title>
<style>
:root{color-scheme:dark;font:16px system-ui;background:#111719;color:#e3efec}
body{max-width:70rem;margin:auto;padding:clamp(1rem,4vw,3rem)}
a{color:#8ce5c0}h1{font-size:clamp(1.7rem,5vw,3rem);margin:.65em 0 .4em}
section{padding:clamp(1rem,3vw,2rem);background:#192325;border:1px solid #354648;border-radius:1rem}
#reading{display:block;color:#a6f0ca;font:700 clamp(2rem,7vw,5rem) ui-monospace,monospace;overflow-wrap:anywhere}
#meta,#status,dt{color:#b4c7c3}
canvas{display:block;width:100%;height:220px;background:#11191b;border-radius:.5rem}
dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(7rem,1fr));gap:.75rem}
dd{margin:.35em 0;font:1rem ui-monospace,monospace}
button{font:inherit;padding:.6em .9em;border-radius:.55em;border:1px solid #627674;background:#243537;color:inherit}
button:first-child{background:#a6f0ca;color:#101916}button:disabled{opacity:.5}
.actions{display:flex;flex-wrap:wrap;gap:.6em}
</style>
<main>
<a href="/">Ustawienia modułu</a>
<h1>Multimetr</h1>
<p>Na mierniku wybierz tryb DMM. Na module włącz usługę SCPI przez WebSocket.</p>
<section aria-label="Pomiary">
<div id="meta">—</div>
<output id="reading" aria-live="off">—</output>
<p id="status" role="status">Rozłączono</p>
<canvas id="trend" aria-label="Przebieg ostatnich odczytów"></canvas>
<dl>
<div><dt>Minimum</dt><dd id="min">—</dd></div>
<div><dt>Maksimum</dt><dd id="max">—</dd></div>
<div><dt>Średnia</dt><dd id="avg">—</dd></div>
<div><dt>Rozstęp</dt><dd id="span">—</dd></div>
<div><dt>Próbki</dt><dd id="count">0</dd></div>
</dl>
<div class="actions">
<button id="connect">Połącz</button>
<button id="export" disabled>Pobierz CSV</button>
<button id="reset">Wyczyść historię</button>
</div>
<p>Historia w tej karcie obejmuje do 10 000 ostatnich odczytów. Wykres i statystyki dotyczą bieżącej funkcji i wskazania REL.</p>
</section>
</main>
<script>
const el = id => document.getElementById(id);
const functions = [
  ['Napięcie DC','V'], ['Napięcie AC','V'], ['Rezystancja','Ω'], ['Ciągłość','Ω'],
  ['Dioda','V'], ['Pojemność','F'], ['Prąd DC','A'], ['Prąd AC','A'],
  ['Napięcie DC (mV)','V'], ['Napięcie AC (mV)','V'], ['Prąd DC (mA)','A'],
  ['Prąd AC (mA)','A'], ['Temperatura','°C']
];
const states = {0:'Odczyt aktualny',1:'Brak danych',2:'Oczekiwanie',6:'Poza zakresem',
  7:'Brak świeżego odczytu',14:'Brak wskazania'};
const history = [];
const decoder = new TextDecoder();
const limit = 10000;
const canvas = el('trend');
let socket, timer, watchdog, buffer = '', previous, segment = 0, currentMode, unit = '';

function format(value) {
  if (!Number.isFinite(value)) return '—';
  const prefixes = ['p', 'n', 'µ', 'm', '', 'k', 'M', 'G'];
  const group = value && unit && unit !== '°C' ?
    Math.max(-4, Math.min(3, Math.floor(Math.log10(Math.abs(value)) / 3))) : 0;
  const scaled = value / 10 ** (group * 3);
  return scaled.toLocaleString('pl-PL', {
    maximumSignificantDigits: 8, useGrouping: false
  }) + (unit ? ' ' + prefixes[group + 4] + unit : '');
}

function draw(points) {
  const width = canvas.clientWidth, height = canvas.clientHeight;
  const ratio = window.devicePixelRatio || 1;
  canvas.width = width * ratio;
  canvas.height = height * ratio;
  const ctx = canvas.getContext('2d');
  ctx.scale(ratio, ratio);
  ctx.strokeStyle = '#344345';
  for (let i = 1; i < 4; i++) {
    ctx.beginPath();
    ctx.moveTo(0, height * i / 4);
    ctx.lineTo(width, height * i / 4);
    ctx.stroke();
  }
  const values = points.filter(Number.isFinite);
  if (!values.length) return;
  const low = Math.min(...values), high = Math.max(...values);
  ctx.strokeStyle = ctx.fillStyle = '#a6f0ca';
  ctx.lineWidth = 2;
  ctx.beginPath();
  points.forEach((value, i) => {
    if (!Number.isFinite(value)) return;
    const x = 8 + (width - 16) * i / Math.max(1, points.length - 1);
    const y = high === low ? height / 2 : 12 + (height - 24) * (high - value) / (high - low);
    if (Number.isFinite(points[i - 1])) ctx.lineTo(x, y);
    else {
      ctx.moveTo(x, y);
      ctx.fillRect(x - 1, y - 1, 3, 3);
    }
  });
  ctx.stroke();
}

function refresh() {
  const points = history.filter(row => row.segment === segment).map(row => row.value);
  const values = points.filter(Number.isFinite);
  const min = values.length ? Math.min(...values) : NaN;
  const max = values.length ? Math.max(...values) : NaN;
  el('min').textContent = format(min);
  el('max').textContent = format(max);
  el('span').textContent = format(max - min);
  el('avg').textContent = format(values.reduce((sum, value) => sum + value, 0) / values.length);
  el('count').textContent = values.length;
  el('export').disabled = history.length === 0;
  draw(points.slice(-300));
}

function receive(line) {
  const fields = line.trim().split(',');
  if (fields.length !== 11 || ![0,2,5,7,8,9,10].every(i => /^\d+$/.test(fields[i])) ||
      !/^-?\d+$/.test(fields[6])) {
    el('reading').textContent = '—';
    el('status').textContent = 'Brak wyniku SCPI. Sprawdź tryb DMM i wersję OpenOSC.';
    return;
  }
  const [fn, number, health, , , range, auto, hold, relative, sequence, timestamp] = fields;
  const [name, nextUnit] = functions[Number(fn)] || ['Nieznana funkcja', ''];
  const flags = [name, auto === '1' ? 'AUTO' : auto === '0' ? 'MANUAL' : '',
    Number(range) ? 'Zakres ' + range : '', hold === '1' ? 'HOLD' : '',
    relative === '1' ? 'REL' : ''].filter(Boolean);
  unit = nextUnit;
  const mode = fn + '/' + relative;
  if (currentMode !== mode) {
    segment++;
    currentMode = mode;
  }
  const value = health === '0' && number !== '' ? Number(number) : NaN;
  el('meta').textContent = flags.join(' · ');
  el('reading').textContent = health === '6' ? 'OL' : format(value);
  el('status').textContent = states[health] || 'Stan miernika: ' + health;
  const key = sequence + '/' + timestamp + '/' + mode + '/' + health;
  if (key === previous) return;
  previous = key;
  if (timestamp !== '0') {
    history.push({segment, value, csv: [new Date().toISOString(), timestamp, sequence, fn,
      Number.isFinite(value) ? number : '', unit, health, range, auto, hold, relative].join(',')});
    if (history.length > limit) history.shift();
  }
  refresh();
}

function query() {
  socket.send('SYST:DMM:RES?\n');
  watchdog = setTimeout(() => {
    el('status').textContent = 'Brak odpowiedzi miernika';
    socket.close(4000);
  }, 3500);
}

el('connect').onclick = () => {
  if (socket) {
    socket.close();
    return;
  }
  previous = currentMode = undefined;
  buffer = '';
  socket = new WebSocket('ws://' + location.hostname + ':5026/scpi');
  socket.binaryType = 'arraybuffer';
  el('connect').textContent = 'Rozłącz';
  el('status').textContent = 'Łączenie…';
  socket.onopen = query;
  socket.onmessage = event => {
    buffer += typeof event.data === 'string' ? event.data : decoder.decode(event.data, {stream:true});
    if (buffer.length > 1024) {
      socket.close(4001);
      return;
    }
    const end = buffer.indexOf('\n');
    if (end < 0) return;
    clearTimeout(watchdog);
    receive(buffer.slice(0, end));
    buffer = buffer.slice(end + 1);
    timer = setTimeout(query, 250);
  };
  socket.onclose = event => {
    clearTimeout(timer);
    clearTimeout(watchdog);
    el('reading').textContent = '—';
    el('connect').textContent = 'Połącz';
    if (event.code !== 4000) el('status').textContent = event.wasClean ? 'Rozłączono' :
      'Brak połączenia. Sprawdź usługę SCPI i zamknij pozostałych klientów SCPI.';
    socket = null;
  };
};
el('reset').onclick = () => {
  history.length = 0;
  previous = undefined;
  refresh();
};
el('export').onclick = () => {
  const header = 'received_utc,instrument_us,sequence,function,value_si,unit,status,range,auto,hold,relative';
  const csv = [header, ...history.map(row => row.csv)].join('\r\n') + '\r\n';
  const url = URL.createObjectURL(new Blob(['\uFEFF', csv], {type:'text/csv;charset=utf-8'}));
  const link = document.createElement('a');
  link.href = url;
  link.download = 'openosc-dmm.csv';
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
};
window.addEventListener('resize', refresh);
refresh();
</script>
</html>)html";
}
