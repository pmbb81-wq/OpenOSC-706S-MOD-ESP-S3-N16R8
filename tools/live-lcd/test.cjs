const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');

const html = fs.readFileSync('src/esp32c3/main/live_lcd.hpp', 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
let painted = 0, socket, timers = new Map(), seq = 0;
const ctx = {
  createImageData: () => ({data: new Uint8ClampedArray(320*240*4)}),
  putImageData: () => painted++,
  drawImage: () => painted++,
};
const el = {lcd: {getContext: () => ctx, addEventListener() {}}, format: {value:'Auto'}, delay:{value:'0'}, start:{}, stop:{}, status:{}};
class Socket {
  constructor() { socket=this; this.sent=[]; }
  send(data) { this.sent.push(data); }
  close() { this.closed=true; }
}
vm.runInNewContext(script, {
  document: {getElementById: id=>el[id]}, WebSocket:Socket, location:{hostname:'device'},
  setTimeout: fn=>{timers.set(++seq,fn); return seq;}, clearTimeout: id=>timers.delete(id),
  performance:{now:()=>10}, TextEncoder, addEventListener:()=>{},
  createImageBitmap:async()=>({width:320,height:240,close(){}}), Blob,
});
async function send(data) { await socket.onmessage({data:new Uint8Array(data).buffer}); }
async function test() {
  el.start.onclick(); socket.onopen();
  assert.equal(socket.sent[0], 'DISP:DATA:JPEG?\n');
  await send(Buffer.from('NA')); await send(Buffer.from('N\n'));
  assert.equal(socket.sent[1], 'DISP:DATA?\n');
  const bmp=Buffer.alloc(153666);
  bmp.write('BM');bmp.writeUInt32LE(66,10);bmp.writeInt32LE(320,18);bmp.writeInt32LE(-240,22);bmp.writeUInt16LE(16,28);
  const block=Buffer.concat([Buffer.from('#6153666'),bmp,Buffer.from('\n')]);
  for(let i=0;i<block.length;i+=257) await send(block.subarray(i,i+257));
  assert.equal(painted,1);
  assert.match(el.status.textContent,/^0 ms · — FPS$/);
  assert.equal(socket.sent.length,2);
  el.stop.onclick();
  el.format.value='JPEG';el.start.onclick();socket.onopen();
  await send(Buffer.from('#14'));await send([255,216]);assert.equal(painted,1);
  socket.onclose();assert.match(el.status.textContent,/Rozłączono/);
  await send([255,217,10]);assert.equal(painted,1);
  el.start.onclick();socket.onopen();
  await send(Buffer.from('#14'));await send([255,216,255,217,10]);assert.equal(painted,2);
  assert.match(el.status.textContent,/^0 ms · — FPS$/);
  console.log('Fragmented BMP/JPEG, Auto fallback, interrupted frame and disconnect passed');
}
test().catch(error=>{console.error(error);process.exitCode=1;});
