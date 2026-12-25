// The web interface as one static page. It gets all values from /json.
#pragma once
#include <Arduino.h>

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED-Torch</title>
<style>
:root{color-scheme:dark}
*{box-sizing:border-box}
body{margin:0 auto;padding:1rem;max-width:44rem;font:16px/1.4 system-ui,sans-serif;background:#161210;color:#f1e9e2}
header{display:flex;align-items:center;justify-content:space-between;gap:1rem}
h1{font-size:1.3rem;margin:0}
h2{font-size:1rem;margin:1.6rem 0 .6rem}
button{font:inherit;color:inherit;background:#2b2420;border:1px solid #4a3e37;border-radius:.5rem;padding:.6rem;min-height:2.75rem;cursor:pointer}
button.on{background:#ff9a3c;border-color:#ff9a3c;color:#1c1009;font-weight:600}
:focus-visible{outline:2px solid #ffd2a3;outline-offset:2px}
#effects{display:grid;grid-template-columns:repeat(auto-fill,minmax(9.5rem,1fr));gap:.5rem}
#effects button{overflow-wrap:anywhere}
label{display:grid;grid-template-columns:8rem 1fr 3.5rem;gap:.7rem;align-items:center;min-height:2.75rem}
label output{text-align:right;font-variant-numeric:tabular-nums}
input{font:inherit;width:100%;accent-color:#ff9a3c}
input[type=checkbox]{width:1.4rem;height:1.4rem}
input[type=color]{height:2.2rem;padding:0;border:0;background:none}
form input{grid-column:2/4;background:#2b2420;color:inherit;border:1px solid #4a3e37;border-radius:.4rem;padding:.45rem}
summary{cursor:pointer;margin-top:1.6rem;padding:.4rem 0}
footer{margin-top:1.6rem;font-size:.85rem;color:#b5a69b}
#error{color:#ffb4a4}
</style></head><body>
<header><h1>LED-Torch</h1><button id="off">Lights off</button></header>
<p id="error" role="alert" hidden>No connection to the torch</p>
<h2>Light</h2><div id="light"></div>
<h2 id="settingsTitle">Effect settings</h2><div id="params"></div>
<button id="reset">Restore defaults</button>
<h2>Torch size</h2>
<form id="size">
<label>LEDs per winding<input name="perwinding" type="number" min="3" max="60" required></label>
<label>Windings<input name="windings" type="number" min="3" max="200" required></label>
<button>Apply size</button> <span id="sizeState" role="status"></span>
</form>
<h2>Effect</h2><div id="effects"></div>
<details><summary>MQTT and WiFi</summary>
<form id="mqtt">
<label>Server<input name="server" maxlength="40" placeholder="empty = off"></label>
<label>Port<input name="port" type="number" min="1" max="65535"></label>
<label>User<input name="user" maxlength="32" autocomplete="off"></label>
<label>Password<input name="password" type="password" maxlength="64" placeholder="unchanged" autocomplete="new-password"></label>
<button>Save MQTT</button> <span id="mqttState" role="status"></span>
</form>
<p><button id="erase">Erase WiFi credentials</button></p>
</details>
<footer id="info"></footer>
<script>
const $=id=>document.getElementById(id);
// name, label, min, max, bit in "uses" (effects.h)
const LIGHT=[['brightness','Brightness',0,255],['powerlimit','Current limit (mA)',100,10000,0,100]];
const MAX_LEDS=600;
const PARAMS=[['speed','Step (ms)',1,500,2],['eyewidth','Eye width',1,77,4],['eyespace','Eye distance',1,77,8],
['fade','Fade',0,1,16],['fadespeed','Fade speed',1,255,32],['flashes','Flashes',1,100,64],
['delay','Flash time (ms)',1,500,128],['pause','Pause (ms)',1,5000,128],
['fc1','Fire hue',1,10,256],['fc2','Fire saturation',1,255,256],['fc3','Fire brightness',1,255,256],['fc4','Fire contrast',1,50,256]];
let effects=[],state={},timer,pending={};
async function call(url,options){
  try{
    const r=await fetch(url,options);
    if(!r.ok)throw new Error(r.status);
    $('error').hidden=true;
    return await r.json();
  }catch(e){$('error').hidden=false;throw e}
}
// collects quick changes of a slider into one request
function change(name,value){
  pending[name]=value;
  clearTimeout(timer);
  timer=setTimeout(()=>{const p=new URLSearchParams(pending);pending={};call('/set?'+p).then(show).catch(()=>{})},120);
}
function control([name,text,min,max,bit,step]){
  const l=document.createElement('label'),i=document.createElement('input'),o=document.createElement('output');
  l.append(text,i,o);l.dataset.uses=bit||0;i.id=name;
  if(name=='fade'){i.type='checkbox';i.onchange=()=>change(name,i.checked?1:0)}
  else{i.type='range';i.min=min;i.max=max;i.step=step||1;i.oninput=()=>{o.value=i.value;change(name,i.value)}}
  return l;
}
function show(s){
  state=s;
  const busy=Object.keys(pending).length>0;
  const uses=effects[s.effect]?effects[s.effect].uses:0;
  [...$('effects').children].forEach(b=>{const on=b.value==s.effect;b.classList.toggle('on',on);b.setAttribute('aria-pressed',on)});
  document.querySelectorAll('#params label').forEach(l=>l.hidden=!(uses&l.dataset.uses));
  document.querySelectorAll('#params label').forEach(l=>l.style.display=l.hidden?'none':'');
  $('settingsTitle').textContent=(effects[s.effect]?effects[s.effect].name:'Effect')+' settings';
  $('settingsTitle').hidden=$('reset').hidden=!uses;
  if(!busy){
    [...LIGHT,...PARAMS].forEach(([n])=>{const i=$(n);if(n=='fade')i.checked=!!s[n];else{i.value=s[n];i.nextSibling.value=s[n]}});
    $('color').value='#'+[s.red,s.green,s.blue].map(v=>v.toString(16).padStart(2,'0')).join('');
  }
  $('mqttState').textContent=s.mqtt.server?(s.mqtt.connected?'connected':'not connected'):'off';
  const u=s.uptime,d=Math.floor(u/86400),h=Math.floor(u/3600)%24,m=Math.floor(u/60)%60;
  $('info').textContent=`Version ${s.version} | running for ${d}d ${h}h ${m}min | WiFi ${s.rssi} dBm`+(s.vcc?` | ${(s.vcc/1000).toFixed(2)} V`:'');
}
async function start(){
  LIGHT.forEach(c=>$('light').append(control(c)));
  const l=document.createElement('label'),i=document.createElement('input');
  l.append('Color',i);l.dataset.uses=1;i.type='color';i.id='color';
  i.oninput=()=>['red','green','blue'].forEach((n,k)=>change(n,parseInt(i.value.substr(1+k*2,2),16)));
  $('params').append(l,...PARAMS.map(control));
  $('reset').onclick=()=>change('reset',1);
  $('off').onclick=()=>change('effect',0);
  $('mqtt').onsubmit=e=>{e.preventDefault();call('/mqtt',{method:'POST',body:new URLSearchParams(new FormData(e.target))}).then(show).catch(()=>{})};
  $('size').oninput=sizeText;
  $('size').onsubmit=e=>{e.preventDefault();if(sizeText())call('/size',{method:'POST',body:new URLSearchParams(new FormData(e.target))}).then(s=>{show(s);$('sizeState').textContent+=', saved'}).catch(()=>{})};
  $('erase').onclick=()=>{if(confirm('The torch forgets your WiFi and restarts. Continue?'))fetch('/erasewlan',{method:'POST'})};
  await load();
  setInterval(()=>{if(!document.hidden)refresh()},5000);
}
function sizeText(){
  const f=$('size').elements,n=f.perwinding.value*f.windings.value,ok=n<=MAX_LEDS;
  $('sizeState').textContent=ok?n+' LEDs':n+' LEDs, at most '+MAX_LEDS+' are possible';
  return ok;
}
async function load(){
  effects=await call('/json/effects');
  // the fire comes first, the others keep their order
  const order=[...effects.keys()].filter(n=>n);order.sort((a,b)=>(effects[b].name=='Firetorch')-(effects[a].name=='Firetorch'));
  order.forEach(n=>{const e=effects[n];const b=document.createElement('button');b.textContent=e.name;b.value=n;b.onclick=()=>change('effect',n);$('effects').append(b)});
  const s=await call('/json');show(s);
  ['perwinding','windings'].forEach(n=>$('size').elements[n].value=s[n]);sizeText();
  ['server','port','user'].forEach(n=>$('mqtt').elements[n].value=s.mqtt[n]);
}
function refresh(){(effects.length?call('/json').then(show):load()).catch(()=>{})}
start().catch(()=>setInterval(refresh,5000));
</script></body></html>)HTML";
