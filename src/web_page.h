#pragma once
static const char LOGIN_PAGE[] = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Busanzeige – Anmelden</title>
<style>
:root{color-scheme:light dark;--bg:#E9ECEB;--card:#fff;--ink:#15181A;--line:#8B9491;--err:#B3261E}
@media (prefers-color-scheme:dark){:root{--bg:#0F1213;--card:#1A1F21;--ink:#EEF1F0;--line:#6D7774;--err:#FF9A8F}}
*{box-sizing:border-box}body{margin:0;min-height:100vh;display:grid;place-items:center;background:var(--bg);color:var(--ink);font:17px/1.45 system-ui,"Segoe UI",Roboto,sans-serif}
form{width:min(360px,92vw);display:grid;gap:14px;background:var(--card);padding:26px;border-radius:14px}
h1{font-size:1.35rem;margin:0}label{display:grid;gap:6px;font-weight:600}
input,button{font:inherit;padding:12px;border-radius:9px;border:1px solid var(--line);background:transparent;color:inherit}
button{background:var(--ink);color:var(--card);font-weight:700;border:0;cursor:pointer}
p{margin:0;font-size:.92rem}#msg{color:var(--err);min-height:1.4em;font-weight:600}
</style></head><body>
<form id="f"><h1>Busanzeige</h1><label>Passwort<input id="p" type="password" autocomplete="current-password" required autofocus></label>
<button>Anmelden</button><p id="msg" role="alert"></p>
<p>Vergessen? Oben auf die Titelzeile der Anzeige tippen, dann „Passwort weg“.</p></form>
<script>
f.onsubmit=async e=>{e.preventDefault();msg.textContent='';
  try{const r=await fetch('/api/login',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({password:p.value})});
    if(r.ok)location.reload();else{msg.textContent=(await r.json()).error;p.select()}}
  catch(_){msg.textContent='Die Anzeige antwortet nicht.'}};
</script></body></html>)rawliteral";

static const char WEB_PAGE[] = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Busanzeige</title>
<style>
:root{color-scheme:light dark;--brand:#A0302C;--on:#fff;--bg:#E9ECEB;--card:#fff;--ink:#15181A;--muted:#56605D;--line:#C4CCC9;--field:#8B9491;--soft:#F1F4F3;--err:#B3261E;--focus:#1F6FD1}
@media (prefers-color-scheme:dark){:root{--bg:#0F1213;--card:#1A1F21;--ink:#EEF1F0;--muted:#A0AAA7;--line:#333B3E;--field:#6D7774;--soft:#242A2D;--err:#FF9A8F;--focus:#7DB4FF}}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;padding-bottom:96px}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:3px solid var(--focus);outline-offset:2px}
.wrap{max-width:1120px;margin:0 auto;padding:16px;display:grid;gap:20px}
/* preview */
.stage{position:sticky;top:0;z-index:5;background:var(--bg);padding:8px 0 10px}
.case{background:#0B0C0D;border-radius:14px;padding:10px;max-width:420px;margin:0 auto}
.screen{position:relative;aspect-ratio:4/3;background:#000;touch-action:pan-y}
canvas{display:block;width:100%;height:100%;border-radius:2px}
.hit{position:absolute;left:0;width:100%;background:none;border:0;padding:0;border-radius:3px}
.hit:hover{box-shadow:inset 0 0 0 2px #fff,inset 0 0 0 4px #0B0C0D}
.grip{position:absolute;top:0;bottom:0;width:26px;margin-left:-13px;cursor:ew-resize;touch-action:none}
.grip::before{content:"";position:absolute;left:12px;top:0;bottom:0;border-left:2px dashed var(--grip,#1F6FD1);opacity:0}
.grip::after{content:"";position:absolute;left:5px;bottom:-9px;width:16px;height:16px;border-radius:50%;background:var(--card);border:3px solid #1F6FD1}
.grip:hover::before,.grip:focus-visible::before,.grip.on::before{opacity:1}
.under{max-width:420px;margin:14px auto 0;display:flex;justify-content:space-between;align-items:center;gap:10px;font-size:.88rem;color:var(--muted)}
/* cards */
.card{background:var(--card);border-radius:14px;padding:18px}
.card+.card{margin-top:16px}
h2{font-size:1.2rem;margin:0 0 14px;letter-spacing:-.01em}
h3{font-size:1rem;margin:22px 0 8px}
.note{color:var(--muted);font-size:.9rem;margin:6px 0 0;font-weight:400}
.row{display:flex;justify-content:space-between;align-items:center;gap:6px 14px;min-height:46px;padding:7px 0;flex-wrap:wrap}
.row+.row{border-top:1px solid var(--line)}
.row>span:first-child,.row>label:first-child{flex:1 1 150px}
select,input[type=search],input[type=text],input[type=password],input[type=time]{padding:11px 12px;border:1px solid var(--field);border-radius:9px;background:var(--card);width:100%;min-width:0}
input[type=time]{width:auto}
input[type=range]{width:min(210px,48vw);accent-color:var(--focus);height:30px;margin:0}
.val{min-width:3.2em;text-align:right;font-variant-numeric:tabular-nums}
.pair{display:flex;align-items:center;gap:8px}
.btn{padding:10px 14px;border-radius:9px;border:1px solid var(--field);background:var(--card);font-weight:600}
.btn:disabled{opacity:.5;cursor:default}
.link{background:none;border:0;color:var(--muted);text-decoration:underline;padding:8px 4px;font-size:.92rem}
.sw{appearance:none;width:46px;height:28px;border-radius:14px;background:var(--field);position:relative;margin:0;cursor:pointer;flex:none}
.sw::after{content:"";position:absolute;width:22px;height:22px;left:3px;top:3px;border-radius:50%;background:#fff;transition:left .12s}
.sw:checked{background:var(--focus)}.sw:checked::after{left:21px}
.seg{display:flex;border:1px solid var(--field);border-radius:9px;overflow:hidden}
.seg button{border:0;background:none;padding:9px 12px;min-width:40px}
.seg button+button{border-left:1px solid var(--line)}
.seg [aria-pressed=true]{background:var(--ink);color:var(--card);font-weight:700}
/* stops */
.stop{border:1px solid var(--line);border-left:7px solid var(--c,var(--line));border-radius:10px;padding:14px;margin-top:12px}
.head{display:flex;justify-content:space-between;align-items:baseline;gap:10px}
.name{font-weight:700;font-size:1.08rem}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin:12px 0}
.chip{font-weight:700;min-width:46px;padding:9px 12px;border-radius:7px;border:2px solid var(--line);background:var(--card)}
.chip[aria-pressed=true]{background:var(--c);color:var(--t);border-color:var(--e,var(--c))}
.lines{display:grid;gap:8px;margin:10px 0 4px}
.lines div{display:grid;grid-template-columns:72px 1fr;gap:10px;align-items:center}
.badge{font-weight:700;padding:9px 4px;border-radius:7px;border:2px solid var(--e,var(--c));background:var(--c);color:var(--t);overflow:hidden}
.lines select{padding:9px 10px;text-overflow:ellipsis}
summary{cursor:pointer;padding:8px 0;font-weight:600}
.dot{width:34px;height:34px;border-radius:8px;border:2px solid var(--field);background:var(--c,transparent);padding:0}
.results{list-style:none;margin:6px 0 0;padding:0;border-radius:9px;overflow:hidden}
.results button{width:100%;text-align:left;background:var(--soft);border:0;border-bottom:1px solid var(--line);padding:12px 14px}
.results button:hover{background:var(--line)}
.dirs{display:grid;gap:8px;margin:12px 0}
.dirs button{text-align:left;padding:10px 12px;border-radius:9px;border:2px solid var(--line);background:var(--card);font-weight:600}
.dirs [aria-pressed=true]{border-color:var(--focus);box-shadow:inset 0 0 0 1px var(--focus)}
.dirs .note{display:block;margin:2px 0 0}
#cc{display:block;box-sizing:content-box;margin:0 auto 10px;padding:6px 10px;border-radius:8px;image-rendering:pixelated;max-width:calc(100% - 20px)}
/* designs */
.designs{display:grid;grid-template-columns:repeat(auto-fill,minmax(128px,1fr));gap:12px}
#dOwn{grid-template-columns:repeat(auto-fill,minmax(min(230px,100%),1fr))}
.design{position:relative;display:flex;flex-direction:column;align-items:stretch;justify-content:flex-start;text-align:left;padding:0;border:2px solid var(--line);border-radius:10px;overflow:hidden;background:var(--card)}
.design i{display:block;aspect-ratio:4/3;background:var(--line) var(--pic) 0 var(--at)/100% auto}
.design b{padding:9px 11px 0;font-size:.95rem;line-height:1.25;font-weight:700}
.design span{padding:2px 11px 10px;font-size:.85rem;line-height:1.3;opacity:.75}
#dNote:empty{display:none}
#dNote{margin-bottom:10px}
.design[aria-pressed=true] span{padding-right:96px}
.design[aria-pressed=true]{border-color:var(--focus);box-shadow:0 0 0 2px var(--focus)}
.design[aria-pressed=true]::after{content:"✓ Gewählt";position:absolute;bottom:10px;right:10px;padding:5px 9px;border-radius:99px;background:var(--focus);color:var(--card);font-size:.8rem;line-height:1;font-weight:700}
#dMore{margin-top:14px}
#dMore summary{padding:10px 0;font-weight:600;cursor:pointer}
/* save bar, dialog */
.bar{position:fixed;left:0;right:0;bottom:0;background:var(--ink);color:var(--card);padding:12px 16px calc(12px + env(safe-area-inset-bottom));z-index:9;transform:translateY(110%);visibility:hidden;transition:transform .18s,visibility .18s}
.bar.on{transform:none;visibility:visible}
.bar div{max-width:1088px;margin:0 auto;display:flex;align-items:center;gap:12px;justify-content:space-between}
.bar span{font-weight:600}
.bar button{padding:11px 16px;border-radius:9px;font-weight:700;border:1px solid currentColor;background:none}
.bar .go{background:var(--brand);color:var(--on);border-color:var(--on)}
dialog{border:0;border-radius:16px;padding:20px;width:min(380px,92vw);background:var(--card);color:var(--ink)}
dialog::backdrop{background:#0005}
@media (max-width:899px){dialog{margin:auto auto 10px}}  /* the preview above stays visible */
.sws{display:grid;grid-template-columns:repeat(6,1fr);gap:8px}
.sws button,.sws label{height:42px;border-radius:8px;border:2px solid var(--line);background:var(--c);padding:0;display:grid;place-items:center;font-size:1.1rem}
.sws [aria-pressed=true]{outline:3px solid var(--focus);outline-offset:2px}
.sws input{position:absolute;opacity:0;width:1px;height:1px}
.sws label:focus-within{outline:3px solid var(--focus)}
.err{color:var(--err)}
@media (min-width:900px){
  .wrap{grid-template-columns:minmax(400px,470px) 1fr;gap:28px;padding-top:26px;align-items:start}
  dialog{margin-right:max(24px,calc(50vw - 540px))}
  .stage{top:20px;padding:0}.case,.under{max-width:none}
}
@media (prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head>
<body>
<div class="wrap">
<section class="stage" aria-label="Vorschau">
  <div class="case"><div class="screen" id="screen"><canvas id="cv" width="320" height="240" role="img" aria-label="Vorschau der Anzeige"></canvas></div></div>
  <div class="under"><span id="live" role="status">Vorschau wird geladen …</span>
    <span class="seg" id="pv"><button aria-pressed="true">Tag</button><button aria-pressed="false">Nacht</button></span></div>
</section>

<main>
<section class="card"><h2>Haltestellen</h2>
  <label class="row"><span>Verkehrsnetz</span><select id="provider" style="flex:1 1 200px"></select></label>
  <h3 id="ql">Haltestelle hinzufügen</h3>
  <input type="search" id="q" placeholder="Name eintippen, z. B. Marktplatz" autocomplete="off" aria-labelledby="ql">
  <ul class="results" id="results"></ul><p class="note" id="searchNote" role="status"></p>
  <div id="stops"></div>
  <h3>Ziele kürzen</h3>
  <label class="row"><span>Eigene Stadt weglassen<br><span class="note">Aus „Karlsruhe Europaplatz“ wird „Europaplatz“.</span></span><input type="checkbox" class="sw" id="shortCity"></label>
  <label class="row"><span>Weitere Wörter weglassen<br><span class="note">Mehrere mit Komma trennen.</span></span><input type="text" id="hide" placeholder="z. B. Durlach" autocomplete="off" style="flex:1 1 180px"></label>
</section>

<section class="card"><h2>Aussehen</h2>
  <div id="designs">
    <h3 id="dNet"></h3>
    <p class="note" id="dNote"></p>
    <div class="designs" id="dOwn"></div>
    <details id="dMore"><summary>Lieber wie in einer anderen Stadt</summary><div class="designs" id="dAll"></div></details>
  </div>
  <h3>Hell oder dunkel</h3>
  <div class="seg" id="mode" style="width:fit-content"><button data-v="light">Hell</button><button data-v="dark">Dunkel</button><button data-v="auto">Nachts dunkel</button></div>
  <p class="note" id="modeNote"></p>
  <h3>Größe</h3>
  <label class="row"><span>Abfahrten auf einmal</span><span class="pair"><input type="range" id="rows" min="3" max="8"><span class="val" id="rowsV"></span></span></label>
  <label class="row"><span>Schriftgröße</span><span class="pair"><input type="range" id="text" min="0" max="6"><span class="val" id="textV"></span></span></label>
  <label class="row"><span>Breite der Linien-Spalte</span><span class="pair"><input type="range" id="lineW" min="23" max="120"><span class="val" id="lineWV"></span></span></label>
  <label class="row"><span>Breite der Minuten-Spalte</span><span class="pair"><input type="range" id="minW" min="29" max="140"><span class="val" id="minWV"></span></span></label>
  <p class="note">Ganz links steht jeder Regler auf „auto“. Die Spalten lassen sich auch direkt in der Vorschau an den blauen Punkten ziehen.</p>
  <h3>Inhalt</h3>
  <label class="row"><span>Titel</span><input type="text" id="title" maxlength="30" placeholder="automatisch" style="flex:1 1 180px"></label>
  <label class="row"><span>Titelzeile mit Uhr</span><input type="checkbox" class="sw" id="head"></label>
  <label class="row"><span>Spaltenüberschriften<br><span class="note" id="colsNote">Die echten Anzeigen dieses Designs haben keine.</span></span><input type="checkbox" class="sw" id="cols"></label>
  <label class="row"><span>Farbige Liniennummern<br><span class="note" id="badgesNote">Bei diesem Design nur für Linien, denen du selbst eine Farbe gibst.</span></span><input type="checkbox" class="sw" id="badges"></label>
  <label class="row"><span>Verpasste Abfahrten grau zeigen<br><span class="note">Sonst verschwinden sie, sobald der Fußweg zu lang ist.</span></span><input type="checkbox" class="sw" id="showMissed"></label>
  <label class="row"><span>Überraschungen<br><span class="note">Schnee vom 23. Dezember bis 11. Januar und manches, das hier nicht verraten wird.</span></span><input type="checkbox" class="sw" id="festive"></label>
  <div id="own" hidden><button class="link" id="ownBtn">Alle eigenen Linienfarben zurücksetzen</button></div>
</section>

<section class="card"><h2>Animationen</h2>
  <label class="row"><span>Weiche Übergänge<br><span class="note">Zeilen, Seiten und Minuten gleiten, statt zu springen.</span></span><input type="checkbox" class="sw" id="smooth"></label>
  <label class="row"><span>Lange Ziele gleiten hin und her<br><span class="note">Auf der Anzeige behalten sie ihre volle Größe, statt kleiner zu werden.</span></span><input type="checkbox" class="sw" id="scroll"></label>
  <label class="row"><span>Fahrzeug holt jede Abfahrt ab<br><span class="note">Es fährt ein, öffnet die Türen und nimmt die Zeile mit. Auch, wenn du es zu Fuß nicht mehr schaffst.</span></span><input type="checkbox" class="sw" id="train"></label>
  <div class="row"><span class="note" id="playNote" role="status">Läuft hier in der Vorschau und auf der Anzeige.</span><button class="btn" id="play">Ausprobieren</button></div>
  <p class="note">Welches Fahrzeug kommt, richtet sich nach der Linie. Zum Ändern eine Zeile in der Vorschau antippen.</p>
</section>

<section class="card"><h2>Helligkeit und Nacht</h2>
  <label class="row"><span>Helligkeit am Tag</span><span class="pair"><input type="range" id="level" min="1" max="5"><span class="val" id="levelV"></span></span></label>
  <label class="row"><span>Nachtmodus</span><input type="checkbox" class="sw" id="night"></label>
  <div id="nightBox">
    <div class="row"><span>Zeitraum</span><span class="pair"><input type="time" id="nightFrom" aria-label="Nacht beginnt"> bis <input type="time" id="nightTo" aria-label="Nacht endet"></span></div>
    <label class="row"><span>Helligkeit in der Nacht</span><span class="pair"><input type="range" id="nightLevel" min="0" max="5"><span class="val" id="nightLevelV"></span></span></label>
    <p class="note" id="nightNote"></p>
  </div>
</section>

<section class="card"><h2>Gerät</h2>
  <div class="row"><span id="upd" role="status">Version</span><button class="btn" id="updBtn">Nach Updates suchen</button></div>
  <div class="row"><span>Einstellungen sichern</span><span class="pair"><button class="btn" id="backup">Herunterladen</button><button class="btn" id="restore">Laden</button><input type="file" id="file" accept=".json,application/json" hidden></span></div>
  <form id="pwForm" autocomplete="on"><h3>Passwort für diese Seite</h3><p class="note" id="pwNote"></p>
    <input type="text" autocomplete="username" value="busanzeige" hidden>
    <div id="pwOldBox"><label>Bisheriges Passwort<input type="password" id="pwOld" autocomplete="current-password"></label></div>
    <label style="display:block;margin-top:10px"><span id="pwNewL">Neues Passwort</span><input type="password" id="pwNew" autocomplete="new-password" minlength="4" maxlength="64"></label>
    <div class="pair" style="margin-top:12px;flex-wrap:wrap"><button class="btn" id="pwSet">Passwort setzen</button><button class="btn" type="button" id="pwOff">Entfernen</button><button class="link" type="button" id="logout">Abmelden</button></div>
    <p class="note" id="pwMsg" role="status"></p></form>
  <p class="note"><a href="/dev" style="color:inherit">Farben umkehren oder WLAN löschen</a></p>
</section>
</main>
</div>

<div class="bar" id="bar" role="region" aria-label="Änderungen"><div><span id="barMsg" role="status"></span><span class="pair"><button id="undo">Verwerfen</button><button class="go" id="save">Speichern</button></span></div></div>

<dialog id="dlg"><h2 id="dT"></h2><div class="sws" id="dL"></div>
  <div id="dCar"><h3>Fahrzeug</h3><canvas id="cc" width="1" height="1" aria-hidden="true"></canvas><select id="dV" aria-label="Fahrzeug der Linie"></select></div>
  <div id="dStop"><h3 id="dS"></h3><div class="sws" id="dSc"></div>
  <div class="row" style="margin-top:12px"><span>Fußweg</span><span class="pair" id="dW"></span></div></div>
  <button class="btn" id="dClose" style="margin-top:18px;width:100%">Fertig</button></dialog>

<script>
const MAX=4,$=id=>document.getElementById(id);
let cfg={provider:'',stops:[],hide:[],invert:false,look:{}},saved='',state={providers:[],designs:[],cars:[]},night=false,meta=null;
const linesOf={},tracksOf={},bare=l=>l.split('>')[0],key=l=>bare(l).replaceAll(' ','');  // "S1" and "S 1" are the same line; "S1>H" = only that direction
const PALETTE=['#c8102e','#e87722','#f2c500','#4f9d2f','#00857c','#0077c8','#1b3a8c','#7b3f98','#d6437f','#6b4a2b','#5b6770'];
function el(tag,props,...kids){const e=document.createElement(tag),{style,data,...rest}=props||{};Object.assign(e,rest);
  for(const k in style||{})e.style.setProperty(k,style[k]);Object.assign(e.dataset,data||{});e.append(...kids);return e}
const jsonBody=o=>({method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});
async function api(path,opt){const r=await fetch(path,opt);if(r.status===401){location.reload();throw 0}return r}
const inkOn=c=>{const n=parseInt(c.slice(1),16);return((n>>16)*299+(n>>8&255)*587+(n&255)*114)/1000>185?'#000':'#fff'};
const tint=c=>({'--c':c,'--t':inkOn(c),'--e':c==='#ffffff'?'var(--field)':c});

// --- colors ---
function ownColor(line){const k=Object.keys(cfg.look.colors).find(x=>key(x)===key(line));return k&&cfg.look.colors[k]}
function setOwn(line,c){for(const k of Object.keys(cfg.look.colors))if(key(k)===key(line))delete cfg.look.colors[k];if(c)cfg.look.colors[key(line)]=c}
function official(line,lid){const all=lid?linesOf[lid]||[]:Object.values(linesOf).flat().filter(Boolean);const f=all.find(x=>key(x.name)===key(line));if(f)return f.color;
  const m=meta&&meta.official||{},k=Object.keys(m).find(x=>key(x)===key(line));return k&&m[k]}
const colorOf=(line,lid)=>ownColor(line)||official(line,lid)||'#5b6770';

function swatches(box,current,standard,set){
  const own=current&&current!==standard;
  const list=[standard,...PALETTE].slice(0,11);
  box.replaceChildren(...list.map((c,i)=>el('button',{type:'button',style:{'--c':c||'transparent',color:c?inkOn(c):'inherit'},textContent:i?'':c?'★':'–',
      ariaLabel:i?'Farbe '+c:c?'Offizielle Farbe':'Keine Farbe',title:i?c:c?'Offizielle Farbe':'Keine Farbe',ariaPressed:String(i?current===c:!own),onclick(){set(i?c:null)}})),
    el('label',{title:'Eigene Farbe',style:{'--c':own&&!PALETTE.includes(current)?current:'transparent'}},'+',
      el('input',{type:'color',value:current||standard||'#888888',ariaLabel:'Eigene Farbe',onchange(e){set(e.target.value)}})));
}
function stepper(s){
  const out=el('span',{className:'val',textContent:s.walk?s.walk+' min':'aus'});
  const b=(t,d,l)=>el('button',{type:'button',className:'btn',textContent:t,ariaLabel:l,disabled:d<0?!s.walk:s.walk>=60,onclick(){s.walk=Math.max(0,Math.min(60,(s.walk||0)+d));changed()}});
  return[b('−',-1,'Fußweg kürzer'),out,b('+',1,'Fußweg länger')];
}
let dlgFor=null;
function openDialog(line,stop){dlgFor={line,stop};drawDialog();if(!$('dlg').open)$('dlg').showModal()}
function drawDialog(){
  if(!dlgFor)return;const{line,stop}=dlgFor,s=cfg.stops[stop];
  $('dT').textContent=line?'Linie '+line:'Haltestelle';$('dL').hidden=!line;
  if(line)swatches($('dL'),ownColor(line),official(line,s&&s.lid)||official(line)||'#5b6770',c=>{setOwn(line,c);changed()});
  $('dCar').hidden=!line;if(line)drawCarChoice(line,s&&s.lid);
  $('dStop').hidden=!s;
  if(s){$('dS').textContent=(line?'Haltestelle ':'')+s.name;swatches($('dSc'),s.color,null,c=>{if(c)s.color=c;else delete s.color;changed()});$('dW').replaceChildren(...stepper(s))}
}
// --- vehicles
const carName=id=>(state.cars.find(c=>c.id===id)||{}).name||'';
const ownCar=line=>{const k=Object.keys(cfg.look.cars).find(x=>key(x)===key(line));return k?cfg.look.cars[k]:''};
function usualCar(line,lid){const f=(linesOf[lid]||[]).find(x=>key(x.name)===key(line)),r=meta&&meta.rows.find(x=>key(x.line)===key(line));return r&&!ownCar(line)?r.car:f?f.car:''}
async function loadCar(id,line,opt){  // pictures and movement come from the display, so it looks the same here
  const[r1,g1,b1]=rowColor(),dark=+(r1*299+g1*587+b1*114<=185e3);
  const r=await api('/api/car?'+new URLSearchParams({id,line,dark,...opt}));if(!r.ok)throw 0;
  const b=new Uint8Array(await r.arrayBuffer());let i=b.indexOf(10);const m=JSON.parse(new TextDecoder().decode(b.subarray(0,i++)));
  const ink=m.inks.map(c=>{const n=parseInt(c.slice(1),16);return(255<<24|(n&255)<<16|n&0xff00|n>>16)>>>0});
  const next=(w,h)=>{const im=new ImageData(w,h),px=new Uint32Array(im.data.buffer);for(let p=0;p<w*h;i+=2){if(b[i+1])px.fill(ink[b[i+1]],p,p+b[i]);p+=b[i]}
    const c=el('canvas',{width:w,height:h});c.getContext('2d').putImageData(im,0,0);return c};
  m.track=next(m.tile,m.h);m.man=[0,1,2].map(()=>next(m.manW,m.manH));m.cars=[];while(i<b.length)m.cars.push(next(m.w,m.h));return m}
let carNo=0;
const rowColor=()=>meta?[...$('cv').getContext('2d').getImageData(7,meta.rowY+(meta.rowH>>1|1),1,1).data].slice(0,3):[255,255,255];  // always empty there
async function drawCarChoice(line,lid){
  const usual=usualCar(line,lid),own=ownCar(line),sel=$('dV'),no=++carNo;
  sel.replaceChildren(el('option',{value:'',textContent:'Passend zur Linie'+(usual?' ('+carName(usual)+')':'')}),...state.cars.map(c=>el('option',{value:c.id,textContent:c.name})));sel.value=own;
  sel.onchange=()=>{for(const k of Object.keys(cfg.look.cars))if(key(k)===key(line))delete cfg.look.cars[k];if(sel.value)cfg.look.cars[key(line)]=sel.value;changed()};
  if(!(own||usual))return;
  try{const m=await loadCar(own||usual,line),c=$('cc');if(no!==carNo)return;c.width=m.w;c.height=m.h;c.style.width=m.w*2.6+'px';c.style.background=`rgb(${rowColor()})`;c.getContext('2d').drawImage(m.cars[0],0,0)}catch(e){}
}
let playing=false;
$('play').onclick=async()=>{
  if(playing)return;
  if(!meta||!meta.rows.length){$('playNote').textContent='Dafür muss mindestens eine Abfahrt zu sehen sein.';return}
  playing=true;$('play').disabled=true;
  try{
    const r=meta.rows[0],m=await loadCar(r.car,r.line,{seed:r.key,rowH:meta.rowH,left:meta.xDest-4,right:meta.xMin,play:1}),g=$('cv').getContext('2d'),base=el('canvas',{width:320,height:240}),y0=meta.rowY,h=meta.rowH;
    base.getContext('2d').drawImage($('cv'),0,0);api('/api/play',jsonBody({})).catch(()=>{});
    const k=m.scale,led=meta.dots?meta.dots.at(-1)[2]:1,strip=el('canvas',{width:led,height:240}),put=(c,x,row)=>g.drawImage(c,0,0,c.width,c.height,x,y0+m.top+(row-m.first)*k,c.width*k,c.height*k);
    const run=(ms,frame)=>new Promise(done=>{const t0=performance.now();(function f(){const t=Math.min(performance.now()-t0,ms);frame(t);t<ms?requestAnimationFrame(f):done()})()});
    strip.getContext('2d').drawImage(base,6,0,led,240,0,0,led,240);const bare=g.createPattern(strip,'repeat-x');  // how a row looks without anything in it
    g.imageSmoothingEnabled=false;$('screen').scrollIntoView({block:'nearest'});
    await run((m.frames.length-1)*m.step,t=>{
      const i=Math.min(t/m.step|0,m.frames.length-2),a=m.frames[i],z=m.frames[i+1],mid=j=>Math.round(a[j]+(z[j]-a[j])*(t/m.step-i)),x=mid(0);
      g.save();g.beginPath();g.rect(0,y0,320,h);g.clip();g.drawImage(base,0,0);
      g.fillStyle=bare;m.front.forEach((f,row)=>{const n=x+f*k,to=m.top+(row+1-m.first)*k,from=row>m.first?to-k:0;if(row>=m.first&&n>0)g.fillRect(0,y0+from,n,to-from)});
      for(let c=0;c<320;c+=m.tile*k)put(m.track,c,0);
      put(m.cars[a[1]],x,0);if(a[3]>=0)put(m.man[a[3]],z[3]>=0?mid(2):a[2],m.h-1-m.manH);g.restore()});
    if(cfg.look.smooth)await run(450,t=>{const e=t/450,q=e<.5?4*e*e*e:1-4*(1-e)**3;
      g.save();g.beginPath();g.rect(0,y0,320,240-y0);g.clip();g.fillStyle=bare;g.fillRect(0,y0,320,240-y0);g.drawImage(base,0,y0+h,320,240-y0-h,0,Math.round(y0+h*(1-q)),320,240-y0-h);g.restore()});
  }catch(e){$('playNote').textContent='Das Fahrzeug konnte nicht geladen werden.'}
  playing=false;$('play').disabled=false;setTimeout(preview,cfg.look.smooth?350:900);
};
$('dClose').onclick=()=>$('dlg').close();
$('dlg').onclick=e=>{if(e.target===$('dlg'))$('dlg').close()};
$('dlg').onclose=()=>dlgFor=null;

// --- preview: painted by the display itself ---
let busy=false,again=false,timer;
function source(c){return JSON.stringify([c.provider,c.stops.map(s=>[s.lid,s.all||[...s.lines].sort()])])}
function demo(){
  const per=cfg.stops.map(()=>[]);
  cfg.stops.forEach((s,i)=>s.all?(tracksOf[s.lid]||[]).filter(t=>goesTo(s,t.id)).forEach(t=>t.trips.forEach(([line,dest,kind,op])=>per[i].push({line,dest,kind,op,stop:i})))
    :s.lines.forEach(l=>{const d=l.split('>')[1],info=(linesOf[s.lid]||[]).find(x=>key(x.name)===key(l))||{};
    (d?[d]:['H','R']).forEach(x=>{if(info[x]||!d&&x==='H')per[i].push({line:bare(l),dest:(info[x]||'Ziel').split(' / ')[0],kind:info.kind,op:info.op,stop:i})})}));
  const out=[];for(let k=0;k<16;k++)for(const p of per.slice().reverse())if(p[k])out.push(p[k]);  // take turns, the newest stop first
  const first=Math.max(0,...cfg.stops.map(s=>s.walk||0))*60;
  return out.slice(0,16).map((d,i)=>({...d,in:(first||70)+i*170+20,late:i%4===1?3:0,live:i%5!==4}));
}
async function preview(){
  if(playing)return;
  if(busy){again=true;return}
  busy=true;
  try{
    const fresh=source(cfg)!==source(JSON.parse(saved)),body=fresh?{...cfg,demo:demo()}:cfg;
    const r=await api('/api/preview?dark='+isDark(),jsonBody(body));if(!r.ok)throw 0;
    const b=new Uint8Array(await r.arrayBuffer()),nl=b.indexOf(10);
    if(playing){busy=false;return}
    const had=JSON.stringify(meta&&meta.official);meta=JSON.parse(new TextDecoder().decode(b.subarray(0,nl)));
    if(JSON.stringify(meta.official)!==had)keepFocus($('stops'),render);
    const img=new ImageData(320,240),px=new Uint32Array(img.data.buffer);
    for(let i=nl+1,p=0;i<b.length;i+=3){const c=b[i+1]|b[i+2]<<8,n=b[i]+1;
      px.fill((255<<24|((c&31)*255/31|0)<<16|((c>>5&63)*255/63|0)<<8|((c>>11)*255/31|0))>>>0,p,p+=n)}
    if(meta.dots){const c=parseInt(meta.off.slice(1),16),off=(255<<24|(c&255)<<16|c&0xff00|c>>16)>>>0;  // the LEDs that are off
      for(const[y0,y1,k]of meta.dots)if(k>1)for(let y=y0;y<y1;y+=k)for(let x=0;x<320;x+=k)if(px[y*320+x]===0xff000000)px[y*320+x]=off}
    $('cv').getContext('2d').putImageData(img,0,0);
    $('live').textContent=night&&!cfg.look.nightLevel?'Nachts aus. Ein Tipp auf die Anzeige weckt sie.':!cfg.stops.length?'Füge unten eine Haltestelle hinzu':fresh?'Beispielzeiten, bis du speicherst':meta.rows.length?'Live. Zeile antippen, um Farben zu ändern':'Live. Gerade keine Abfahrten';
    overlay();
  }catch(e){$('live').textContent='Die Anzeige antwortet nicht.'}
  busy=false;if(again){again=false;preview()}
}
const isDark=()=>+(cfg.look.mode==='dark'||cfg.look.mode==='auto'&&night);
function soon(){clearTimeout(timer);timer=setTimeout(preview,80)}
setInterval(()=>{if(!document.hidden&&!dragging)preview()},5000);
let dragging=false;
function overlay(){
  if(dragging)return;
  const at=document.activeElement&&document.activeElement.dataset.o,scr=$('screen');
  scr.querySelectorAll('.hit,.grip').forEach(e=>e.remove());
  meta.rows.forEach((r,i)=>scr.append(el('button',{className:'hit',data:{o:'r'+i},ariaLabel:`Linie ${r.line} nach ${r.dest}: Farben und Fußweg ändern`,
    style:{top:(meta.rowY+i*meta.rowH)/2.4+'%',height:meta.rowH/2.4+'%'},onclick(){openDialog(r.line,r.stop)}})));
  if(meta.rows.length)[['lineW',meta.xDest-4,x=>x-12,24,120,'Breite der Linien-Spalte'],['minW',meta.xMin-4,x=>308-x,30,140,'Breite der Minuten-Spalte']].forEach(([k,x,f,lo,hi,label])=>{
    const g=el('div',{className:'grip',tabIndex:0,role:'slider',ariaLabel:label,ariaValueMin:lo,ariaValueMax:hi,ariaValueNow:Math.round(f(x)),data:{o:k},title:label+' (Doppelklick: automatisch)',style:{left:x/3.2+'%'}});
    const put=v=>{cfg.look[k]=v&&Math.max(lo,Math.min(hi,Math.round(v)));changed()};
    g.onpointerdown=e=>{g.setPointerCapture(e.pointerId);dragging=true;g.classList.add('on');e.preventDefault();g.focus()};
    g.onpointermove=e=>{if(!dragging)return;const b=scr.getBoundingClientRect(),px=(e.clientX-b.left)/b.width*320;g.style.left=px/3.2+'%';put(f(px))};
    g.onpointerup=g.onpointercancel=()=>{dragging=false;g.classList.remove('on');soon()};
    g.ondblclick=()=>put(0);
    g.onkeydown=e=>{const d={ArrowLeft:-4,ArrowRight:4}[e.key];if(!d)return;e.preventDefault();put(f(x+d))};
    scr.append(g)});
  if(at){const e=scr.querySelector(`[data-o="${at}"]`);if(e)e.focus({preventScroll:true})}
}
[...$('pv').children].forEach((b,i)=>b.onclick=()=>{night=!!i;drawLook();preview()});

// --- stops ---
async function loadLines(s){
  try{const r=await api('/api/lines?provider='+encodeURIComponent(cfg.provider)+'&lid='+encodeURIComponent(s.lid));if(!r.ok)throw 0;const j=await r.json();linesOf[s.lid]=j.lines;tracksOf[s.lid]=j.tracks}
  catch(e){linesOf[s.lid]=null}
  render();soon();
}
const goesTo=(s,id)=>s.all===true||Array.isArray(s.all)&&s.all.includes(id);
const some=(list,n)=>[...new Set(list)].slice(0,n).join(', ')+(new Set(list).size>n?' …':'');
function platform(t){const rail=t.trips.some(x=>[1,2,3,4,5].includes(x[2]));return!t.name?'':/^[A-Za-z]{2}/.test(t.name)?t.name:(rail&&/^\d+ *(\(|$)/.test(t.name)?'Gleis ':'Steig ')+t.name}
function directions(s){  // everything from the stop, or only the platforms one goes to
  const known=tracksOf[s.lid],ids=(known||[]).map(t=>t.id),lost=Array.isArray(s.all)?s.all.filter(id=>!ids.includes(id)):[];
  const pick=id=>{const now=s.all===true?[]:s.all,next=now.includes(id)?now.filter(x=>x!==id):[...now,id];
    const all=!next.length||ids.length>1&&ids.every(x=>next.includes(x));s.all=all||next.slice(0,18);changed();
    if(!all&&next.length>18)$('barMsg').textContent='Mehr als 18 einzelne Richtungen gehen nicht.'};
  const b=(text,note,on,f)=>el('button',{type:'button',ariaPressed:String(on),onclick:f},text,note?el('span',{className:'note',textContent:note}):'');
  return el('div',{className:'dirs'},b(ids.length===2?'Beide Richtungen':'Alle Richtungen','',s.all===true,()=>{s.all=true;changed()}),
    ...(ids.length>1||lost.length?known||[]:[]).map(t=>b('→ '+some(t.trips.map(x=>x[1]),3),[platform(t),some(t.trips.map(x=>x[0]),8)].filter(Boolean).join(' · '),s.all!==true&&goesTo(s,t.id),()=>pick(t.id))),
    ...lost.map(id=>b('Früher gewählte Richtung','Hier fährt gerade nichts.',true,()=>pick(id))))}
const opened=new Set();
function render(){
  const box=$('stops');box.replaceChildren();
  if(!cfg.stops.length)box.append(el('p',{className:'note',textContent:'Noch keine Haltestelle. Suche oben nach deiner Haltestelle.'}));
  cfg.stops.forEach((s,i)=>{
    const known=linesOf[s.lid];
    const all=[...(known||[]).map(l=>l.name),...s.lines.map(bare)].filter((l,j,a)=>a.findIndex(x=>key(x)===key(l))===j).sort((a,b)=>(parseInt(a)||1e9)-(parseInt(b)||1e9)||a.localeCompare(b));
    const chips=el('div',{className:'chips'},...all.map(l=>{const on=s.lines.some(x=>key(x)===key(l));
      return el('button',{className:'chip',style:tint(colorOf(l,s.lid)),textContent:l,ariaPressed:String(on),onclick(){s.lines=on?s.lines.filter(x=>key(x)!==key(l)):[...s.lines,l];changed()}})}));
    const more=el('details',{open:opened.has(s.lid),ontoggle(e){e.target.open?opened.add(s.lid):opened.delete(s.lid)}},el('summary',{textContent:'Richtung und Farbe je Linie'}));
    const list=el('div',{className:'lines'});
    all.forEach(l=>{const at=s.lines.findIndex(x=>key(x)===key(l));if(at<0)return;
      const info=(known||[]).find(x=>key(x.name)===key(l))||{},dir=s.lines[at].split('>')[1]||'';
      const sel=el('select',{ariaLabel:'Richtung der Linie '+l,onchange(e){s.lines[at]=bare(s.lines[at])+(e.target.value&&'>'+e.target.value);changed()}},el('option',{value:'',textContent:'Beide Richtungen'}),
        ...['H','R'].filter(d=>info[d]||dir).map(d=>el('option',{value:d,textContent:info[d]?'Nur nach '+info[d]:d===dir?'Nur gewählte Richtung':'Nur Gegenrichtung'})));
      sel.value=dir;sel.disabled=!dir&&!(info.H&&info.R);
      list.append(el('div',{},el('button',{className:'badge',style:tint(colorOf(l,s.lid)),textContent:l,ariaLabel:'Farbe der Linie '+l,onclick(){openDialog(l,i)}}),sel))});
    more.append(list);
    const note=known===undefined?'Linien werden geladen …':known===null?'Linien konnten nicht geladen werden.':s.all||s.lines.length?'':'Tippe die Linien an, die du sehen willst.';
    const which=el('div',{className:'seg',style:{width:'fit-content','margin-top':'12px'}},...[['Einzelne Linien',false],['Alle Abfahrten',true]].map(([t,all])=>
      el('button',{type:'button',textContent:t,ariaPressed:String(!!s.all===all),onclick(){if(all)s.all=s.all||true;else delete s.all;changed()}})));
    box.append(el('section',{className:'stop',style:s.color?{'--c':s.color}:{}},
      el('div',{className:'head'},el('span',{className:'name',textContent:s.name}),el('button',{className:'link',textContent:'Entfernen',onclick(){cfg.stops.splice(i,1);changed()}})),
      which,s.all?directions(s):chips,note?el('p',{className:'note',textContent:note}):'',
      s.lines.length&&!s.all?more:'',
      el('div',{className:'row'},el('span',{},'Fußweg',el('br'),el('span',{className:'note',textContent:s.walk?'„Los!“ erscheint, wenn du losgehen musst.':'Blendet aus, was du nicht mehr erreichst.'})),el('span',{className:'pair'},...stepper(s))),
      el('div',{className:'row'},el('span',{textContent:'Farbstreifen'}),el('button',{className:'dot',style:s.color?{'--c':s.color}:{},ariaLabel:'Farbe der Haltestelle '+s.name,onclick(){openDialog('',i)}}))));
  });
  $('q').disabled=cfg.stops.length>=MAX;
  if(cfg.stops.length>=MAX)$('searchNote').textContent='Höchstens 4 Haltestellen. Entferne eine, um eine neue hinzuzufügen.';
}
let sTimer,sNo=0;
$('q').oninput=()=>{clearTimeout(sTimer);sTimer=setTimeout(search,300)};
async function search(){
  const q=$('q').value.trim(),ul=$('results'),no=++sNo;$('searchNote').textContent='';
  if(q.length<2)return ul.replaceChildren();
  try{const r=await api('/api/search?provider='+encodeURIComponent(cfg.provider)+'&q='+encodeURIComponent(q));if(!r.ok)throw 0;
    const list=await r.json();if(no!==sNo)return;  // a newer search is on its way
    ul.replaceChildren(...list.map(h=>el('li',{},el('button',{textContent:h.name,onclick(){
      ul.replaceChildren();$('q').value='';
      if(cfg.stops.some(s=>s.lid===h.lid)){$('searchNote').textContent='Diese Haltestelle ist schon dabei.';return}
      const s={lid:h.lid,name:h.name,lines:[],walk:0};cfg.stops.push(s);changed();loadLines(s)}}))));
    if(!list.length)$('searchNote').textContent='Keine Haltestelle gefunden.';
  }catch(e){if(no===sNo)$('searchNote').textContent='Suche nicht möglich: Der Anbieter antwortet gerade nicht.'}
}
$('provider').onchange=e=>{
  const next=e.target.value;
  if(cfg.stops.length&&!confirm('Die Haltestellen gehören zum bisherigen Netz und werden entfernt. Netz wechseln?')){e.target.value=cfg.provider;return}
  cfg.provider=next;cfg.stops=[];cfg.look.colors={};cfg.look.cars={};$('results').replaceChildren();$('q').value='';changed();
};
$('hide').oninput=()=>{cfg.hide=$('hide').value.split(',').map(w=>w.trim()).filter(Boolean);changed(true)};

// --- look ---
const pad=n=>String(n).padStart(2,'0'),clock=m=>pad(m/60|0)+':'+pad(m%60);
const SIZE=['auto','XS','S','M','L','XL','XXL'],AUTO0={text:1,lineW:24,minW:30};
['rows','text','lineW','minW','level','nightLevel'].forEach(k=>$(k).oninput=()=>{const v=+$(k).value;cfg.look[k]=AUTO0[k]&&v<AUTO0[k]?0:v;changed(true)});
['head','cols','badges','showMissed','festive','night','shortCity','smooth','train','scroll'].forEach(k=>$(k).onchange=()=>{cfg.look[k]=$(k).checked;changed()});
['nightFrom','nightTo'].forEach(k=>$(k).onchange=()=>{const[h,m]=$(k).value.split(':');if(m!==undefined)cfg.look[k]=h*60+ +m;changed()});
$('title').oninput=()=>{cfg.look.title=$('title').value;changed(true)};
[...$('mode').children].forEach(b=>b.onclick=()=>{cfg.look.mode=b.dataset.v;if(b.dataset.v!=='light'){cfg.look.night=b.dataset.v==='auto'||cfg.look.night}changed()});
$('ownBtn').onclick=()=>{cfg.look.colors={};changed()};
function drawLook(){
  const l=cfg.look,net=state.designs.find(d=>d.id===cfg.provider),now=state.designs.find(d=>d.id===l.design)||net;
  if(now){document.documentElement.style.setProperty('--brand',now.accent);document.documentElement.style.setProperty('--on',now.on);$('colsNote').hidden=now.heads;$('badgesNote').hidden=!now.plain}
  const cityOf=d=>(state.providers.find(p=>p.id===d.net)||{}).name,mine=state.designs.filter(d=>d.net===cfg.provider);
  const tile=(d,title,text)=>el('button',{type:'button',className:'design',ariaPressed:String(d===now),onclick(){l.design=d===net?'':d.id;changed()}},
    el('i',{ariaHidden:'true',style:d.pic===undefined?{}:{'--pic':`url(/api/designs.png?v=${state.version})`,'--at':100*d.pic/(state.pics-1)+'%'}}),el('b',{textContent:title}),el('span',{textContent:text}));
  $('dNet').textContent=net?cityOf(net):'';
  $('dNote').textContent=mine.length>1?'So sehen die Anzeigen dort wirklich aus. Tippe an, welche du möchtest.':'';
  $('dOwn').replaceChildren(...mine.map(d=>tile(d,d.type,d.where)));
  $('dAll').replaceChildren(...state.designs.filter(d=>d.net!==cfg.provider).map(d=>tile(d,cityOf(d)||d.type,cityOf(d)?d.type+', '+d.where:d.where)));
  if(now&&now.net!==cfg.provider)$('dMore').open=true;
  [...$('mode').children].forEach(b=>b.ariaPressed=String(b.dataset.v===l.mode));
  $('modeNote').textContent=l.mode==='auto'?(l.night?`Dunkel von ${clock(l.nightFrom)} bis ${clock(l.nightTo)} Uhr.`:'Schalte unten den Nachtmodus ein, damit das wirkt.'):'';
  const w=v=>v?v+' px':'auto';
  for(const[k,t]of[['rows',l.rows],['text',SIZE[l.text]],['lineW',w(l.lineW)],['minW',w(l.minW)],['level',l.level+' / 5'],['nightLevel',l.nightLevel?l.nightLevel+' / 5':'aus']]){
    $(k).value=l[k]||$(k).min;$(k+'V').textContent=t}
  for(const k of['head','cols','badges','showMissed','festive','night','shortCity','smooth','train','scroll'])$(k).checked=l[k];
  for(const k of['nightFrom','nightTo'])$(k).value=clock(l[k]);
  if(document.activeElement!==$('title'))$('title').value=l.title;
  if(document.activeElement!==$('hide'))$('hide').value=cfg.hide.join(', ');
  $('nightBox').hidden=!l.night;
  if(!l.night)night=false;
  $('pv').hidden=!l.night;[...$('pv').children].forEach((b,i)=>b.ariaPressed=String(!!i===night));
  $('cv').style.opacity=[.12,.45,.6,.75,.88,1][night?l.nightLevel:l.level];
  $('nightNote').textContent=l.nightLevel?'':'Der Bildschirm ist nachts aus. Ein Tipp darauf weckt ihn für 30 Sekunden.';
  $('own').hidden=!Object.keys(l.colors).length;
}

// --- save ---
function keepFocus(box,draw){const a=document.activeElement,path=[];
  if(!box.contains(a))return draw();
  for(let e=a;e!==box;e=e.parentElement)path.unshift([...e.parentElement.children].indexOf(e));
  draw();let e=box;for(const i of path)e=e&&e.children[i];if(e&&e!==a)e.focus({preventScroll:true})}
function changed(light){if(!light)keepFocus($('stops'),render);keepFocus($('designs'),drawLook);keepFocus($('dlg'),drawDialog);const dirty=JSON.stringify(cfg)!==saved;$('bar').classList.toggle('on',dirty);if(dirty)$('barMsg').textContent='Noch nicht gespeichert';soon()}
function adopt(c){c.look.colors=c.look.colors||{};c.look.cars=c.look.cars||{};c.stops.forEach(s=>s.walk=s.walk||0);cfg=c;saved=JSON.stringify(c);$('provider').value=cfg.provider;render();drawLook();$('bar').classList.remove('on')}
$('undo').onclick=()=>{adopt(JSON.parse(saved));cfg.stops.forEach(s=>linesOf[s.lid]||loadLines(s));soon()};
$('save').onclick=async()=>{
  $('save').disabled=true;$('barMsg').textContent='Wird gespeichert …';
  try{const r=await api('/api/settings',jsonBody(cfg));if(!r.ok)throw 0;
    const sent=JSON.stringify(cfg),got=await(await api('/api/settings')).json(),lost=cfg.stops.some((s,i)=>!got.stops[i]||got.stops[i].lines.length<s.lines.length)||Object.keys(got.look.cars).length<Object.keys(cfg.look.cars).length;
    if(JSON.stringify(cfg)===sent)adopt(got);
    if(lost){$('barMsg').textContent='Gespeichert, aber nicht alles passte in den Speicher.';$('bar').classList.add('on')}
    setTimeout(preview,2500);preview();
  }catch(e){$('barMsg').textContent='Speichern fehlgeschlagen. Ist die Anzeige im WLAN?'}
  $('save').disabled=false;
};
addEventListener('beforeunload',e=>{if($('bar').classList.contains('on')&&JSON.stringify(cfg)!==saved)e.preventDefault()});

// --- device ---
$('backup').onclick=()=>{const a=el('a',{href:URL.createObjectURL(new Blob([JSON.stringify(cfg,null,1)],{type:'application/json'})),download:'busanzeige-einstellungen.json'});a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)};
$('restore').onclick=()=>$('file').click();
$('file').onchange=async()=>{const f=$('file').files[0];$('file').value='';if(!f)return;
  try{const c=JSON.parse(await f.text());if(!Array.isArray(c.stops)||!c.provider)throw 0;
    cfg={provider:c.provider,stops:c.stops,hide:c.hide||[],invert:cfg.invert,look:{...cfg.look,...c.look}};cfg.look.colors=cfg.look.colors||{};cfg.look.cars=cfg.look.cars||{};$('provider').value=cfg.provider;changed();cfg.stops.forEach(loadLines)}
  catch(e){alert('Das ist keine Sicherung der Busanzeige.')}};
const UPD={checking:'Suche nach Updates …',up_to_date:'aktuell',available:'neue Version verfügbar',installing:'Update wird installiert …',failed:'Fehler'};
let polling=null;
async function updStatus(){
  try{const u=await(await api('/api/update')).json();
    $('upd').textContent='Version '+u.version+(UPD[u.state]?': '+UPD[u.state]:'')+(u.state==='failed'&&u.error?' ('+u.error+')':'');
    const busy=u.state==='checking'||u.state==='installing';$('updBtn').disabled=busy;
    if(busy&&!polling)polling=setInterval(updStatus,2000);
    if(!busy&&polling){clearInterval(polling);polling=null;if(state.version&&u.version!==state.version)location.reload()}
  }catch(e){if(polling)$('upd').textContent='Die Anzeige startet neu …'}
}
$('updBtn').onclick=async()=>{$('updBtn').disabled=true;try{await api('/api/update',jsonBody({}))}catch(e){}
  $('upd').textContent=UPD.checking;if(!polling)polling=setInterval(updStatus,2000)};
function drawPassword(){const on=state.password;$('pwOldBox').hidden=!on;$('pwOff').hidden=!on;$('logout').hidden=!on;$('pwSet').textContent=on?'Passwort ändern':'Passwort setzen';
  $('pwNote').textContent=on?'Diese Seite ist geschützt. Vergessen? Auf der Anzeige lässt es sich entfernen.':'Ohne Passwort kann jeder in deinem WLAN die Anzeige umstellen.'}
async function setPassword(next){
  try{const r=await api('/api/password',jsonBody({old:$('pwOld').value,password:next})),j=await r.json();
    if(j.ok){state.password=!!next;$('pwOld').value=$('pwNew').value='';drawPassword()}
    $('pwMsg').className='note'+(j.ok?'':' err');$('pwMsg').textContent=j.ok?(next?'Passwort gesetzt. Andere Geräte müssen sich neu anmelden.':'Passwort entfernt.'):j.error}
  catch(e){$('pwMsg').textContent='Die Anzeige antwortet nicht.'}
}
$('pwForm').onsubmit=e=>{e.preventDefault();$('pwNew').value?setPassword($('pwNew').value):$('pwNew').focus()};
$('pwOff').onclick=()=>setPassword('');
$('logout').onclick=async()=>{await api('/api/logout',jsonBody({}));location.reload()};

(async()=>{
  try{
    state=await(await api('/api/state')).json();
    $('provider').append(...state.providers.map(p=>el('option',{value:p.id,textContent:p.name})));
    adopt(await(await api('/api/settings')).json());
  }catch(e){$('live').textContent='Die Einstellungen konnten nicht geladen werden. Seite neu laden.';return}
  $('upd').textContent='Version '+state.version;drawPassword();preview();
  for(const s of cfg.stops)await loadLines(s);
  updStatus();
})();
</script>
</body></html>)rawliteral";

// Setup page (/dev): panel variant and preparing a device for shipping.
static const char DEV_PAGE[] = R"rawliteral(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Busanzeige – Einrichtung</title>
<style>
:root{color-scheme:light dark;--bg:#E9ECEB;--card:#fff;--ink:#15181A;--muted:#56605D;--err:#B3261E}
@media (prefers-color-scheme:dark){:root{--bg:#0F1213;--card:#1A1F21;--ink:#EEF1F0;--muted:#A0AAA7;--err:#C7443A}}
body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
main{max-width:480px;margin:0 auto;padding:20px;display:grid;gap:16px}h1{font-size:1.4rem;margin:8px 0 0}h2{font-size:1.1rem;margin:0 0 10px}
section{background:var(--card);border-radius:14px;padding:18px}
.note{color:var(--muted);font-size:.9rem;margin:8px 0 0}a{color:inherit}
label{display:flex;align-items:center;gap:10px;font-weight:600;cursor:pointer}input{width:22px;height:22px}
button{margin-top:12px;width:100%;font:700 1rem system-ui,sans-serif;padding:13px;border:0;border-radius:10px;background:var(--err);color:#fff;cursor:pointer}
button.plain{background:var(--ink);color:var(--card)}table{width:100%;border-collapse:collapse}td,th{text-align:right;padding:3px 0}td:first-child,th:first-child{text-align:left}button:disabled{opacity:.5}#status{min-height:1.5em;margin:0;font-weight:600}
</style></head><body>
<main>
<h1>Einrichtung</h1>
<section><h2>Display</h2>
<label><input type="checkbox" id="invert"> Farben umkehren</label>
<p class="note">Einschalten, wenn die Anzeige wie ein Negativ aussieht (Platine mit zwei USB-Buchsen). Gilt sofort.</p></section>
<section><h2>Umzug oder Weitergabe</h2>
<p class="note">Löscht die WLAN-Zugangsdaten und startet neu. Danach zeigt das Display die WLAN-Liste. Haltestellen, Aussehen und Passwort bleiben erhalten.</p>
<button id="forget">WLAN löschen</button></section>
<section><h2>Läuft alles flüssig?</h2>
<p class="note">Eine Minute lang schneit es, Fahrzeuge kommen nacheinander und jedes Mal werden danach neue Abfahrten geladen. Das Display misst dabei die längste Pause zwischen zwei Bildern und zeigt sie im Titel.</p>
<button id="test" class="plain">Eine Minute messen</button><div id="result" class="note"></div></section>
<p id="status" role="status"></p>
<p class="note"><a href="/">Zurück zu den Einstellungen</a></p>
</main>
<script>
const $=id=>document.getElementById(id),post=(p,b)=>fetch(p,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});let cfg=null;
(async()=>{try{cfg=await (await fetch('/api/settings')).json();$('invert').checked=!!cfg.invert}catch(e){$('status').textContent='Einstellungen nicht geladen.'}})();
$('invert').onchange=async e=>{if(!cfg)return;cfg.invert=e.target.checked;
  try{const r=await post('/api/settings',cfg);if(!r.ok)throw 0;$('status').textContent='Gespeichert.'}
  catch(_){$('status').textContent='Speichern fehlgeschlagen.'}};
const MOVES={car:'Fahrzeug',rows:'Zeilen',snow:'Schnee',sleigh:'Weihnachten',newYear:'Silvester'},WAITS={web:'Webseite',picture:'Bild',board:'Tafel',loop:'Hintergrund',other:'Sonstiges'};
async function report(){const s=await (await fetch('/api/state')).json(),f=s.frames||{},r=$('result');
  r.innerHTML=(Object.keys(f).length?'<table><tr><th>Bewegung</th><th>Bilder</th><th>Malen</th><th>längste Pause</th></tr>'+Object.keys(f).map(k=>`<tr><td>${MOVES[k]}</td><td>${f[k].n}</td><td>${k=='snow'?'':f[k].ms+' ms'}</td><td>${f[k].gap} ms</td></tr>`).join('')+'</table>':'')+
    (s.pauses.length?'<p>Zuletzt gewartet: '+s.pauses.sort((a,b)=>a.ago-b.ago).map(p=>`${p.ms} ms vor ${p.ago} s (${WAITS[p.what]}${p.loading?', beim Laden':''})`).join(', ')+'</p>':'')}
report().catch(()=>{});
$('test').onclick=async()=>{const b=$('test');b.disabled=true;$('result').textContent='';
  try{const r=await post('/api/play',{test:60});if(!r.ok)throw 0;
    for(let i=62;i;i--){b.textContent=`Misst noch ${i} s`;await new Promise(f=>setTimeout(f,1000))}
    await report()}catch(e){$('result').textContent='Hat nicht geklappt.'}
  b.textContent='Noch einmal messen';b.disabled=false};
$('forget').onclick=async()=>{if(!confirm('WLAN wirklich löschen? Das Gerät ist danach nicht mehr im Netz.'))return;$('forget').disabled=true;
  try{const r=await post('/api/wifi/forget',{});if(!r.ok)throw 0;$('status').textContent='WLAN gelöscht. Das Gerät startet neu und zeigt die WLAN-Liste.'}
  catch(e){$('status').textContent='Fehlgeschlagen.';$('forget').disabled=false}};
</script></body></html>)rawliteral";
