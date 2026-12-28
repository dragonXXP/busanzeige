#pragma once
// Simulator page. Both objects are drawn to the same scale: --mm is one real millimetre in pixels.
// The bus stop is the front view of the printed model (v2-druck: straight mast, panel beside its top), SVG units = mm, y = 160 - height.
static const char* SIM_PAGE = R"html(<!doctype html><html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Busanzeige Simulator</title>
<style>
:root{--wall:#b7c7cb;--seam:#a3b5ba;--wood:#d3a56b;--edge:#b88648;--ink:#2a1c0c;--black:#1d1e20;--red:#a0302c;--mm:5px;--k:.8}
*{box-sizing:border-box}
html,body{margin:0;min-height:100%}
body{display:flex;flex-direction:column;min-height:100vh;min-width:max-content;background:var(--wall);color:var(--ink);font:16px/1.4 "Helvetica Neue",Helvetica,Arial,sans-serif}
#scene{flex:1;display:flex;align-items:flex-end;justify-content:center;gap:calc(22*var(--mm));padding:32px 40px 0;position:relative;z-index:1;margin-bottom:-14px}
#stop{position:relative;flex:none;width:calc(164*var(--mm));height:calc(160*var(--mm))}
#stop svg{position:absolute;inset:0;width:100%;height:100%;overflow:visible}
/* display panel: own element, so a screenshot tool can pick it; only the canvas inside is touch */
/* bezel 86 x 60 mm, window 57.8 x 45.8 mm with the wide 20 mm border away from the mast */
#frame{position:absolute;left:calc(27.3*var(--mm));top:0;width:calc(86*var(--mm));height:calc(60*var(--mm));background:var(--black);border-radius:calc(1*var(--mm))}
#recess{position:absolute;left:calc(6.8*var(--mm));top:calc(6.6*var(--mm));width:calc(57.8*var(--mm));height:calc(45.8*var(--mm));
  background:#000;border:calc(.8*var(--mm)) solid;border-color:#0c0d0e #2b2d30 #34363a #131416}
#c{position:absolute;left:calc(6.9*var(--mm));top:calc(7.9*var(--mm));width:calc(57.6*var(--mm));height:calc(43.2*var(--mm));background:#000;cursor:pointer}

#phone{position:relative;flex:none;width:calc(433px*var(--k));height:calc(892px*var(--k))}
#phone::before{content:"";position:absolute;left:8%;right:8%;bottom:-4px;height:9px;border-radius:50%;background:#8e6330}
#body{position:absolute;left:0;top:0;width:433px;height:892px;transform:scale(var(--k));transform-origin:0 0;
  border-radius:74px;background:#0a0a0b;border:5px solid #5d6064;padding:15px;font-family:-apple-system,system-ui,sans-serif}
#body::before,#body::after{content:"";position:absolute;background:#4b4e52;width:4px;border-radius:2px}
#body::before{left:-9px;top:210px;height:66px;box-shadow:0 84px #4b4e52}
#body::after{right:-9px;top:250px;height:104px}
#glass{height:100%;display:flex;flex-direction:column;border-radius:54px;overflow:hidden;background:#f2f2f5;position:relative}
#status{flex:none;height:56px;background:var(--red);color:#fff;display:flex;justify-content:space-between;align-items:center;padding:6px 32px 0 46px;font-weight:600;font-size:17px}
#status svg{height:13px;margin-left:6px;fill:#fff}
#status .off{opacity:.3}
#island{position:absolute;top:12px;left:50%;width:122px;height:35px;margin-left:-61px;border-radius:18px;background:#000}
iframe{flex:1;width:100%;border:0;margin-top:-1px;background:linear-gradient(var(--red) 4px,#fff 0)}
#bar{flex:none;padding:10px 14px 0;border-top:1px solid #d2d2d7;color:#1c1c1e}
#bar form{display:flex;align-items:center;height:46px;border-radius:13px;background:#fff;box-shadow:0 0 0 1px #dedee3;padding:0 4px 0 14px}
#bar input{flex:1;min-width:0;border:0;background:none;font:17px -apple-system,system-ui,sans-serif;text-align:center;color:inherit;outline:0}
#bar form:focus-within{box-shadow:0 0 0 2px #0a6cff}
#bar button{border:0;background:none;padding:0;width:44px;height:44px;color:#0a6cff;cursor:pointer;border-radius:10px}
#bar button svg,#bar form>svg{width:22px;height:22px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;vertical-align:middle}
#bar form>svg{width:15px;color:#77777c}
#tools{display:flex;justify-content:space-between;padding:2px 14px 0}
#home{width:140px;height:5px;border-radius:3px;background:#1c1c1e;margin:4px auto 8px}

#table{flex:none;background:var(--wood);border-top:1px solid #e2bd8b;height:94px}
#edge{background:var(--edge);border-top:1px solid #9c6f38;min-height:64px;display:flex;align-items:center;justify-content:center;gap:32px;padding:10px 40px;position:fixed;left:0;right:0;bottom:0;z-index:2}
#edge:has(#msg:empty){display:none}
#msg{font-weight:700}
:focus-visible{outline:3px solid #0a6cff;outline-offset:2px}
#bar input:focus-visible{outline:0}
@media (prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<main id="scene">
<div id="stop">
<svg viewBox="-82 0 164 160" aria-hidden="true">
  <defs><pattern id="holes" width="5" height="5" patternUnits="userSpaceOnUse" x="-27.5" y="101"><circle cx="2.5" cy="2.5" r="1.1" fill="#b7c7cb"/></pattern></defs>
  <ellipse cx="0" cy="160" rx="83" ry="1.6" fill="#8e6330"/>
  <!-- straight mast, 13 mm wide; the panel sits beside its top -->
  <rect x="-67.7" y="0" width="13" height="143.8" rx=".6" fill="#1d1e20"/>
  <path d="M-67.3 143.8V.6" stroke="#3a3c40" stroke-width=".7"/>
  <!-- bench -->
  <g fill="#85888a">
    <path d="M-29 122H-26.5V143.8H-29ZM26.5 122H29V143.8H26.5Z" fill="#6d7072"/>
    <path d="M-31 98.5H31V125H-31Z"/><path d="M-27.5 101H27.5V121H-27.5Z" fill="url(#holes)"/>
    <path d="M-30 124H30V128.5H-30Z" fill="#999c9e"/><path d="M-30 127.3H30V128.5H-30Z" fill="#6d7072"/>
    <path d="M-32 112.5 -31 111H-28.5V143.8H-32ZM32 112.5 31 111H28.5V143.8H32Z" fill="#94979a"/>
  </g>
  <!-- bin with crumpled paper -->
  <path d="M50 117 52.5 113.2 56 114.6 59 112.4 62.6 114.8 65.6 113.4 68 117Z" fill="#f4f6f7"/>
  <path d="M52.5 113.2 55 117M59 112.4 58 117M62.6 114.8 64 117" stroke="#b9c0c4" stroke-width=".5"/>
  <path d="M48.4 118H69.6L67.6 143.8H50.4Z" fill="#85888a"/><rect x="47.2" y="116.2" width="23.6" height="2.8" rx="1" fill="#999c9e"/>
  <path d="M53.3 123 54 140M57.2 123 57.5 140M60.8 123 60.5 140M64.7 123 64 140" stroke="#6d7072" stroke-width="1.1" stroke-linecap="round"/>
  <!-- kerb, four stones -->
  <path d="M-80 144.8 -78.5 142.3H78.5L80 144.8V160H-80Z" fill="#eceeee"/><path d="M-80 144.8 -78.5 142.3H78.5L80 144.8Z" fill="#fff"/>
  <path d="M-40 142.3V160M0 142.3V160M40 142.3V160" stroke="#b4b9ba" stroke-width=".6"/>
</svg>
<div id="frame"><div id="recess"></div><canvas id="c" width="1280" height="960"></canvas></div>
</div>

<div id="phone"><div id="body"><div id="glass">
  <div id="status"><span id="clock"></span><span><svg id="wifi" viewBox="0 0 18 13"><path d="M9 13 6.2 9.8a4.2 4.2 0 0 1 5.6 0ZM4.6 8 3 6.2a9 9 0 0 1 12 0L13.4 8a6.6 6.6 0 0 0-8.8 0ZM1.5 4.5 0 2.8a13.5 13.5 0 0 1 18 0l-1.5 1.7a11.2 11.2 0 0 0-15 0Z"/></svg><svg viewBox="0 0 28 13"><rect x=".6" y=".6" width="23.8" height="11.8" rx="3.6" fill="none" stroke="#fff" opacity=".5"/><rect x="2.3" y="2.3" width="20.4" height="8.4" rx="2.2"/><rect x="25.6" y="4.5" width="1.6" height="4" rx=".8" opacity=".5"/></svg></span></div>
  <div id="island"></div>
  <iframe id="f" src="/" title="Weboberfläche"></iframe>
  <div id="bar">
    <form id="go"><svg viewBox="0 0 24 24"><path d="M6 11h12v9H6zM8.500 11V8a3.500 3.500 0 0 1 7 0v3"/></svg>
      <input id="url" aria-label="Adresse" autocomplete="off" autocapitalize="off" spellcheck="false">
      <button type="button" id="reload" aria-label="Neu laden"><svg viewBox="0 0 24 24"><path d="M19 12a7 7 0 1 1-2.100-5M17 3v4.200h-4.200"/></svg></button></form>
    <div id="tools">
      <button id="back" aria-label="Zurück"><svg viewBox="0 0 24 24"><path d="m15 4-8 8 8 8"/></svg></button>
      <button id="fwd" aria-label="Vor"><svg viewBox="0 0 24 24"><path d="m9 4 8 8-8 8"/></svg></button>
      <button data-go="/" aria-label="Einstellungen öffnen" title="Einstellungen"><svg viewBox="0 0 24 24"><path d="m3 11 9-8 9 8M5.500 9.500V20h13V9.500"/></svg></button>
      <button data-go="/dev" aria-label="Seite /dev öffnen" title="/dev"><svg viewBox="0 0 24 24"><path d="m8 7-5 5 5 5M16 7l5 5-5 5"/></svg></button>
    </div><div id="home"></div>
  </div>
</div></div></div>
</main>
<div id="table"><div id="edge">
  <span id="msg" role="status"></span>
</div></div>
<script>
const $=i=>document.getElementById(i),c=$('c'),g=c.getContext('2d'),f=$('f'),msg=$('msg'),root=document.documentElement.style;
const small=document.createElement('canvas');small.width=320;small.height=240;
const sg=small.getContext('2d'),im=sg.createImageData(320,240);

function scale(){
  const fit=Math.max(3.4,Math.min(6.5,(innerWidth-80)/258,(innerHeight-130)/160));
  root.setProperty('--mm',fit+'px');
  root.setProperty('--k',fit*71.6/433);               // iPhone: 71.6 mm wide
}
addEventListener('resize',scale);scale();

async function draw(){
  try{
    const r=await fetch('/sim/fb'),p=new Uint16Array(await r.arrayBuffer());
    for(let i=0;i<p.length;i++){const v=p[i];im.data.set([(v>>11)*255/31,(v>>5&63)*255/63,(v&31)*255/31,255],i*4)}
    sg.putImageData(im,0,0);
    g.imageSmoothingEnabled=false;g.drawImage(small,0,0,1280,960);   // 4x, so the browser can scale it down evenly
    c.style.filter='brightness('+(0.35+0.65*r.headers.get('X-Backlight')/255)+')';
    $('wifi').classList.toggle('off',r.headers.get('X-Online')!=='1');
    msg.textContent='';
  }catch(e){msg.textContent='Simulator läuft nicht. Im Terminal neu starten.'}
  $('clock').textContent=new Date().toLocaleTimeString('de-DE',{hour:'2-digit',minute:'2-digit'});
  setTimeout(draw,200);
}
draw();
c.onpointerdown=e=>{
  const r=c.getBoundingClientRect();
  fetch('/sim/touch?x='+Math.floor((e.clientX-r.left)/r.width*320)+'&y='+Math.floor((e.clientY-r.top)/r.height*240),{method:'POST'});
};

const open=path=>f.contentWindow.location.assign(path);
f.onload=()=>{const l=f.contentWindow.location;$('url').value=l.host+(l.pathname==='/'?'':l.pathname+l.search)};
$('go').onsubmit=e=>{
  e.preventDefault();
  open('/'+$('url').value.trim().replace(/^https?:\/\//,'').replace(location.host,'').replace(/^\/+/,''));   // stays on the simulator
  $('url').blur();
};
$('url').onfocus=e=>e.target.select();
$('reload').onclick=()=>f.contentWindow.location.reload();
$('back').onclick=()=>f.contentWindow.history.back();
$('fwd').onclick=()=>f.contentWindow.history.forward();
document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>open(b.dataset.go));
</script></body></html>)html";
