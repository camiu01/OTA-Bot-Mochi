/**
 * @file settings_page.h
 * @brief Offline settings and explicitly requested network-time UI.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "network_page.h"
static const char SETTINGS_PAGE[] = R"HTML(<!doctype html>
<html lang="%LANG%"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>OTA bot settings</title>
<style>
:root{color-scheme:dark;font-family:system-ui,sans-serif;background:#101615;color:#eef5f2;accent-color:#a9e4ca;scrollbar-color:#79978a #101615;--ink:#a9e4ca;--card:#162120;--line:#34483f}
*{box-sizing:border-box}body{max-width:64rem;margin:auto;padding:1.5rem 1.25rem 14rem;line-height:1.6}
h1{font-size:2rem;line-height:1.2;margin:0}h2{font-size:1.4rem;margin:2rem 0 .75rem}
p{margin:.75rem 0 1.25rem}nav{display:flex;gap:1.5rem;flex-wrap:wrap;margin:1rem 0 2rem}a{color:var(--ink);text-underline-offset:.25em}
button,input,select{font:inherit;min-height:44px;border:1px solid #79978a;border-radius:.5rem;color:inherit;background:#182320}
button{padding:.6rem 1rem;cursor:pointer}button:hover{background:#23362d}button:disabled{opacity:.55;cursor:default}
input,select{padding:.7rem;width:100%;caret-color:var(--ink)}
label{display:block;font-weight:600;margin:0 0 .4rem}input[type=checkbox]{width:1.4rem;height:1.4rem;min-height:0;flex:none}
.toggle{display:flex;gap:1rem;align-items:center;min-height:52px;font-weight:400;margin:.5rem 0}
fieldset{padding:0;border:0;margin:0}.tools{display:flex;gap:.75rem;flex-wrap:wrap;margin:1rem 0}
small,.note{color:#b5cbbf}#save{background:var(--ink);color:#101615;font-weight:650}
footer{position:fixed;bottom:0;left:0;right:0;background:#101615;border-top:1px solid var(--line);padding:1rem max(1.25rem,calc((100vw - 61.5rem)/2));display:flex;gap:1rem;align-items:center;flex-wrap:wrap;z-index:3}
#status{margin:0;font-size:.9rem;flex:1}#network{scroll-margin-top:6rem}
:focus-visible{outline:3px solid var(--ink);outline-offset:4px;scroll-margin-bottom:14rem}::selection{background:var(--ink);color:#101615}
header{display:flex;gap:1rem;align-items:center;margin-bottom:.5rem}
.eyes{display:flex;gap:.55rem;padding:.8rem 1rem;border-radius:1rem;background:#0b100f}
.eyes i{width:1.35rem;height:2.1rem;border-radius:.7rem;background:var(--ink);animation:blink 5s infinite}
@keyframes blink{0%,94%,100%{transform:scaleY(1)}97%{transform:scaleY(.1)}}
.bar{position:sticky;top:0;z-index:2;background:#101615;padding:.6rem 0;border-bottom:1px solid var(--line);display:flex;gap:.5rem;flex-wrap:wrap;align-items:center}
.bar input{flex:1 1 12rem;width:auto;min-height:40px;padding:.4rem .7rem}
.chip{min-height:36px;padding:.25rem .8rem;border-radius:2rem;font-size:.9rem;font-weight:500}
.chip b{color:var(--ink);margin-left:.3rem}#clock{font-variant-numeric:tabular-nums;font-size:.9rem;color:#b5cbbf;margin-left:auto}
details{background:var(--card);border:1px solid var(--line);border-radius:1rem;margin:1rem 0;padding:0 1.1rem;scroll-margin-top:5rem}
summary{font-weight:650;cursor:pointer;min-height:52px;padding:.8rem 0;font-size:1.1rem}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(17rem,1fr));gap:.4rem 1.5rem;padding-bottom:1rem}
.field{padding:.6rem 0;position:relative}.field[hidden]{display:none}
.field.changed label::after{content:"";display:inline-block;width:.5rem;height:.5rem;border-radius:50%;background:var(--ink);margin-left:.5rem;vertical-align:middle}
.reset{min-height:28px;padding:0 .5rem;font-size:.8rem;border-radius:.4rem;position:absolute;right:0;top:.5rem}
.row{display:flex;gap:.8rem;align-items:center}.row input[type=range]{flex:1;padding:0;border:0;background:none;min-height:36px}
output{min-width:4.5rem;text-align:right;font-variant-numeric:tabular-nums;color:var(--ink);font-weight:600}
.switch{display:flex;justify-content:space-between;align-items:center;gap:1rem;font-weight:600;min-height:48px;margin:0;cursor:pointer}
.switch input{appearance:none;width:3.2rem;height:1.8rem;min-height:0;padding:0;border-radius:1rem;background:#2b3a35;position:relative;flex:none;cursor:pointer;transition:background .15s}
.switch input::before{content:"";position:absolute;width:1.4rem;height:1.4rem;border-radius:50%;background:#eef5f2;top:.15rem;left:.2rem;transition:left .15s}
.switch input:checked{background:var(--ink)}.switch input:checked::before{left:1.6rem;background:#101615}
.swatches{display:flex;gap:.5rem;flex-wrap:wrap;margin-top:.5rem}.swatches button{width:2.4rem;height:2.4rem;min-height:0;padding:0;border-radius:50%;border:3px solid transparent}
.swatches button[aria-pressed=true]{border-color:#eef5f2}.swatches button.follow{background:conic-gradient(#fff,#6bf7d6,#0ff,#ffb063,#ff3ab5,#4ab0ff,#fff)}
.cards{display:grid;grid-template-columns:repeat(auto-fill,minmax(14rem,1fr));gap:1rem}
.card{background:var(--card);border:1px solid var(--line);border-radius:1rem;padding:1rem}.card h3{margin:0 0 .4rem;font-size:.95rem;color:#b5cbbf;font-weight:600}
.card strong{font-size:1.5rem;display:block;font-variant-numeric:tabular-nums}.meter{height:.5rem;border-radius:.3rem;background:#2b3a35;margin:.5rem 0;overflow:hidden}
.meter span{display:block;height:100%;background:var(--ink)}.meter.low span{background:#ff8f7f}
.spark{display:flex;gap:2px;align-items:flex-end;height:2.2rem;margin-top:.4rem}.spark span{flex:1;background:#4f6d61;border-radius:2px 2px 0 0;min-height:2px}
.empty{color:#b5cbbf;padding:1rem 0}
@media(min-width:60rem){body{padding-left:2rem;padding-right:2rem}}
</style>
<main><header><div class="eyes" aria-hidden="true"><i></i><i></i></div><h1 id="title"></h1></header><p id="intro" class="note"></p>
<nav><a id="facesLink" href="/"></a><a id="ntpLink" href="#network"></a></nav>
<div class="bar" id="bar"><input id="search" type="search" autocomplete="off"><span id="chips"></span><span id="clock"></span></div>
<form id="preferences"><fieldset id="fields" disabled aria-busy="true"></fieldset></form>
<p id="noMatch" class="empty" hidden></p>
<details id="quick"><summary id="quickTitle"></summary><p id="quickNote" class="note"></p><div class="grid" id="quickSlots"></div>
<div class="tools"><button id="quickSave" type="button" disabled></button></div><p id="quickStatus" role="status"></p></details>
<h2 id="actionsTitle"></h2><p id="actionNote" class="note"></p>
<div class="tools"><button id="calibrate" disabled></button><button id="test" disabled></button><button id="firmware" disabled></button></div>
<p id="actionStatus" role="status"></p>
<h2 id="deviceTitle"></h2><div id="deviceState" class="cards"></div>
%NETWORK_HTML%
</main>
<footer><button id="save" disabled></button><button id="reload"></button><p id="status" tabindex="-1" role="status" aria-live="polite"></p></footer>
<script>
const token='%TOKEN%'||location.hash.slice(1),it=document.documentElement.lang==='it',el=id=>document.getElementById(id);
const w=it?{
 title:'Impostazioni di OTA bot',intro:'Le stesse impostazioni del display. Salva per mantenerle al riavvio; l’autorotazione resta solo per la sessione. L’accesso web dura 5 minuti, la rete salvata rimane connessa.',
 facesLink:'Libreria facce',ntpLink:'Wi-Fi, ora e meteo',reload:'Ricarica',save:'Salva impostazioni display',loading:'Caricamento…',
 saved:'Impostazioni salvate.',changed:'Modifiche non salvate: ',discard:'Scartare le modifiche non salvate?',
 failed:'Connessione non riuscita. Ricollegati al Wi-Fi di OTA bot; se la sessione è scaduta, riaprila dal display.',
 conflict:'Le impostazioni sono cambiate. Ricarica prima di salvare.',
 storage:'Salvataggio fallito. Le modifiche restano in RAM: riprova Salva impostazioni.',
 invalid:'Valori non validi o faccia esclusa. Ricarica la lista e riprova.',
 actionsTitle:'Azioni del dispositivo',actionNote:'Salva prima le modifiche. Calibra solo da fermo. Il test rispetta audio disattivato e silenzioso notturno.',
 calibrate:'Calibra IMU',test:'Prova audio',firmware:'Aggiorna firmware…',
 firmwareConfirm:'Passare alla modalità firmware? La sincronizzazione NTP verrà interrotta e servirà un file app.bin compatibile.',
 saveFirst:'Salva prima le impostazioni.',calibration:['Non calibrato','Calibrazione in corso…','Calibrazione pronta','Calibrazione non riuscita'],
 calibrationSave:'Calibrazione in RAM: salvataggio non riuscito.',audio:'Audio',
 search:'Cerca un’impostazione',noMatch:'Nessuna impostazione trovata.',reset:'Ripristina',session:'Sessione ',expired:'Sessione scaduta: riaprila dal display.',
 sessionOnly:'Solo sessione, come sul display.',follow:'Come gli occhi',device:'Stato del dispositivo',battery:'Batteria',charging:'in carica',saver:'risparmio',
 left:'rimasti circa ',perHour:'%/ora',firmwareCard:'Firmware',release:'Versione',update:'Disponibile ',today:'Oggi',alerts:'avvisi',active:'min attivi',
 quickTitle:'Tendina rapida',quickNote:'Le otto caselle che scendono dal bordo in alto sugli occhi. Sul display: Impostazioni, DISPLAY, Pannello rapido.',quickSave:'Salva tendina',quickSlot:'Casella ',quickDup:'Ogni scorciatoia una volta sola.',quickSaved:'Tendina salvata.',
 alarm:'Sveglia',off:'spenta',errors:'Errori',none:'Nessuno',boot:'avvio ',last:'Ultime 4 ore',unknown:'n/d'
}:{
 title:'OTA bot settings',intro:'The same settings as the display. Save to keep them after restart; auto-rotation is session-only. Web access lasts 5 minutes; saved Wi-Fi stays connected.',
 facesLink:'Face library',ntpLink:'Wi-Fi, time and weather',reload:'Reload',save:'Save display settings',loading:'Loading…',
 saved:'Settings saved.',changed:'Unsaved changes: ',discard:'Discard unsaved changes?',
 failed:'Connection failed. Rejoin OTA bot Wi-Fi; reopen the session on the display if it expired.',
 conflict:'Settings changed. Reload before saving.',
 storage:'Saving failed. Changes stay in RAM: try Save display settings again.',
 invalid:'Invalid values or an excluded face. Reload the list and try again.',
 actionsTitle:'Device actions',actionNote:'Save changes first. Calibrate only while parked. Sound test respects sound-off and night mute.',
 calibrate:'Calibrate IMU',test:'Test sound',firmware:'Update firmware…',
 firmwareConfirm:'Switch to firmware mode? NTP will stop and you will need a matching app.bin file.',
 saveFirst:'Save settings first.',calibration:['Not calibrated','Calibrating…','Calibration ready','Calibration failed'],
 calibrationSave:'Calibration is in RAM: storage failed.',audio:'Sound',
 search:'Search a setting',noMatch:'No matching setting.',reset:'Reset',session:'Session ',expired:'Session expired: reopen it on the display.',
 sessionOnly:'Session only, as on the display.',follow:'As eyes',device:'Device status',battery:'Battery',charging:'charging',saver:'saver',
 left:'about ',perHour:'%/h',firmwareCard:'Firmware',release:'Release',update:'Available ',today:'Today',alerts:'alerts',active:'active min',
 quickTitle:'Quick panel',quickNote:'The eight tiles pulled down from the top edge over the eyes. On the display: Settings, DISPLAY, Quick panel.',quickSave:'Save quick panel',quickSlot:'Tile ',quickDup:'Each shortcut only once.',quickSaved:'Quick panel saved.',
 alarm:'Alarm',off:'off',errors:'Errors',none:'None',boot:'boot ',last:'Last 4 hours',unknown:'n/a'
};
for(const id of ['title','intro','facesLink','ntpLink','reload','save','actionsTitle','actionNote','calibrate','test','firmware','quickTitle','quickNote','quickSave'])el(id).textContent=w[id];
el('search').placeholder=w.search;el('search').setAttribute('aria-label',w.search);el('noMatch').textContent=w.noMatch;el('deviceTitle').textContent=w.device;
document.title=w.title;
el('facesLink').href='/faces-ui#'+token;
const colors=['#ffffff','#6bf7d6','#00ffff','#ffb063','#ff3ab5','#4ab0ff'];
const wheel=(h,s)=>{const x=h*6/256,i=Math.floor(x),r=255*(x-i),f=255-r,c=[[255,r,0],[f,255,0],[0,255,r],[0,f,255],[r,0,255],[255,0,f]][i];return 'rgb('+c.map(v=>Math.round(255-(255-v)*s/100)).join()+')';};
const custom=k=>{const g=n=>{const i=el('setting-'+k+n);return i?Number(i.value):100;};return wheel(g('_hue'),g('_sat'));};
const palettes={color:'eye',ui_color:'ui',text_color:'text',card_color:'card'};
const percent=['brightness','night_brightness','sound_level'];
const units={eye_sat:'%',ui_sat:'%',text_sat:'%',card_sat:'%',alert_seconds:' s',home_seconds:' s',night_start:':00',night_end:':00',obd_rpm_max:'00 rpm'};
let schema=[],revision='',dirty=false,busy=false,loaded=false,original={};
const pad=n=>String(n).padStart(2,'0');
function controls(value){
 busy=value;el('fields').disabled=value||!loaded;el('fields').setAttribute('aria-busy',String(value));
 el('reload').disabled=value;el('save').disabled=value||!loaded||!dirty;
 for(const id of ['calibrate','test','firmware'])el(id).disabled=value||!loaded||dirty;
}
async function request(path,options={}){
 const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),10000);
 try{return await fetch(path,{...options,headers:{'X-Otabot-Token':token,...(options.method==='POST'?{'Content-Type':'application/x-www-form-urlencoded'}:{}),...options.headers},signal:controller.signal,cache:'no-store'});}
 finally{clearTimeout(timer);}
}
function actions(state){
 el('actionStatus').textContent=(state.calibration===2&&!state.calibration_saved?w.calibrationSave:w.calibration[state.calibration])+' · '+w.audio+': '+state.sound;
}
const value=f=>{const input=el('setting-'+f.key);return f.toggle?(input.checked?1:0):Number(input.value);};
function tint(){
 const eye=schema.find(f=>f.key==='color'),ui=schema.find(f=>f.key==='ui_color');if(!eye)return;
 for(const [k,p] of Object.entries(palettes)){const row=el('setting-'+k)?.closest('.field').querySelector('.swatches');if(row)row.lastElementChild.style.background=custom(p);}
 const c=ui&&value(ui)?colors[value(ui)-1]||custom('ui'):colors[value(eye)]||custom('eye');document.documentElement.style.setProperty('--ink',c||'#a9e4ca');
}
function mark(){
 let count=0;
 for(const f of schema){const box=el('setting-'+f.key).closest('.field'),changed=value(f)!==original[f.key];box.classList.toggle('changed',changed);box.querySelector('.reset').hidden=!changed;count+=changed;}
 for(const chip of el('chips').children){const n=schema.filter(f=>f.section===chip.dataset.section&&value(f)!==original[f.key]).length;chip.querySelector('b').textContent=n?'•'+n:'';}
 tint();if(loaded)el('status').textContent=dirty?w.changed+count:w.saved;
}
function slider(f,input){
 const row=document.createElement('div'),out=document.createElement('output');row.className='row';
 const show=()=>out.textContent=percent.includes(f.key)?Math.round((input.value-f.min)*100/(f.max-f.min))+'%':(f.key.startsWith('night_')&&!f.key.endsWith('brightness')?pad(input.value):input.value)+(units[f.key]||'');
 input.addEventListener('input',show);show();row.append(input,out);return row;
}
function swatches(f,input){
 const row=document.createElement('div');row.className='swatches';
 f.options.forEach((o,index)=>{const b=document.createElement('button');b.type='button';b.title=o.label;b.setAttribute('aria-label',o.label);
  if(f.key!=='color'&&index===0){b.className='follow';b.title=o.label;}else b.style.background=colors[f.key==='color'?index:index-1];
  b.onclick=()=>{input.value=String(index);input.dispatchEvent(new Event('input'));};row.append(b);});
 const sync=()=>[...row.children].forEach((b,i)=>b.setAttribute('aria-pressed',String(String(i)===input.value)));
 input.addEventListener('input',sync);sync();return row;
}
function field(f){
 const box=document.createElement('div'),label=document.createElement('label'),reset=document.createElement('button');
 box.className='field';box.dataset.text=(f.label+' '+f.section+' '+f.key).toLowerCase();label.htmlFor='setting-'+f.key;label.textContent=f.label;
 reset.type='button';reset.className='reset';reset.textContent=w.reset;reset.hidden=true;
 let input=document.createElement(f.options.length?'select':'input');input.id=label.htmlFor;input.name=f.key;
 if(f.options.length){f.options.forEach((o,index)=>{const opt=new Option(o.label,String(index));opt.disabled=!o.enabled;input.add(opt);});input.value=f.value;}
 else if(f.toggle){input.type='checkbox';input.checked=Boolean(f.value);input.setAttribute('role','switch');}
 else{input.type='range';input.min=f.min;input.max=f.max;input.step=1;input.value=f.value;input.required=true;}
 reset.onclick=()=>{if(f.toggle)input.checked=Boolean(original[f.key]);else input.value=String(original[f.key]);input.dispatchEvent(new Event('input'));};
 const part=/^(eye|ui|text|card)_(hue|sat)$/.exec(f.key);
 // Moving a custom color slider selects the custom color; Reset (untrusted event) does not.
 if(part)input.addEventListener('input',e=>{const pick=el('setting-'+(part[1]==='eye'?'color':part[1]+'_color'));if(e.isTrusted&&pick.selectedIndex!==pick.options.length-1){pick.selectedIndex=pick.options.length-1;pick.dispatchEvent(new Event('input'));}});
 input.addEventListener('input',()=>{dirty=schema.some(g=>value(g)!==original[g.key]);controls(false);mark();});
 if(f.toggle){label.className='switch';label.append(input);box.append(label,reset);}
 else if(f.options.length){box.append(label,input,reset);if(palettes[f.key])box.append(swatches(f,input));}
 else box.append(label,slider(f,input),reset);
 if(f.key==='auto_rotate'){const note=document.createElement('small');note.textContent=w.sessionOnly;box.append(note);}
 return box;
}
function render(state){
 const opened=new Set([...el('fields').querySelectorAll('details[open]')].map(d=>d.dataset.section));
 schema=state.fields;revision=state.revision;dirty=!state.saved;el('fields').replaceChildren();el('chips').replaceChildren();
 original={};for(const f of schema)original[f.key]=f.toggle?(f.value?1:0):Number(f.value);
 let section,grid;
 for(const f of schema){
  if(!section||section.dataset.section!==f.section){
   section=document.createElement('details');section.dataset.section=f.section;section.id='section-'+el('chips').children.length;
   section.open=opened.has(f.section)||(!opened.size&&f===schema[0]);
   const title=document.createElement('summary');title.textContent=f.section;grid=document.createElement('div');grid.className='grid';
   section.append(title,grid);el('fields').append(section);
   const chip=document.createElement('button');chip.type='button';chip.className='chip';chip.dataset.section=f.section;chip.append(f.section,document.createElement('b'));
   const target=section;chip.onclick=()=>{target.open=true;target.scrollIntoView({behavior:'smooth'});};el('chips').append(chip);
  }
  grid.append(field(f));
 }
 actions(state);mark();if(dirty)el('status').textContent=w.changed;filter();
}
function filter(){
 const q=el('search').value.trim().toLowerCase();let any=false;
 for(const d of el('fields').querySelectorAll('details')){
  let hits=0;for(const box of d.querySelectorAll('.field')){box.hidden=Boolean(q)&&!box.dataset.text.includes(q);hits+=!box.hidden;}
  d.hidden=hits===0;if(q&&hits)d.open=true;any=any||hits>0;
 }
 el('noMatch').hidden=any||!loaded;
 const first=el('fields').querySelector('details:not([hidden])');if(q&&first)first.scrollIntoView({block:'start'});
}
el('search').addEventListener('input',filter);
const opened=Date.now();
setInterval(()=>{const left=Math.max(0,300-Math.floor((Date.now()-opened)/1000));el('clock').textContent=left?w.session+Math.floor(left/60)+':'+pad(left%60):w.expired;},1000);
async function load(){
 if(busy||(dirty&&!confirm(w.discard)))return;controls(true);el('status').textContent=w.loading;
 try{const response=await request('/settings');if(!response.ok)throw Error();loaded=true;render(await response.json());device();}
 catch{el('status').textContent=w.failed;}finally{controls(false);}
}
el('preferences').onsubmit=event=>{event.preventDefault();save();};
async function save(){
 if(busy||!loaded||!el('preferences').reportValidity())return;controls(true);
 const form=new URLSearchParams();for(const f of schema)form.set(f.key,String(value(f)));
 try{
  const response=await request('/settings',{method:'POST',headers:{'X-Otabot-Settings-Revision':revision},body:form.toString()});
  if(response.status===409){el('status').textContent=w.conflict;return;}
  if(response.status===400){el('status').textContent=w.invalid;return;}
  if(response.status!==200&&response.status!==507)throw Error();
  const next=await response.json();render(next);el('status').textContent=response.ok?w.saved:w.storage;
  if(response.ok&&Boolean(next.fields.find(f=>f.key==='language').value)!==it){location.reload();return;}
  el('status').focus({preventScroll:true});
 }catch{el('status').textContent=w.failed;}finally{controls(false);}
}
for(const id of ['calibrate','test','firmware'])el(id).onclick=async()=>{
 if(busy||dirty){el('status').textContent=w.saveFirst;return;}
 if(id==='firmware'&&!confirm(w.firmwareConfirm))return;controls(true);
 try{
  const response=await request('/settings/action',{method:'POST',body:new URLSearchParams({action:id}).toString()});
  if(!response.ok)throw Error();
  if(id==='firmware'){location.href='/#'+token;return;}actions(await response.json());
  if(id==='calibrate')setTimeout(async()=>{try{const r=await request('/settings');if(r.ok)actions(await r.json());}catch{}},5500);
 }catch{el('status').textContent=w.failed;}finally{controls(false);}
};
function card(title,main,extra){
 const c=document.createElement('div'),h=document.createElement('h3'),s=document.createElement('strong');c.className='card';
 h.textContent=title;s.textContent=main;c.append(h,s);if(extra)c.append(...extra);return c;
}
function text(value){const p=document.createElement('small');p.textContent=value;return p;}
async function device(){
 try{const r=await request('/status');if(!r.ok)return;const s=await r.json();
  const h=m=>m>=0?pad(Math.floor(m/60))+':'+pad(m%60):w.off,cards=[];
  const meter=document.createElement('div');meter.className='meter'+(s.saver?' low':'');const fill=document.createElement('span');fill.style.width=(s.battery||0)+'%';meter.append(fill);
  const state=[s.charging?w.charging:'',s.saver?w.saver:'',s.drainTenthsPerHour?'-'+(s.drainTenthsPerHour/10)+w.perHour+' · '+w.left+h(s.minutesLeft):''].filter(Boolean).join(' · ');
  const spark=document.createElement('div');spark.className='spark';spark.title=w.last;
  for(const v of s.samples){const bar=document.createElement('span');bar.style.height=Math.max(4,Number(v)||0)+'%';spark.append(bar);}
  cards.push(card(w.battery,s.battery===null?w.unknown:s.battery+'%',[meter,text(state||' '),spark]));
  cards.push(card(w.firmwareCard,s.firmware,[text(w.release+' '+s.release+(s.latest?' · '+w.update+s.latest:''))]));
  cards.push(card(w.today,s.notificationsToday+' '+w.alerts,[text(s.activeMinutesToday+' '+w.active+' · '+w.alarm+' '+h(s.alarmMinute))]));
  cards.push(card(w.errors,s.errors.length?String(s.errors.length):w.none,[text(w.boot+s.boot+(s.errors.length?' · '+s.errors.map(e=>e.code+' ('+w.boot+e.boot+', '+e.seconds+'s)').join(', '):''))]));
  el('deviceState').replaceChildren(...cards);
 }catch{}
}
setInterval(()=>{if(loaded&&!busy)device();},30000);
let quickSaved=[];
const quickValues=()=>[...el('quickSlots').querySelectorAll('select')].map(s=>Number(s.value));
function quickCheck(){
 const v=quickValues(),dup=new Set(v).size!==v.length,changed=v.some((x,i)=>x!==quickSaved[i]);
 el('quickSave').disabled=dup||!changed;el('quickStatus').textContent=dup?w.quickDup:'';
 el('quickSlots').querySelectorAll('.field').forEach((b,i)=>b.classList.toggle('changed',v[i]!==quickSaved[i]));
}
function quickRender(q){
 quickSaved=q.slots;el('quickSlots').replaceChildren();
 q.slots.forEach((slot,i)=>{const box=document.createElement('div'),label=document.createElement('label'),sel=document.createElement('select');
  box.className='field';label.htmlFor=sel.id='quick-'+i;label.textContent=w.quickSlot+(i+1);
  q.items.forEach((name,index)=>sel.add(new Option(name,String(index))));sel.value=String(slot);sel.oninput=quickCheck;box.append(label,sel);el('quickSlots').append(box);});
 quickCheck();
}
async function quickLoad(){try{const r=await request('/quick');if(r.ok)quickRender(await r.json());}catch{}}
el('quickSave').onclick=async()=>{
 const form=new URLSearchParams();quickValues().forEach((v,i)=>form.set('s'+i,String(v)));el('quickSave').disabled=true;
 try{const r=await request('/quick',{method:'POST',body:form.toString()});if(r.status!==200&&r.status!==507)throw Error();quickRender(await r.json());el('quickStatus').textContent=r.ok?w.quickSaved:w.storage;}
 catch{el('quickStatus').textContent=w.failed;quickCheck();}
};
el('save').onclick=save;el('reload').onclick=load;
window.addEventListener('beforeunload',event=>{if(dirty||netDirty){event.preventDefault();event.returnValue='';}});
if(/^[a-f0-9]{32}$/.test(token)){load();quickLoad();}
%NETWORK_SCRIPT%
</script></html>)HTML";
