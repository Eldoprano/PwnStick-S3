#pragma once
static const char gamePage[] PROGMEM = R"game(<!doctype html>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>PwnStick • Gamepad</title>
<style>
*{box-sizing:border-box;user-select:none;-webkit-user-select:none;touch-action:none;-webkit-touch-callout:none;-webkit-user-drag:none;-webkit-tap-highlight-color:transparent}
body{margin:0;background:#101420;color:#eef2ff;font:600 14px system-ui;overflow:hidden}
main{height:100vh;height:100dvh;display:flex;flex-direction:column;justify-content:space-between;
padding:max(8px,env(safe-area-inset-top)) max(14px,env(safe-area-inset-right)) max(12px,env(safe-area-inset-bottom)) max(14px,env(safe-area-inset-left));
background:radial-gradient(ellipse at top,#303850,transparent 80%)}
header,section,footer{display:flex;align-items:center;justify-content:space-between;gap:8px}
select,button,a{font:inherit;text-decoration:none;color:inherit;background:#30384d;border:1px solid #ffffff25;border-radius:14px;padding:10px 14px}
output{color:#74edcc;text-align:center}
[data-bit]{box-shadow:0 5px #090d16,inset 0 2px #ffffff20;font-weight:800}
.shoulder{width:26%;font-size:18px}
.cluster{width:min(39vw,58vh);aspect-ratio:1;position:relative;border-radius:50%;background:#090d1644}
.cluster button{position:absolute;width:34%;height:34%;padding:0;font-size:clamp(18px,6vmin,36px)}
.top{left:33%;top:0}.bottom{left:33%;bottom:0}.left{left:0;top:33%}.right{right:0;top:33%}
#face button{border-radius:50%;color:#141926}
#face .right{background:#ff7684}#face .bottom{background:#ffcd64}#face .top{background:#71bbff}#face .left{background:#62dfbd}
.on{transform:translateY(4px);filter:brightness(1.4);outline:3px solid white}
footer{justify-content:center}footer button{font-size:12px;letter-spacing:1px;min-width:90px}
small{color:#b4bfd9;text-align:center}
@media(orientation:landscape){.cluster{width:min(39vw,calc(100dvh - 155px))}small{display:none}}
@media(orientation:portrait){header{font-size:12px}.cluster{width:44vw}section{flex:1}footer{margin-bottom:10vh}}
select{max-width:44%;padding:8px;color:#74edcc;background:#151d30}
#directions svg{display:block;width:50%;margin:auto;pointer-events:none;fill:currentColor}
.bottom svg{rotate:180deg}.left svg{rotate:-90deg}.right svg{rotate:90deg}
.retro #face .top,.retro #face .left,.analog #directions button{display:none}
.retro .shoulder{visibility:hidden}
.retro #face button{width:45%;height:45%}
.retro #face .bottom{left:0;bottom:12%}.retro #face .right{top:12%}
.analog #directions{box-shadow:inset 0 0 0 2px #74edcc66,inset 0 0 32px #070c19;
background:linear-gradient(#394359,#394359) center/1px 100% no-repeat,
linear-gradient(#394359,#394359) center/100% 1px no-repeat,#101726}
#knob{display:none;position:absolute;inset:30%;border-radius:50%;border:2px solid #74edcc;
background:radial-gradient(circle at 42% 30%,#495976,#212b40);box-shadow:0 5px 10px #0009;pointer-events:none}
.analog #knob{display:block}
@media(max-width:400px){select{font-size:12px;padding:7px 2px}}
</style>
<main>
<header><a href="/">‹ Exit</a><output>Connecting…</output><button id="full">Fullscreen</button></header>
<header><button class="shoulder" data-bit="8">L</button><select id="layout" aria-label="Controller layout">
<option value="classic">Classic</option><option value="retro">Retro</option>
<option value="analog" disabled>Analog · USB</option></select><button class="shoulder" data-bit="9">R</button></header>
<section>
<div class="cluster" id="directions"><span id="knob"></span>
<button class="top" data-bit="0" aria-label="Up"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4 22 15H2Z"/></svg></button><button class="bottom" data-bit="1" aria-label="Down"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4 22 15H2Z"/></svg></button>
<button class="left" data-bit="2" aria-label="Left"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4 22 15H2Z"/></svg></button><button class="right" data-bit="3" aria-label="Right"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4 22 15H2Z"/></svg></button>
</div>
<div class="cluster" id="face">
<button class="right" data-bit="4">A</button><button class="bottom" data-bit="5">B</button>
<button class="top" data-bit="6">X</button><button class="left" data-bit="7">Y</button>
</div>
</section>
<footer><select id="seat" aria-label="Player slot">
<option value="">Auto</option><option value="1">P1</option><option value="2">P2</option>
<option value="3">P3</option><option value="4">P4</option></select><button data-bit="10">SELECT</button><button data-bit="11">START</button></footer>
</main>
<script>
const statusLine=document.querySelector('output'), full=document.querySelector('#full');
const directions=document.querySelector('#directions'), buttons=document.querySelectorAll('[data-bit]');
const fingers=new Map();
const layout=document.querySelector('#layout'), knob=document.querySelector('#knob');
let stickId=null, axisX=0, axisY=0;
const hex=n=>n.toString(16).padStart(2,'0');
function stick(x,y){
  if(x===axisX && y===axisY) return;
  axisX=x;axisY=y;
  knob.style.transform='translate('+x*75/127+'%,'+y*75/127+'%)';
  send();
}
layout.onchange=()=>{
  clearPad();
  document.body.className=layout.value;
  send();
};
let socket, ready=false, held=0, retry;
function send(){
  if(!ready || socket.readyState!==1) return;
  const axes=layout.value==='analog'?hex(axisX+127)+hex(axisY+127):'';
  socket.send('G:'+held.toString(16).padStart(3,'0')+axes);
}
function refresh(){
  let next=0;
  for(const bits of fingers.values()) next|=bits;
  if(next===held) return;
  held=next;
  buttons.forEach(b=>b.classList.toggle('on',!!(held & (1<<b.dataset.bit))));
  send();
}
function clearPad(){
  stickId=null;fingers.clear();axisX=axisY=0;
  knob.style.transform='none';
  held=-1;refresh();
}
const seat=document.querySelector('#seat');
seat.onchange=()=>{
  leave();
  statusLine.textContent='Joining…';
  connect();
};
function connect(){
  clearTimeout(retry);
  if(document.hidden || (socket && socket.readyState<2)) return;
  const ws=socket=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>ws.send('G:join'+seat.value);
  ws.onmessage=({data})=>{
    if(ws!==socket) return;
    if(!data.startsWith("G:")) return;
    const [,player,mode]=data.split(':');
    if(mode){
      seat.options[3].disabled=seat.options[4].disabled=mode==='BLE';
      if(mode==='BLE' && Number(seat.value)>2) seat.value='';
    }
    ready=/^[1-4]$/.test(player);
    if(ready){
      layout.options[2].disabled=mode!=='USB';
      if(mode!=='USB' && layout.value==='analog'){
        layout.value='classic';layout.onchange();
      }
      statusLine.textContent='Player '+player+' · '+mode;
    }
    else {
      clearPad();
      statusLine.textContent=player==='0'?(seat.value?'P'+seat.value+' busy':'All slots busy'):'Rejoining…';
      retry=setTimeout(()=>{if(ws.readyState===1) ws.send('G:join'+seat.value)},1000);
    }
  };
  ws.onclose=()=>{
    if(ws!==socket) return;
    ready=false;clearPad();statusLine.textContent='Reconnecting…';
    retry=setTimeout(connect,800);
  };
}
setInterval(send,350);
function leave(){clearPad();ready=false;socket?.close()}
window.onpagehide=leave;
window.onpageshow=connect;
document.onvisibilitychange=()=>document.hidden?leave():connect();
window.onblur=clearPad;
window.onresize=clearPad;
for(const event of ['selectstart','contextmenu','dragstart'])
  document.addEventListener(event,e=>e.preventDefault());
function track(e){
  const x=e.clientX,y=e.clientY;
  const r=directions.getBoundingClientRect();
  const dx=(x-r.left)/r.width-.5,dy=(y-r.top)/r.height-.5;
  if(e.pointerId===stickId){
    // Radial dead zone, continuous response, and a circular outer limit.
    const radius=Math.hypot(dx,dy);
    const strength=Math.min(1,Math.max(0,(radius-.03)/.37));
    const scale=radius?127*strength/radius:0;
    stick(Math.round(dx*scale),Math.round(dy*scale));
    return;
  }
  let bits=0;
  if(Math.abs(dx)<=.5 && Math.abs(dy)<=.5){
    if(layout.value!=='analog'){
      const threshold=Math.max(.09,Math.max(Math.abs(dx),Math.abs(dy))*.42);
      if(Math.abs(dx)>threshold) bits|=dx<0?4:8;
      if(Math.abs(dy)>threshold) bits|=dy<0?1:2;
    }
  }else{
    const b=document.elementFromPoint(x,y)?.closest('[data-bit]');
    if(b) bits=1<<b.dataset.bit;
  }
  fingers.set(e.pointerId,bits);refresh();
}
document.onpointerdown=e=>{
  if(!ready || !e.target.closest('#directions,[data-bit]')) return;
  e.preventDefault();
  if(layout.value==='analog' && e.target.closest('#directions')){
    if(stickId!==null) return;
    stickId=e.pointerId;
  }
  e.target.setPointerCapture(e.pointerId);track(e);
};
document.onpointermove=e=>{if(stickId===e.pointerId || fingers.has(e.pointerId)) track(e)};
document.onpointerup=document.onpointercancel=document.onlostpointercapture=e=>{
  if(stickId===e.pointerId){stickId=null;stick(0,0)}
  if(fingers.delete(e.pointerId)) refresh();
};
full.onclick=async()=>{
  try{
    if(document.fullscreenElement) await document.exitFullscreen();
    else await document.documentElement.requestFullscreen();
  }catch{
    full.textContent='Browser limited';
    alert('Open this page in your regular browser. If fullscreen is unavailable, try adding it to your Home Screen.');
  }
};
document.onfullscreenchange=()=>full.textContent=document.fullscreenElement?'Restore':'Fullscreen';
connect();
</script>)game";
