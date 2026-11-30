'use strict';
/* Local Web Bluetooth dashboard. Serve from http://localhost (secure context) in Chrome/Edge. No cloud. */
const SVC='12345678-1234-5678-1234-56789abcdef0', U=n=>`12345678-1234-5678-1234-56789abcdef${n}`;
const STATE=['NORMAL','WARNING','HAZARD','CRITICAL'], ETYPE={1:'Motion IRQ',2:'Sample',3:'Recovery',4:'Fault',5:'Boot'};
const BITS=[[1,'MOTION'],[2,'TILT'],[4,'SHOCK'],[8,'TEMP_HI'],[16,'TEMP_LO'],[32,'PRESSURE'],[64,'HUMIDITY'],[128,'FAULT']];
const $=id=>document.getElementById(id); let dev,srv,chars={},hist={t:[],e:[]},events=[];
const log=m=>{const l=$('log');l.textContent=`${new Date().toLocaleTimeString()} ${m}\n`+l.textContent.slice(0,3000)};
const flags=b=>BITS.filter(x=>b&x[0]).map(x=>x[1]).join(' ')||'—';
function setConn(on){const c=$('conn');c.textContent=on?'Connected':'Disconnected';c.className='pill '+(on?'on':'off');
  $('btnConnect').disabled=on;['btnDisc','btnSample','btnClear'].forEach(i=>$(i).disabled=!on)}
function parseTel(v){ // 20 B, little-endian: ver,state,sev,hazBits,statusBits,envKind,i16 temp(0.01C),u32 env,i16 ax,ay,az,u16 evtCount
  if(v.byteLength<20||v.getUint8(0)!==1)return null;
  return {state:v.getUint8(1),sev:v.getUint8(2),bits:v.getUint8(3),st:v.getUint8(4),kind:v.getUint8(5),temp:v.getInt16(6,true)/100,
    env:v.getUint32(8,true),ax:v.getInt16(12,true),ay:v.getInt16(14,true),az:v.getInt16(16,true),cnt:v.getUint16(18,true)}}
function showTel(t){
  const s=STATE[t.state]||'?';$('hazard').textContent=s;$('hazard').className='big '+s;$('bits').textContent=flags(t.bits);
  $('temp').textContent=t.st&1?t.temp.toFixed(2):'n/a';
  const rh=t.kind===2;$('envLabel').textContent=rh?'Humidity':'Pressure';$('envUnit').textContent=rh?'%RH':'hPa';$('cEnvT').textContent=rh?'Humidity trend':'Pressure trend';
  const ev=rh?t.env/100:t.env/100; $('env').textContent=t.st&1?ev.toFixed(1):'n/a'; // Pa/100=hPa ; 0.01%/100=%
  $('acc').textContent=`${t.ax}, ${t.ay}, ${t.az}`;
  const h2=t.ax*t.ax+t.ay*t.ay,z2=t.az*t.az;$('tilt').textContent='tilt ≥45°: '+(h2>=z2?'YES':'no')+' (integer test az² ≤ ax²+ay²)';
  $('d_stat').textContent=[t.st&1?'env OK':'env n/a',t.st&2?'MPU FAULT':'MPU OK',t.st&4?'ENV FAULT':''].join(' ');
  if(t.st&1){hist.t.push(t.temp);hist.e.push(ev);[hist.t,hist.e].forEach(a=>a.length>120&&a.shift());draw($('cT'),hist.t);draw($('cP'),hist.e)}}
function draw(cv,d){const g=cv.getContext('2d'),w=cv.width,h=cv.height;g.clearRect(0,0,w,h);if(d.length<2)return;
  const mn=Math.min(...d),mx=Math.max(...d),r=(mx-mn)||1;g.strokeStyle='#1c7ed6';g.lineWidth=2;g.beginPath();
  d.forEach((v,i)=>{const x=i*(w-10)/(d.length-1)+5,y=h-10-(v-mn)/r*(h-20);i?g.lineTo(x,y):g.moveTo(x,y)});g.stroke();
  g.fillStyle=getComputedStyle(document.body).color;g.font='11px sans-serif';g.fillText(mx.toFixed(1),4,12);g.fillText(mn.toFixed(1),4,h-2)}
function parseEvt(v){return v.byteLength>=10?{seq:v.getUint16(0,true),type:v.getUint8(2),state:v.getUint8(3),bits:v.getUint8(4),up:v.getUint32(6,true)}:null}
function addEvt(e){events.unshift(e);const r=$('events').tBodies[0].insertRow(0);
  [e.seq,new Date().toLocaleTimeString(),ETYPE[e.type]||e.type,STATE[e.state],flags(e.bits),e.up+' s'].forEach(x=>r.insertCell().textContent=x);
  if(events.length>200){events.pop();$('events').tBodies[0].deleteRow(-1)}}
function showDiag(v){if(v.byteLength<16)return;$('d_up').textContent=v.getUint32(0,true)+' s';$('d_irq').textContent=v.getUint16(4,true);$('d_wake').textContent=v.getUint16(6,true);
  $('d_i2c').textContent=v.getUint16(8,true)+' / '+v.getUint16(10,true);$('d_smp').textContent=v.getUint16(12,true);
  $('d_mpu').textContent='0x'+v.getUint8(14).toString(16);$('d_env').textContent='0x'+v.getUint8(15).toString(16)}
async function connect(){
  try{dev=await navigator.bluetooth.requestDevice({filters:[{services:[SVC]}],optionalServices:[SVC]});
    dev.addEventListener('gattserverdisconnected',()=>{setConn(false);log('Disconnected')});
    srv=await dev.gatt.connect();const s=await srv.getPrimaryService(SVC);
    for(const [k,n] of [['tel',1],['evt',2],['diag',3],['ctl',4]])chars[k]=await s.getCharacteristic(U(n));
    chars.tel.addEventListener('characteristicvaluechanged',e=>{const t=parseTel(e.target.value);t&&showTel(t);refreshDiag()});
    chars.evt.addEventListener('characteristicvaluechanged',e=>{const x=parseEvt(e.target.value);x&&addEvt(x)});
    await chars.tel.startNotifications();await chars.evt.startNotifications();
    const t=parseTel(await chars.tel.readValue());t&&showTel(t);await refreshDiag();setConn(true);log('Connected to '+(dev.name||'device'))}
  catch(e){log('Error: '+e.message);setConn(false)}}
async function refreshDiag(){try{showDiag(await chars.diag.readValue())}catch(e){log('diag: '+e.message)}}
const cmd=async c=>{try{await chars.ctl.writeValue(Uint8Array.of(c))}catch(e){log('cmd: '+e.message)}};
$('btnConnect').onclick=connect;$('btnDisc').onclick=()=>dev&&dev.gatt.connected&&dev.gatt.disconnect();
$('btnSample').onclick=()=>cmd(2);$('btnClear').onclick=()=>cmd(1);
$('btnCsv').onclick=()=>{const c='seq,type,state,flags,uptime_s\n'+events.map(e=>[e.seq,ETYPE[e.type],STATE[e.state],flags(e.bits),e.up].join(',')).join('\n');
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([c],{type:'text/csv'}));a.download='hazard_events.csv';a.click()};
if(!navigator.bluetooth){log('Web Bluetooth unavailable: use Chrome/Edge on http://localhost');$('btnConnect').disabled=true}
