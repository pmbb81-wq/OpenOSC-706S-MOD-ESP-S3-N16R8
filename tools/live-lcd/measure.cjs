const fs=require('node:fs');
const host=process.argv[2] ?? '192.168.8.109';
const ws=new WebSocket('ws://'+host+':5026/scpi');
ws.binaryType='arraybuffer';
let pending;
ws.onmessage = ({data}) => {
  if(!pending)return;
  pending.buffer=Buffer.concat([pending.buffer,Buffer.from(data)]);
  const b=pending.buffer;
  let length;
  if(b[0]===35) {
    if(b.length<2)return;
    const digits=b[1]-48;
    if(b.length<2+digits)return;
    length=2+digits+Number(b.subarray(2,2+digits).toString());
  } else length=b.indexOf(10);
  if(length<0||b.length<=length)return;
  pending.resolve(b);
};
function query(command) {
  return new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>reject(Error(command+' timed out')),14000);
    pending={buffer:Buffer.alloc(0),resolve:b=>{clearTimeout(timer);pending=null;resolve(b);}};
    ws.send(command+'\n');
  });
}
async function shot(command) {
  const started=performance.now();
  const b=await query(command);
  const ms=Math.round(performance.now()-started);
  if(b[0]!==35)return {reply:b.toString().trim(),ms};
  const image=b.subarray(2+b[1]-48,-1);
  return {bytes:image.length,ms,image};
}
async function pair(label) {
  for(const [suffix,cmd] of [['bmp','DISP:DATA?'],['jpg','DISP:DATA:JPEG?']]) {
    const {image,...result}=await shot(cmd);
    if(image)fs.writeFileSync('build/live-lcd-'+label+'.'+suffix,image);
    console.log(label,suffix,result);
  }
}
ws.onopen=async()=>{
  let original;
  try {
    original=(await query('SYST:MODE?')).toString().trim();
    if(original!=='DMM') {ws.send('SYST:MODE DMM\n');await query('*OPC?');}
    await pair('dmm');
    if(process.argv.includes('--screens')) {
      ws.send('SYST:KEY MENU\n');await query('*OPC?');
      await pair('menu');
      ws.send('SYST:MODE SCOP\n');await query('*OPC?');
      await pair('scope');
    }
  } catch(e) {console.error(e);process.exitCode=1;}
  finally { if(original&&process.argv.includes('--screens'))ws.send('SYST:MODE '+original+'\n');ws.close(); }
};
ws.onerror=()=>{console.error('WebSocket unavailable or another SCPI session is active');process.exitCode=1;};
