#pragma once
static const char gamePage[] PROGMEM = R"game(<!doctype html>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>PwnStick • Gamepad</title>
<style>
*{box-sizing:border-box;user-select:none;-webkit-user-select:none;touch-action:none;-webkit-tap-highlight-color:transparent}
body{margin:0;background:#101420;color:#eef2ff;font:600 14px system-ui;overflow:hidden}
main{height:100vh;height:100dvh;display:flex;flex-direction:column;justify-content:space-between;
padding:max(8px,env(safe-area-inset-top)) max(14px,env(safe-area-inset-right)) max(12px,env(safe-area-inset-bottom)) max(14px,env(safe-area-inset-left));
background:radial-gradient(ellipse at top,#303850,transparent 80%)}
header,section,footer{display:flex;align-items:center;justify-content:space-between;gap:8px}
button,a{font:inherit;text-decoration:none;color:inherit;background:#30384d;border:1px solid #ffffff25;border-radius:14px;padding:10px 14px}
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
</style>
<main>
<header><a href="/">‹ Exit</a><output>Connecting…</output><button id="full">Fullscreen</button></header>
<header><button class="shoulder" data-bit="8">L</button><small>Rotate for landscape</small><button class="shoulder" data-bit="9">R</button></header>
<section>
<div class="cluster" id="directions">
<button class="top" data-bit="0">▲</button><button class="bottom" data-bit="1">▼</button>
<button class="left" data-bit="2">◀</button><button class="right" data-bit="3">▶</button>
</div>
<div class="cluster" id="face">
<button class="right" data-bit="4">A</button><button class="bottom" data-bit="5">B</button>
<button class="top" data-bit="6">X</button><button class="left" data-bit="7">Y</button>
</div>
</section>
<footer><button data-bit="10">SELECT</button><button data-bit="11">START</button></footer>
</main>
<script>
const statusLine=document.querySelector('output'), full=document.querySelector('#full');
const directions=document.querySelector('#directions'), buttons=document.querySelectorAll('[data-bit]');
const fingers=new Map();
let socket, ready=false, held=0, retry;
function send(){
  if(ready && socket.readyState===1) socket.send('G:'+held.toString(16).padStart(3,'0'));
}
function refresh(){
  let next=0;
  for(const bits of fingers.values()) next|=bits;
  if(next===held) return;
  held=next;
  buttons.forEach(b=>b.classList.toggle('on',!!(held & (1<<b.dataset.bit))));
  send();
}
function clearPad(){fingers.clear();refresh()}
function connect(){
  clearTimeout(retry);
  if(document.hidden || (socket && socket.readyState<2)) return;
  const ws=socket=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>ws.send('G:join');
  ws.onmessage=({data})=>{
    if(ws!==socket) return;
    if(!data.startsWith("G:")) return;
    const [,player,mode]=data.split(':');
    ready=player==='1'||player==='2';
    if(ready) statusLine.textContent='Player '+player+' · '+mode;
    else {
      clearPad();
      statusLine.textContent=player==='0'?'Both slots busy':'Rejoining…';
      retry=setTimeout(()=>{if(ws.readyState===1) ws.send('G:join')},1000);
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
document.oncontextmenu=e=>e.preventDefault();
function track(e){
  const x=e.clientX,y=e.clientY;
  const r=directions.getBoundingClientRect();
  const dx=(x-r.left)/r.width-.5,dy=(y-r.top)/r.height-.5;
  let bits=0;
  if(Math.abs(dx)<=.5 && Math.abs(dy)<=.5){
    const threshold=Math.max(.09,Math.max(Math.abs(dx),Math.abs(dy))*.42);
    if(Math.abs(dx)>threshold) bits|=dx<0?4:8;
    if(Math.abs(dy)>threshold) bits|=dy<0?1:2;
  }else{
    const b=document.elementFromPoint(x,y)?.closest('[data-bit]');
    if(b) bits=1<<b.dataset.bit;
  }
  fingers.set(e.pointerId,bits);refresh();
}
document.onpointerdown=e=>{
  if(!ready || !e.target.closest('#directions,[data-bit]')) return;
  e.target.setPointerCapture(e.pointerId);track(e);
};
document.onpointermove=e=>{if(fingers.has(e.pointerId)) track(e)};
document.onpointerup=document.onpointercancel=document.onlostpointercapture=e=>{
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
