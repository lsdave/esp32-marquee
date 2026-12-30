const char page[] PROGMEM=R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Marquee · Control room</title>
<style>
*{box-sizing:border-box}body{background:#101417;color:#eef3f3;font:15px/1.5 system-ui;margin:0 auto;max-width:920px;padding:24px 16px 96px}
header,.row,footer{display:flex;align-items:center;gap:9px;flex-wrap:wrap}header,footer{justify-content:space-between}h1{font-size:24px;margin:0;letter-spacing:-1px}h1:before{content:'⠿';color:#67e5b0;margin-right:10px}
small,label,p,#status{color:#acbbc0;font-size:14px}canvas{display:block;width:100%;background:#060909;border-radius:12px;padding:12px;margin:18px 0}
section,details{background:#1a2126;border:1px solid #313b41;border-radius:12px;margin:10px 0;padding:16px}
summary,h2{cursor:pointer;font-size:17px;font-weight:650;margin:0}summary::marker{color:#67e5b0}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(220px,100%),1fr));gap:12px;margin:12px 0}
input,select,button{font:inherit;color:inherit;border:1px solid #405059;border-radius:7px;background:#11171b;padding:10px;max-width:100%}
input,select{display:block;color:white;width:100%;margin-top:4px;height:46px}button{background:#28353b;cursor:pointer}button:hover{border-color:#67e5b0}
.primary{background:#67e5b0;color:#092819;font-weight:650}#rotate{color:#ffc29c}
footer{position:fixed;bottom:0;left:0;right:0;background:#101417f7;border-top:1px solid #364147;padding:12px max(16px,calc(50% - 444px));z-index:1}
#notice{flex:1;color:#88ebc4}#list .row{margin:6px 0}#list label{flex:1;text-transform:capitalize}input[type=checkbox]{display:inline;width:18px;height:18px;vertical-align:middle;accent-color:#67e5b0}
#key{font:16px monospace;margin:12px 0}button:disabled{opacity:.4}
#list label{min-width:95px;text-transform:none;overflow-wrap:anywhere}#list button{padding:7px}
#editor{color:inherit;background:#1a2126;border:1px solid #405059;border-radius:15px;width:min(650px,96vw);max-height:90dvh;padding:18px}
#editor::backdrop{background:#05090bd9}
textarea{display:block;background:#101417;border:1px solid #405059;border-radius:8px;width:100%;resize:vertical;color:white;font:16px system-ui;padding:10px;margin-top:6px}
#editor header{margin:8px 0 14px}#gallery{display:grid;gap:7px;grid-template-columns:repeat(auto-fit,minmax(85px,1fr));margin:10px 0}
#gallery button{font-size:12px;padding:6px;background:#101417}
#savedArt canvas,#gallery canvas{width:52px;height:52px;margin:0 auto;padding:0}
#gallery button[aria-pressed=true],#eraser[aria-pressed=true]{border-color:#67e5b0;color:#67e5b0;background:#14362c}
#board{display:grid;grid-template-columns:repeat(8,1fr);gap:3px;margin:15px auto;width:min(100%,336px);touch-action:none;user-select:none}
#board button{aspect-ratio:1;padding:0;border-radius:4px}
#problem,#deleteItem{color:#ffb09b}#fit{overflow-wrap:anywhere;white-space:pre-wrap}
#studio{padding:10px;background:#222d32;border-radius:12px}
#brush{width:65px}#editor .actions{margin-bottom:0}
</style>
<header><h1>Marquee</h1><span id="status">Connecting…</span></header>
<canvas width="640" height="160" id="screen" aria-label="Display preview"></canvas>
<div class="row"><label>Panel snapshots<select id="sampling"><option value="200">Quick · 5 per second</option><option value="500" selected>Normal · 2 per second</option><option value="2000">Light · every 2 seconds</option><option value="0">Paused</option></select></label><button id="snap">Refresh now</button><small id="stamp"></small></div>
<div class="row"><strong id="meter">Estimating LED current…</strong><small id="rate"></small></div>
<progress id="gauge" style="width:100%;accent-color:#67e5b0" value="0" max="1000"></progress>
<section><h2>Send a message</h2>
<input id="msg" maxlength="120" placeholder="Type an announcement" aria-label="Announcement">
<div class="grid"><label>Animated icon<select id="graphic"></select></label><label>Seconds · 0 for automatic<input type="number" min="0" max="300" value="0" id="duration"></label></div>
<div class="row"><button class="primary" id="send">Show now</button><button id="clear">Resume playlist</button></div></section>
<details><summary>Q-SYS control</summary><div class="grid" id="qs"></div>
<label>UDP key<input readonly id="key" type="password" placeholder="Hidden"></label>
<div class="row"><button id="reveal">Reveal key</button><button id="copy">Copy</button><button id="rotate">Regenerate</button></div>
<p id="hint">Use this key in qsys.lua. Keep UDP on a trusted LAN. Zero seconds uses the message length.</p></details>
<details><summary>Playlist &amp; icons</summary><p>Check items to include them. Use arrows to change the order.</p><div class="row"><button id="newItem" class="primary" disabled>+ New message</button><small id="itemCount"></small></div><p>BTC and ETH stay still. Slides play once per item. New messages start at the top. Move them with the arrows and use Save &amp; restart to publish.</p><div id="list"></div><div id="pl" class="grid"></div></details>
<details><summary>Display · scrolling, colors &amp; power</summary>
<div id="motion" class="grid"></div>
<div class="row"><button id="slower">Slower</button><button id="faster">Faster</button><small id="pace"></small></div>
<p>Higher milliseconds = slower motion. Crisp scrolling moves one whole pixel at a time. Try 96 ms. The preview is sampled and does not show full-speed motion.</p>
<div id="disp" class="grid"></div>
<h2>WS2812 current limit</h2>
<div id="power" class="grid"></div><p id="estimate"></p>
<p>Estimates include 1 mA idle per LED plus the lit RGB channels. Allow additional headroom for the ESP32 and other loads. Use a suitable supply, wiring and fuse. GPIO 2 · 32 × 8 GRB.</p></details>
<details><summary>Playlist timing</summary>
<div class="grid" id="transition"></div><p>Crossfade between items for up to 5 seconds. Set to 0 for an instant cut. The dissolve adds time between items and leaves Q-SYS alerts immediate.</p>
<p>Set holds and pauses in seconds. A zero hold uses the global static duration, except temperature, where zero keeps the original combined weather line.</p>
<h2>Weather</h2><div class="grid" id="weatherTime"></div>
<h2>Clock, smile &amp; welcome</h2><div class="grid" id="staticTime"></div>
<p>Scrolling items pause on the first and last visible letters. Each symbol gets its own turn. For speed, use 0 for the global setting or 20–300 ms per pixel.</p>
<div id="timed"></div>
<button class="primary" id="applyTime">Save timing only</button>
<p>Applies on the next appearance without restarting. Other edits still need Save &amp; restart.</p></details>
<details><summary>Weather &amp; clock</summary><div id="wx" class="grid"></div><p>Weather by Open-Meteo · CC BY 4.0. Use a POSIX time zone such as UTC0 or EST5EDT,M3.2.0,M11.1.0.</p></details>
<details><summary>Stocks &amp; crypto</summary><p>Green means above yesterday’s first local quote. Red means below. Unchanged prices and missing comparisons use the playlist color.</p><p>Up to five USD symbols per feed, separated by commas.</p><div id="quotes" class="grid"></div><label><input type="checkbox" id="forget"> Remove saved Finnhub token</label></details>
<details><summary>Wi-Fi &amp; security</summary><p>Leave passwords blank to keep them. Leave the static IP blank for DHCP. Use a trusted network because HTTP is unencrypted.</p><div class="grid" id="net"></div><label><input id="openwifi" type="checkbox"> Clear Wi-Fi password for an open network</label></details>
<details><summary>Firmware update</summary>
<p id="buildInfo">Reading build…</p>
<div class="row"><button class="primary" id="checkGit" disabled>Check GitHub</button><button id="installGit" hidden>Install update</button></div>
<p id="gitInfo" role="status">Source · lsdave/esp32-marquee on GitHub</p>
<h2>Manual upload</h2><p>Choose only a trusted Marquee application .bin for ESP32-WROOM. Keep power connected throughout.</p><input type="file" id="file" accept=".bin"><br><button id="update">Install firmware</button></details>
<footer><span id="notice">Changes save on the ESP32</span><button class="primary" id="save" disabled>Save &amp; restart</button></footer>
<dialog id="editor" aria-labelledby="editTitle">
<header><h2 id="editTitle">New message</h2><button id="cancelEdit">Cancel</button></header>
<label>Message · up to 120 printable ASCII characters<textarea rows="2" maxlength="120" id="bodyText" placeholder="Doors open at 7 PM"></textarea></label>
<div class="grid"><label>Playback<select id="mode"><option value="1">Scroll across display</option><option value="0">Still pages</option></select></label>
<label id="speedLabel">ms per pixel · 0 uses global<input type="number" id="itemSpeed" min="0" max="300"></label>
<label id="holdLabel">Seconds per page<input type="number" id="itemHold" min="1" max="120"></label></div>
<p id="fit"></p>
<header><h2>Icon gallery</h2><label>Icon motion<select id="animateIcon"></select></label></header>
<div id="gallery"></div><div id="savedArt" class="row"></div>
<div id="studio" hidden>
<header><h2>Pixel painter · 8 × 8</h2><small>Choose Original to blink</small></header>
<div class="row"><label>Brush<input id="brush" type="color" value="#ff6933"></label><button id="eraser">Eraser</button><button id="undo">Undo</button><button id="wipe">Clear</button></div>
<div id="board"></div></div>
<div id="problem" role="alert"></div>
<header class="actions"><button id="deleteItem">Delete</button><button id="commit" class="primary">Add to playlist</button></header>
</dialog>
<script>
const $=id=>document.getElementById(id), note=s=>$('notice').textContent=s
async function api(path,data){
 const r=await fetch('/'+path,data===undefined?{}:{method:'POST',headers:{'X-Marquee':'1'},body:data instanceof FormData?data:typeof data==='string'?data:JSON.stringify(data)})
 const s=await r.text();if(!r.ok)throw Error(s||'Request failed');return s
}
function click(id,f){$(id).onclick=async()=>{try{await f()}catch(e){note(e.message)}}}
let busy=false, timerLive, polling=false
$('sampling').onchange=()=>{clearTimeout(timerLive);if(+$('sampling').value)live()}
$('snap').onclick=()=>{clearTimeout(timerLive);live()}
async function live(){
 if(polling)return
 polling=true
 if(!busy&&!document.hidden)try{
 let [ip,state,pixels,ma,scale,limited,fps,cap]=(await api('live')).split(' ')
 $('status').textContent=ip+'  ·  '+state
 $('meter').textContent='LED estimate · '+ma+' / '+cap+' mA'+(limited==='1'?' · Limiting':'')
 $('rate').textContent=fps+' fps · brightness '+Math.round(scale*1000/255)/10+'%'
 $('gauge').max=+cap;$('gauge').value=+ma
 let [indices,palette]=pixels.split(':')
 if(pixels.startsWith('!'))palette=pixels.slice(1)
 $('stamp').textContent='Captured '+new Date().toLocaleTimeString()
 let c=$('screen').getContext('2d')
 for(let i=0;i<256;i++){let j=(pixels.startsWith('!')?i:alphabet.indexOf(indices[i]))*6;let hex=palette.slice(j,j+6).replace(/../g,h=>Math.round(255*Math.pow(parseInt(h,16)/255,1/2.2)).toString(16).padStart(2,'0'));c.fillStyle=hex==='000000'?'#192324':'#'+hex;c.beginPath();c.arc(i%32*20+10,Math.floor(i/32)*20+10,7.6,0,7);c.fill()}
 }catch{$('status').textContent='Reconnecting…'}
 polling=false
 const interval=+$('sampling').value
 if(interval)timerLive=setTimeout(live,interval)
}
const icons=['Heart','Sun','Cloud','Rain','Chart','Coin','Bell','Smile','None']
icons.forEach((s,i)=>$('graphic').add(new Option(s,i)));$('graphic').value=6
click('send',async()=>note(await api('message',{text:$('msg').value,icon:+$('graphic').value,seconds:+$('duration').value})))
click('clear',async()=>note(await api('message',{clear:true})))
function hide(){ $('key').value='';$('reveal').textContent='Reveal key' }
let timer
async function show(action){
 $('key').value=await api('key',action);$('key').type='text';$('reveal').textContent='Hide key'
 clearTimeout(timer);timer=setTimeout(hide,60000)
}
click('reveal',()=> $('key').value?hide():show('show'))
click('copy',async()=>{if(!$('key').value)await show('show');$('key').select();note(document.execCommand('copy')?'Key copied':'Use Ctrl+C to copy selection')})
click('rotate',async()=>{if(confirm('Replace the Q-SYS key immediately? The old key will stop working.')){await show('rotate');$('hint').textContent='New key saved. Replace the key in qsys.lua now.';note('Key regenerated')}})
const rawBrightness=()=>Math.max(1,Math.floor(Number($('brightness').value)*255/100+1e-8))
const fields=[]
const effects=['Still','Original','From left','From top','From bottom','From right']
;['Still','Use playlist setting',...effects.slice(2),'Original'].forEach((label,i)=>$('animateIcon').add(new Option(label,i)))
let previewStart=0
const alphabet='0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_.~'
const builtins=['welcome','clock','smile','weather','stocks','crypto']
let library=[],editing=-1,picked=8,art=[],historyArt=[],drawing=false,erase=false
const names=[...icons,'Draw your own']
const masks=[[0,102,255,255,126,60,24,0],[8,66,60,189,60,60,66,16],[0,0,56,124,254,255,126,0],[24,60,126,255,126,0,68,17],[0,15,7,15,25,48,96,192],[60,66,153,165,165,153,66,60],[24,60,60,60,126,255,0,24],[60,126,219,255,189,195,126,60]]
const colors=['#ff365b','#ffe332','#adfaff','#47bfff','#40ff88','#ffaa26','#ffee23','#5effff']
function rgb(v){return 'rgb('+[(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31].join(',')+')'}
function drawIcon(canvas,id,phase,bits,dx=0,dy=0){
 let ctx=canvas.getContext('2d');ctx.clearRect(0,0,80,80)
 for(let i=0;i<64;i++){
 let x=i%8,y=i>>3,line=masks[id]?.[y]||0
 if(phase){
 if(id===0||id===2)y--
 if(id===7&&y===2)line=251
 if(id===3&&y>=6)line=y===6?17:68
 if(id===5)line=y===0||y===7?24:36
 if(id===1&&(y===0||y===7))line=36
 if(id===4&&y<3)line=0
 if(id===6&&y===7)line=12
 }
 if(id===9?(!phase&&bits[i]):line&(128>>x)){
 ctx.fillStyle=id===9?rgb(bits[i]):colors[id];ctx.fillRect((x+dx)*10+1,(y+dy)*10+1,8,8)
 }
 }
}
function refreshGallery(){
 const mode=+$('animateIcon').value===1?+($('entrance')?.value||0):+$('animateIcon').value
 const age=(performance.now()-previewStart)%1600
 const phase=(mode===1||mode===6)&&Math.floor(age/320)%2
 const shift=Math.max(0,7-Math.floor(age/48))
 const dx=mode===2?-shift:mode===5?shift:0,dy=mode===3?-shift:mode===4?shift:0
 document.querySelectorAll('#gallery canvas').forEach((c,i)=>drawIcon(c,i,phase,art,dx,dy))
}
function updateFit(){
 const scroll=$('mode').value==='1',width=picked===8?5:4
 $('speedLabel').hidden=!scroll;$('holdLabel').hidden=scroll
 let s=$('bodyText').value,pages=[]
 for(let i=0;i<s.length;i+=width)pages.push(s.slice(i,i+width))
 $('fit').textContent=scroll?s.length+' / 120 characters':width+' characters per page · '+pages.join(' | ')
}
function choose(i){
 picked=i;$('studio').hidden=i!==9
 Array.from($('gallery').children).forEach((b,j)=>b.setAttribute('aria-pressed',i===j))
 updateFit();refreshGallery()
}
for(let i=0;i<names.length;i++){
 let b=document.createElement('button'),c=document.createElement('canvas')
 c.width=c.height=80;b.append(c,names[i]);b.onclick=()=>choose(i);$('gallery').append(b)
}
function repaint(){
 Array.from($('board').children).forEach((b,i)=>b.style.background=art[i]?rgb(art[i]):'#101416')
 refreshGallery()
}
function remember(){historyArt.push(art.slice());if(historyArt.length>32)historyArt.shift()}
function paint(i){
 const n=parseInt($('brush').value.slice(1),16)
 art[i]=erase?0:((n>>8)&0xf800)|((n>>5)&0x7e0)|((n>>3)&31)
 repaint()
}
for(let i=0;i<64;i++){
 let b=document.createElement('button');b.dataset.cell=i;b.setAttribute('aria-label','Pixel '+(i%8+1)+', '+((i>>3)+1))
 b.onpointerdown=e=>{e.preventDefault();remember();drawing=true;paint(i)}
 b.onclick=e=>{if(!e.detail){remember();paint(i)}}
 $('board').append(b)
}
$('board').onpointermove=e=>{if(drawing){let i=document.elementFromPoint(e.clientX,e.clientY)?.dataset.cell;if(i!==undefined)paint(+i)}}
window.onpointerup=window.onpointercancel=()=>drawing=false
function setErase(v){erase=v;$('eraser').setAttribute('aria-pressed',v)}
$('eraser').onclick=()=>setErase(!erase);$('brush').oninput=()=>setErase(false)
$('undo').onclick=()=>{if(historyArt.length){art=historyArt.pop();repaint()}}
$('wipe').onclick=()=>{remember();art.fill(0);repaint()}
$('animateIcon').onchange=()=>{previewStart=performance.now();refreshGallery()}
$('mode').onchange=$('bodyText').oninput=updateFit
setInterval(()=>{if($('editor').open&&!document.hidden)refreshGallery()},48)
function loadDrawings(){
 const root=$('savedArt');root.replaceChildren()
 const seen=new Set()
 for(const m of library){
  if(!m||!m.art.match(/[1-9a-f]/)||seen.has(m.art))continue
  seen.add(m.art)
  if(seen.size===1){let title=document.createElement('small');title.textContent='Reuse a drawing';root.append(title)}
  const bits=m.art.match(/..../g).map(h=>parseInt(h,16))
  let button=document.createElement('button'),canvas=document.createElement('canvas')
  canvas.width=canvas.height=80
  drawIcon(canvas,9,false,bits)
  button.append(canvas);button.title=m.text;button.setAttribute('aria-label','Reuse drawing from '+m.text)
  button.onclick=()=>{remember();art=bits.slice();choose(9);repaint()}
  root.append(button)
 }
}
function edit(i,copy){
 if(i<0&&!library.includes(null))return note('All eight message slots are full.')
 editing=i
 let m=library[i]||copy||{text:'',icon:8,art:'0000'.repeat(64),animated:1,seconds:4,scroll:1,speed:0}
 $('editTitle').textContent=i<0?'New message':'Edit message'
 $('commit').textContent=i<0?'Add to playlist':'Apply changes'
 $('deleteItem').hidden=i<0;$('problem').textContent=''
 $('bodyText').value=m.text;$('mode').value=m.scroll;$('itemSpeed').value=m.speed;$('itemHold').value=m.seconds
 $('animateIcon').value=m.animated;previewStart=performance.now()
 art=m.art.match(/..../g).map(h=>parseInt(h,16));historyArt=[];setErase(false);choose(m.icon);repaint();loadDrawings()
 $('editor').showModal();$('editor').scrollTop=0;$('bodyText').focus()
}
function listOrder(checked=false){return Array.from(document.querySelectorAll('#list input')).filter(e=>!checked||e.checked).map(e=>e.value)}
function renderRows(order,enabled){
 $('list').replaceChildren()
 for(let name of new Set([...order,...builtins,...library.map((m,i)=>'m'+i)])){
 let i=/^m[0-7]$/.test(name)?Number(name[1]):-1,m=library[i]
 if(!builtins.includes(name)&&!m)continue
 let r=document.createElement('div');r.className='row'
 r.innerHTML='<label><input type="checkbox"> <span></span></label><button aria-label="Move up">↑</button><button aria-label="Move down">↓</button>'
 r.querySelector('span').textContent=m?m.text:name
 let box=r.querySelector('input');box.value=name;box.checked=enabled.includes(name)
 let [up,down]=r.querySelectorAll('button')
 up.onclick=()=>r.previousElementSibling?.before(r)
 down.onclick=()=>r.nextElementSibling?.after(r)
 if(m){
  let editBtn=document.createElement('button'),dup=document.createElement('button')
  editBtn.textContent='Edit';dup.textContent='Copy';editBtn.onclick=()=>edit(i);dup.onclick=()=>edit(-1,m)
  r.insertBefore(editBtn,up);r.insertBefore(dup,up)
 }
 $('list').append(r)
 }
 $('itemCount').textContent=library.filter(Boolean).length+' / 8 messages'
}
$('newItem').onclick=()=>edit(-1)
$('cancelEdit').onclick=()=>$('editor').close()
function finishEdit(order,enabled){
 renderRows(order,enabled);$('editor').close();note('Playlist edited. Save & restart to publish.')
}
$('deleteItem').onclick=()=>{
 if(confirm('Remove this message and its drawing?')){library[editing]=null;finishEdit(listOrder(),listOrder(true))}
}
$('commit').onclick=()=>{
 let text=$('bodyText').value,speed=+$('itemSpeed').value,seconds=+$('itemHold').value
 const fail=s=>$('problem').textContent=s
 if(!text.trim()||/[^ -~]/.test(text)||text.length>120)return fail('Enter 1–120 printable ASCII characters on one line.')
 if(!Number.isInteger(speed)||(speed!==0&&(speed<20||speed>300)))return fail('Use 0 or 20–300 ms per pixel.')
 if(!Number.isInteger(seconds)||seconds<1||seconds>120)return fail('Choose 1–120 seconds per page.')
 if(picked===9&&!art.some(Boolean))return fail('Paint at least one pixel or select None.')
 const i=editing<0?library.indexOf(null):editing
 library[i]={text,icon:picked,art:art.map(v=>v.toString(16).padStart(4,'0')).join(''),animated:+$('animateIcon').value,scroll:+$('mode').value,seconds,speed}
 let enabled=listOrder(true),order=listOrder()
 if(editing<0){enabled.push('m'+i);order.unshift('m'+i)}
 finishEdit(order,enabled)
}

async function init(){
 const c=JSON.parse(await api('config'))
 function field(group,k,title,type='text',min,max){
 let label=document.createElement('label');label.textContent=title
 let el=document.createElement(Array.isArray(type)?'select':'input')
 if(Array.isArray(type))type.forEach((s,i)=>el.add(new Option(s,k==='unit'?s:i)))
 else el.type=type
 if(min!==undefined){el.min=min;el.max=max;el.step=['lat','lon'].includes(k)?'any':'1';el.required=true}
 el.id=k;el.value=c[k]??'';el.autocomplete='off'
 if(type==='password')el.placeholder=k==='token'&&!c.hasToken?'Not set':'Leave blank to keep'
 label.append(el);$(group).append(label);fields.push(el)
 }
 const num=(g,k,t,a,b)=>field(g,k,t,'number',a,b)
 num('qs','port','UDP port',1024,65535);num('qs','seconds','Default interrupt seconds',0,300)
 library=c.messages||Array(8).fill(null)
 renderRows(c.order.split(','),c.order.split(','))
 $('newItem').disabled=false
 field('pl','entrance','Playlist icon motion',effects)
 field('pl','welcome','Welcome text');field('pl','icon','Welcome icon',icons);num('pl','hold','Static card seconds',1,60)
 const timing=[]
 function seconds(group,key,label){
  num(group,key,label,0,120);$(key).step='0.05';timing.push(key)
 }
 seconds('transition','fade','Dissolve duration · seconds')
 $('fade').max=5
 seconds('weatherTime','tempHold','Temperature hold · s')
 seconds('weatherTime','weatherHold','Short condition hold · s')
 for(let name of ['Clock','Smile','Welcome'])seconds('staticTime',name.toLowerCase()+'Hold',name+' hold · s')
 for(let [key,name] of Object.entries({weather:'Scrolling conditions',welcome:'Scrolling welcome',stocks:'Stocks',crypto:'Crypto'})){
  let title=document.createElement('h2');title.textContent=name
  let grid=document.createElement('div');grid.className='grid';grid.id=key+'Timing'
  $('timed').append(title,grid)
  seconds(grid.id,key+'Start','Before scrolling · s')
  seconds(grid.id,key+'End','At the end · s')
  num(grid.id,key+'Step','Speed · ms per pixel',0,300);timing.push(key+'Step')
  $(key+'Step').oninput=e=>e.target.setCustomValidity(+e.target.value>0&&+e.target.value<20?'Use 0 or 20–300':'')
 }
 click('applyTime',async()=>{
  let values={}
  for(let k of timing){if(!$(k).reportValidity())return;values[k]=+$(k).value}
  note(await api('timing',values))
 })
 num('motion','speed','Scroll speed · ms per pixel',20,300)
 num('power','brightness','Maximum brightness · %',0.3,100)
 $('brightness').step='0.1';$('brightness').value=c.brightness===25?10:Math.ceil(c.brightness*1000/255)/10
 num('power','budget','LED current limit · mA',300,20000)
 num('power','full','Full white · mA per LED',10,80)
 function estimates(){
  $('pace').textContent=(1000/Math.max(20,+$('speed').value)).toFixed(1)+' pixels/sec'
  const white=256+Math.ceil(256*$('full').value*rawBrightness()/255)
  $('estimate').textContent='Full white before limiting ≈ '+white.toLocaleString()+' mA at this brightness. The live meter uses saved settings.'
 }
 for(let k of ['speed','full','brightness'])$(k).oninput=estimates
 $('slower').onclick=()=>{$('speed').stepUp(10);estimates()}
 $('faster').onclick=()=>{$('speed').stepDown(10);estimates()}
 estimates()
 field('disp','layout','Wiring pattern',Array.from({length:16},(_,i)=>['Top left','Top right','Bottom left','Bottom right'][i%4]+(i&4?' · columns':' · rows')+(i&8?' · zigzag':' · straight')))
 field('disp','color','Playlist text','color');field('disp','alert','Message & Q-SYS text','color')
 num('wx','lat','Latitude',-90,90);num('wx','lon','Longitude',-180,180);field('wx','unit','Temperature',['F','C']);field('wx','zone','Time zone')
 num('wx','weather','Refresh minutes',1,1440)
 field('quotes','token','Finnhub API token','password');field('quotes','stocks','Finnhub stocks');num('quotes','market','Stock refresh minutes',1,1440);field('quotes','coins','Coinbase crypto');num('quotes','crypto','Crypto refresh minutes',1,1440)
 field('net','ssid','2.4 GHz network');field('net','pass','Wi-Fi password','password');field('net','admin','New admin password · 12–48','password')
 for(let [k,t] of Object.entries({ip:'Static IP',gateway:'Gateway',mask:'Subnet mask',dns:'DNS server'}))field('net',k,t)
 installed=c.build;$('buildInfo').textContent='Installed build '+installed+' · ESP32-WROOM';$('checkGit').disabled=false
 $('save').disabled=false
}
async function restart(route,data){
 busy=true
 try{note('Working…');note(await api(route,data));setTimeout(()=>location.reload(),10000)}catch(e){busy=false;throw e}
}
click('save',async()=>{
 let d={}
 for(let el of fields){
 if(!el.checkValidity()){el.closest('details').open=true;el.reportValidity();return}
 if(el.type==='password'&&!el.value)continue
 d[el.id]=el.type==='number'||['layout','icon','entrance'].includes(el.id)?+el.value:el.value
 }
 d.messages=library
 d.brightness=rawBrightness()
 if($('forget').checked)d.token=''
 if($('openwifi').checked)d.pass=''
 d.order=Array.from(document.querySelectorAll('#list input:checked'),el=>el.value).join(',')
 if(!d.order)return note('Select at least one item')
 for(let k of ['stocks','coins'])d[k]=d[k].toUpperCase().replaceAll(' ','')
 await restart('save',d)
})
let installed=0,available
const target='esp32-wroom-4mb-marquee'
const repo='lsdave/esp32-marquee'
async function github(url){
 const res=await fetch(url,{cache:'no-store',credentials:'omit',referrerPolicy:'no-referrer'})
 if(!res.ok)throw Error('GitHub returned '+res.status+'. Retry later or upload a local file.')
 return res
}
click('checkGit',async()=>{
 $('checkGit').disabled=true;$('installGit').hidden=true
 try{
  $('gitInfo').textContent='Checking GitHub…'
  const root='https://raw.githubusercontent.com/'+repo+'/main/'
  const m=await (await github(root+'firmware.json')).json()
  if(m.target!==target||!Number.isSafeInteger(m.build)||m.build<1||!Number.isSafeInteger(m.size)||m.size<10000||m.size>1966080||!/^[a-f0-9]{64}$/.test(m.sha256))throw Error('Incompatible update manifest')
  available={...m,url:root+'Marquee-Web.bin?build='+m.build}
  $('gitInfo').textContent=m.build>installed?'Build '+m.build+' available · '+Math.ceil(m.size/1024)+' KiB':'No newer build available.'
  $('installGit').hidden=m.build<=installed
 }catch(e){$('gitInfo').textContent='Check failed. '+e.message}
 finally{$('checkGit').disabled=false}
})
click('installGit',async()=>{
 const m=available
 if(!m||m.build<=installed||!confirm('Install build '+m.build+' from '+repo+' and restart? Save edits first and keep power connected.'))return
 busy=true
 for(const id of ['checkGit','installGit','save','update'])$(id).disabled=true
 try{
  $('gitInfo').textContent='Downloading from GitHub…'
  const blob=await (await github(m.url)).blob()
  if(blob.size!==m.size||new Uint8Array(await blob.slice(0,1).arrayBuffer())[0]!==233)throw Error('Unexpected firmware file. Retry after GitHub refreshes its cache.')
  const data=new FormData();data.append('file',blob,'Marquee-Web.bin')
  $('gitInfo').textContent='Uploading and checking SHA-256 on the ESP32…'
  const res=await fetch('/update',{method:'POST',headers:{'X-Marquee':'1','X-Firmware-SHA256':m.sha256},body:data})
  const message=await res.text()
  if(!res.ok)throw Error(message)
  $('gitInfo').textContent=message
  setTimeout(()=>location.reload(),10000)
 }catch(e){
  $('gitInfo').textContent='Update failed. '+e.message
  busy=false
  for(const id of ['checkGit','installGit','save','update'])$(id).disabled=false
 }
})
click('update',async()=>{
 const f=$('file').files[0];if(!f||new Uint8Array(await f.slice(0,1).arrayBuffer())[0]!==233)return note('Choose an application binary')
 if(confirm('Install this firmware and restart?')){let data=new FormData();data.append('file',f);await restart('update',data)}
})
init().then(live).catch(e=>note(e.message))
</script></html>)HTML";
