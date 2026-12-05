#pragma once
namespace openosc::companion::web {
inline constexpr char LiveLcd[] = R"html(<!doctype html><html lang="pl"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>Live LCD</title>
<style>body{margin:24px auto;padding:0 12px;max-width:760px;background:#10151e;color:#edf2fa;font:16px system-ui}a{color:#8edbff}canvas{width:100%;height:auto;background:black;image-rendering:pixelated}nav,.controls{display:flex;flex-wrap:wrap;gap:12px;align-items:center;margin:12px 0}button,select{font:inherit;padding:.45em}</style>
<nav><a href="/">Ustawienia ESP32</a><a href="/panel/">OpenOSC Panel</a></nav><h1>Live LCD</h1>
<canvas id="lcd" width="320" height="240" aria-label="Ekran miernika"></canvas>
<div class="controls"><label>Odstęp <select id="delay"><option value="0">0 ms</option><option value="50">50 ms</option><option value="100" selected>100 ms</option><option value="250">250 ms</option><option value="500">500 ms</option></select></label>
<button id="start">Start</button><button id="stop" disabled>Zatrzymaj</button></div>
<p id="status" role="status">Rozłączono</p>
<script>
const el = id => document.getElementById(id);
const ctx = el('lcd').getContext('2d');
const bmpBytes = 153666;
let ws, deadline, next, hasFrame = false;
function stop(message) {
  clearTimeout(deadline); clearTimeout(next);
  const old = ws; ws = null; old?.close();
  el('start').disabled = false; el('stop').disabled = true;
  el('status').textContent = message;
}
function drawBmp(bytes) {
  const view = new DataView(bytes.buffer);
  if (bytes.length !== bmpBytes || view.getUint16(0,true) !== 0x4d42 ||
      view.getUint32(10,true) !== 66 || view.getInt32(18,true) !== 320 ||
      view.getInt32(22,true) !== -240 || view.getUint16(28,true) !== 16)
    throw Error('Nieprawidłowa klatka BMP');
  const img = ctx.createImageData(320,240);
  for (let i=0; i<320*240; i++) {
    const pixel=view.getUint16(66+2*i,true), at=4*i;
    img.data[at]=(pixel>>11)*255/31;
    img.data[at+1]=(pixel>>5&63)*255/63;
    img.data[at+2]=(pixel&31)*255/31;
    img.data[at+3]=255;
  }
  ctx.putImageData(img,0,0);
}
el('start').onclick = () => {
  const s = new WebSocket('ws://' + location.hostname + ':5026/scpi');
  ws=s; s.binaryType='arraybuffer';
  let jpeg=true, frame, at, header, started, previous=0, suffix=false;
  el('start').disabled=true; el('stop').disabled=false;
  const fail=message=>{if(ws===s) stop(message);};
  function query() {
    if(ws!==s)return;
    frame=null; at=0; header=''; suffix=false; started=performance.now();
    deadline=setTimeout(()=>fail('Przekroczono czas odbioru klatki'),12000);
    s.send(jpeg?'DISP:DATA:JPEG?\n':'DISP:DATA?\n');
  }
  deadline=setTimeout(()=>fail('SCPI niedostępne. Sprawdź Wi-Fi SCPI i zamknij inne sesje.'),5000);
  s.onopen=()=>{clearTimeout(deadline);query();};
  s.onmessage=async event=>{
    if(ws!==s)return;
    try {
      const bytes=typeof event.data==='string'?new TextEncoder().encode(event.data):new Uint8Array(event.data);
      for(const byte of bytes){
        if(!frame){
          header+=String.fromCharCode(byte);
          if(header==='NAN\n'||header==='NAN\r\n'){
            if(jpeg){jpeg=false;clearTimeout(deadline);query();return;}
            throw Error(jpeg?'JPEG niedostępny lub miernik zajęty':'Miernik nie zwrócił klatki');
          }
          if(header[0]==='#'&&header.length>=2){
            const digits=Number(header[1]);
            if(!digits)throw Error('Nieprawidłowy nagłówek SCPI');
            if(header.length===2+digits){
              const count=Number(header.slice(2));
              if(!Number.isInteger(count)||count<=0||count>bmpBytes||(!jpeg&&count!==bmpBytes))
                throw Error('Nieprawidłowy rozmiar klatki');
              frame=new Uint8Array(count);
            }
          }
          if(header.length>11)throw Error('Nieprawidłowa odpowiedź SCPI');
        }else if(at<frame.length) frame[at++]=byte;
        else if(byte===10) suffix=true;
        else if(byte!==13) throw Error('Nieprawidłowe zakończenie bloku');
      }
      if(!frame||at!==frame.length||!suffix)return;
      if(jpeg){
        const bitmap=await createImageBitmap(new Blob([frame],{type:'image/jpeg'}));
        try {if(ws!==s)return;if(bitmap.width!==320||bitmap.height!==240)throw Error('Nieprawidłowy wymiar JPEG');ctx.drawImage(bitmap,0,0);}
        finally {bitmap.close();}
      }else drawBmp(frame);
      clearTimeout(deadline);
      hasFrame = true;
      const now=performance.now();
      el('status').textContent=Math.round(now-started)+' ms · '+(previous?(1000/(now-previous)).toFixed(2)+' FPS':'— FPS');
      previous=now;
      next=setTimeout(query,Number(el('delay').value));
    }catch(error){fail(error.message);}
  };
  s.onerror=()=>fail('Błąd połączenia z SCPI');
  s.onclose=()=>fail('Rozłączono SCPI. Port może być zajęty przez panel lub rejestrator.');
};
el('lcd').addEventListener('contextmenu', event => {
  event.preventDefault();
  if (!hasFrame) return;
  el('lcd').toBlob(blob => {
    if (!blob) return;
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'Live-LCD-' + new Date().toISOString().replace(/[:.]/g,'-') + '.png';
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  }, 'image/png');
});
el('stop').onclick=()=>stop('Zatrzymano');
addEventListener('pagehide',()=>stop('Rozłączono'));
</script></html>)html";
}
