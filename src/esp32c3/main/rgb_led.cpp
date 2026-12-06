#include "rgb_led.hpp"
#include "http_fields.hpp"
#include "driver/rmt_tx.h"
#include "esp_timer.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace openosc::companion::web {
namespace {
constexpr gpio_num_t Pin = GPIO_NUM_48;
constexpr uint32_t Resolution = 10000000;
enum Mode : uint32_t { Off, Solid, Rainbow, Breathe, Cycle, Alarm, Modes };
constexpr uint32_t Default = (25u << 24) | 0x52dfff;
std::atomic<uint32_t> state{Default};
std::atomic<uint32_t> alarmUntil{0};
rmt_channel_handle_t channel;
rmt_encoder_handle_t encoder;
esp_timer_handle_t timer;

// RMT owns the timing. One GRB pixel followed by 300 us low.
bool sendPixel(uint32_t rgb) {
    const uint32_t grb = ((rgb & 0x00ff00) << 8) | ((rgb & 0xff0000) >> 8) | (rgb & 0xff);
    rmt_symbol_word_t symbols[25]{};
    for (unsigned i = 0; i < 24; ++i) {
        const bool one = grb & (0x800000 >> i);
        symbols[i].level0 = 1;
        symbols[i].duration0 = one ? 8 : 4;
        symbols[i].duration1 = one ? 4 : 8;
    }
    symbols[24].duration0 = 1500;
    symbols[24].duration1 = 1500;
    rmt_transmit_config_t config{};
    return rmt_transmit(channel, encoder, symbols, sizeof symbols, &config) == ESP_OK &&
           rmt_tx_wait_all_done(channel, -1) == ESP_OK;
}
uint32_t wheel(unsigned hue) {
    const unsigned ramp = (hue % 60) * 255 / 60;
    const unsigned down = 255 - ramp;
    switch (hue / 60) {
    case 0: return 0xff0000 | ramp << 8;
    case 1: return (down << 16) | 0x00ff00;
    case 2: return 0x00ff00 | ramp;
    case 3: return (down << 8) | 0x0000ff;
    case 4: return (ramp << 16) | 0x0000ff;
    default: return 0xff0000 | down;
    }
}
void tick(void *) {
    static uint32_t shown = 0;
    const uint32_t requested = state.load(std::memory_order_relaxed);
    unsigned level = (requested >> 24) & 31;
    const auto mode = Mode(requested >> 29);
    uint32_t color = requested & 0xffffff;
    const uint64_t ms = esp_timer_get_time() / 1000;
    switch (mode) {
    case Rainbow: color = wheel(unsigned(ms / 16 % 360)); break;
    case Breathe: {
        const unsigned phase = unsigned(ms % 3600);
        level = level * (phase <= 1800 ? phase : 3600 - phase) / 1800;
        break;
    }
    case Cycle: color = wheel(unsigned(ms / 1200 % 6) * 60); break;
    case Alarm: {
        const uint32_t until = alarmUntil.load(std::memory_order_relaxed);
        const unsigned phase = unsigned(ms % 840);
        const bool pulse = phase < 125 || (phase >= 215 && phase < 340);
        color = until && int32_t(until - uint32_t(ms)) > 0 && pulse ? 0xff0000 : 0;
        break;
    }
    case Off: level = 0; break;
    default: break;
    }
    const auto scale = [level](uint32_t byte) { return byte * level / 25; };
    color = (scale(color >> 16) << 16) | (scale((color >> 8) & 255) << 8) | scale(color & 255);
    if (color != shown && sendPixel(color)) shown = color;
}
bool begin() {
    if (timer) return true;
    rmt_tx_channel_config_t tx{};
    tx.gpio_num = Pin;
    tx.clk_src = RMT_CLK_SRC_DEFAULT;
    tx.resolution_hz = Resolution;
    tx.mem_block_symbols = 48;
    tx.trans_queue_depth = 1;
    if (rmt_new_tx_channel(&tx, &channel) != ESP_OK) return false;
    rmt_copy_encoder_config_t copy{};
    bool enabled = false;
    if (rmt_new_copy_encoder(&copy, &encoder) == ESP_OK && rmt_enable(channel) == ESP_OK) {
        enabled = true;
        esp_timer_create_args_t task{};
        task.callback = tick;
        task.name = "rgb-led";
        task.skip_unhandled_events = true;
        if (sendPixel(0) && esp_timer_create(&task, &timer) == ESP_OK &&
            esp_timer_start_periodic(timer, 40000) == ESP_OK) return true;
    }
    if (timer) { esp_timer_delete(timer); timer = nullptr; }
    if (enabled) rmt_disable(channel);
    if (encoder) { rmt_del_encoder(encoder); encoder = nullptr; }
    rmt_del_channel(channel);
    channel = nullptr;
    return false;
}
constexpr char Page[] = R"html(<!doctype html>
<html lang="pl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>RGB LED · OpenOSC</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0d121d;color:#eef3ff;font:16px/1.5 system-ui}
main{width:min(720px,100% - 32px);margin:28px auto}a{color:#8fddff}h1{font-size:clamp(2rem,7vw,3.8rem);margin:.65em 0 .2em;letter-spacing:-.05em}
section{padding:clamp(16px,5vw,32px);border:1px solid #33425d;border-radius:20px;background:#161f30}
.preview{display:flex;align-items:center;gap:16px;margin-bottom:24px;color:#c3d1e8}.dot{width:24px;height:24px;border:1px solid #aac2e1;border-radius:50%;background:#293348}
label{display:grid;gap:6px;margin:12px 0}input[type=range]{width:100%;accent-color:#7fdcff}input[type=color]{height:46px;width:92px;background:#202d44;border:1px solid #506486;border-radius:8px}
.actions{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}button{background:#202d44;color:#eef3ff;font:inherit;border:1px solid #506486;border-radius:8px;padding:8px 12px;min-height:44px;cursor:pointer}
button[aria-pressed=true]{background:#8cddff;color:#0b1b2b;border-color:#8cddff}button:disabled{opacity:.55}
:focus-visible{outline:2px solid #8cddff;outline-offset:3px}p{color:#c3d1e8}h2{font-size:1.15rem;margin:22px 0 0}
</style>
<main><a href="/">Ustawienia ESP32</a><h1>RGB LED</h1><p>Dioda na płytce ESP32‑S3 · GPIO48</p>
<section><div class="preview"><span class="dot" id="dot" aria-hidden="true"></span><strong id="active">Odczyt stanu…</strong></div>
<label>Kolor <input type="color" id="color" value="#52dfff"></label>
<label>Jasność <input type="range" min="0" max="25" value="25" id="level"><output id="percent">100%</output></label>
<div class="actions"><button type="button" data-mode="0">Wyłącz</button><button type="button" data-mode="1">Stały kolor</button></div>
<h2>Efekty demo</h2><div class="actions"><button type="button" data-mode="2">Tęcza</button><button type="button" data-mode="3">Oddychanie</button><button type="button" data-mode="4">Sekwencja kolorów</button></div>
<h2>Alarm ZOYI</h2>
<p>Podwójne czerwone błyski przy |DC| &gt; 100 V lub AC / AC VFC ≥ 220 V.</p>
<div class="actions"><button type="button" data-mode="5">Alarm napięcia</button></div>
<p id="reading" role="status"></p>
<p>Wymaga aktywnej karty i połączenia SCPI WebSocket. Zgaszona dioda nie potwierdza braku napięcia.</p>
<p role="status" id="status"></p></section></main>
<script>
const el=id=>document.getElementById(id);
const buttons=[...document.querySelectorAll('[data-mode]')];
const color=el('color'),level=el('level'), status=el('status');
let mode=0, busy=false, monitor, alarmActive=false;
const reading=el('reading');
const show=value=>{reading.textContent=value;};
function parseSample(line){
 const fields=line.trim().split(',');
 if(fields.length!==11)return null;
 const [fn, number, health,,,,,hold,relative,,stamp]=fields;
 const dc=fn==='0', ac=fn==='1'||fn==='14';
 const value=Number(number);
 if((!dc&&!ac)||health!=='0'||hold!=='0'||relative!=='0'||!number||!Number.isFinite(value)||!Number(stamp))return null;
 return {value,type:dc?'DC':fn==='14'?'AC VFC':'AC',high:dc?Math.abs(value)>100:Math.abs(value)>=220};
}
function stopMonitor(){
 const old=monitor;
 monitor=undefined;alarmActive=false;
 if(old)old.close();
}
async function publishAlarm(active){
 const body=new URLSearchParams({alarm:active?'1':'0'});
 const response=await fetch('/rgb-led/state',{method:'POST',body,signal:AbortSignal.timeout(1800)});
 if(!response.ok)throw Error();
}
function startMonitor(){
 if(monitor)return;
 const url=new URL('/scpi',location.href);
 url.protocol='ws:';url.port='5026';
 const ws=monitor=new WebSocket(url), decoder=new TextDecoder();
 let buffer='', waiting=false, timer, watchdog, failure='';
 ws.binaryType='arraybuffer';
 show('Łączenie z ZOYI…');
 function timeout(){failure='Brak aktualnego odczytu ZOYI';ws.close(4000);}
 function query(){
  if(monitor!==ws||ws.readyState!==WebSocket.OPEN)return;
  waiting=true;ws.send('SYST:DMM:RES?\n');watchdog=setTimeout(timeout,3000);
 }
 watchdog=setTimeout(timeout,3000);
 ws.onopen=()=>{clearTimeout(watchdog);query();};
 ws.onmessage=async event=>{
  if(monitor!==ws||!waiting)return;
  buffer+=typeof event.data==='string'?event.data:decoder.decode(event.data,{stream:true});
  if(buffer.length>1024){failure='Nieprawidłowa odpowiedź ZOYI';ws.close(4001);return;}
  const end=buffer.indexOf('\n');if(end<0)return;
  waiting=false;clearTimeout(watchdog);
  const sample=parseSample(buffer.slice(0,end));
  buffer='';
  try{
   await publishAlarm(Boolean(sample?.high));
   if(monitor!==ws)return;
   alarmActive=Boolean(sample?.high);
   const volts=sample?.value.toLocaleString('pl-PL',{maximumFractionDigits:3});
   show(sample?sample.type+' · '+volts+' V · '+(sample.high?'WYSOKIE NAPIĘCIE':'poniżej progu alarmu'):
      'Brak poprawnego odczytu. Wybierz napięcie DC, AC lub AC VFC i wyłącz HOLD oraz REL.');
   render();
   timer=setTimeout(query,450);
  }catch{failure='ESP32 nie potwierdził alarmu';ws.close(4002);}
 };
 ws.onclose=()=>{
  clearTimeout(timer);clearTimeout(watchdog);
  if(monitor!==ws)return;
  stopMonitor();render();
  show((failure||'Rozłączono ZOYI')+'. Sprawdź usługę SCPI i kliknij Alarm napięcia, aby połączyć ponownie.');
 };
}
function render(){
 el('percent').textContent=Number(level.value)*4+'%';
 el('active').textContent=buttons[mode].textContent;
 for(const button of buttons)button.setAttribute('aria-pressed',String(Number(button.dataset.mode)===mode));
 const lit=(mode===5?alarmActive:mode)&&Number(level.value);
 el('dot').style.background=lit?(mode===5?'#ff3030':mode===2||mode===4?'conic-gradient(red,yellow,lime,cyan,blue,magenta,red)':color.value):'#293348';
 el('dot').style.boxShadow=lit?'0 0 '+(6+Number(level.value))+'px '+(mode===5?'#ff3030':mode===2||mode===4?'#a4a8f4':color.value):'none';
}
function disable(value){busy=value;for(const control of [...buttons,color,level])control.disabled=value;}
async function sync(next){
 if(busy)return;
 disable(true);
 try{
  const args=next===undefined?{}:{method:'POST',body:new URLSearchParams({mode:next,color:color.value.slice(1),level:level.value})};
  const response=await fetch('/rgb-led/state',args);
  if(!response.ok)throw Error();
  const data=await response.json();
  mode=data.mode;level.value=data.level;color.value='#'+data.color;
  if(mode===5)startMonitor();else{stopMonitor();show('');}
  render();status.textContent='';
 }catch{status.textContent='ESP32 nie potwierdził ustawienia. Wczytaj stronę ponownie lub ponów próbę.';}
 finally{disable(false);}
}
for(const button of buttons)button.onclick=()=>sync(Number(button.dataset.mode));
level.oninput=render;level.onchange=()=>sync(mode);color.onchange=()=>sync(mode||1);
window.addEventListener('pagehide',stopMonitor);
document.addEventListener('visibilitychange',()=>{
 if(document.hidden&&mode===5){stopMonitor();render();}
 else if(!document.hidden&&mode===5)startMonitor();
});
sync();
</script></html>)html";

esp_err_t reply(httpd_req_t *req) {
    const uint32_t value = state.load(std::memory_order_relaxed);
    char json[64];
    std::snprintf(json, sizeof json, R"json({"mode":%u,"level":%u,"color":"%06x"})json",
                  unsigned(value >> 29), unsigned((value >> 24) & 31), unsigned(value & 0xffffff));
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}
}
esp_err_t rgbLedPage(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, Page, sizeof Page - 1);
}
esp_err_t rgbLedState(httpd_req_t *req, bool write) {
    if (!write) return reply(req);
    char body[80], color[7];
    uint32_t mode, level, rgb = 0;
    const auto invalid = [req] { return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid LED settings"); };
    if (!req->content_len || req->content_len >= sizeof body) return invalid();
    size_t read = 0;
    while (read < req->content_len) {
        const int got = httpd_req_recv(req, body + read, req->content_len - read);
        if (got <= 0) return invalid();
        read += got;
    }
    if (std::memchr(body, 0, read)) return invalid();
    body[read] = 0;
    char heartbeat[2];
    if (field(body, "alarm", heartbeat, sizeof heartbeat)) {
        if (std::strcmp(heartbeat, "0") && std::strcmp(heartbeat, "1")) return invalid();
        if ((state.load(std::memory_order_relaxed) >> 29) != Alarm)
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Alarm mode disabled");
        alarmUntil.store(heartbeat[0] == '1' ? uint32_t(esp_timer_get_time() / 1000) + 2500u : 0u,
                         std::memory_order_relaxed);
        return reply(req);
    }
    if (!number(body, "mode", mode, Modes - 1) || !number(body, "level", level, 25) ||
        !field(body, "color", color, sizeof color) || std::strlen(color) != 6) return invalid();
    for (unsigned i = 0; i < 6; ++i) {
        const int value = hex(color[i]);
        if (value < 0) return invalid();
        rgb = (rgb << 4) | unsigned(value);
    }
    if (!begin()) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "LED driver unavailable");
    if (mode != Alarm || (state.load(std::memory_order_relaxed) >> 29) != Alarm)
        alarmUntil.store(0, std::memory_order_relaxed);
    state.store((mode << 29) | (level << 24) | rgb, std::memory_order_relaxed);
    return reply(req);
}
}
