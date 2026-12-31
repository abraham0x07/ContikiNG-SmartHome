const $=id=>document.getElementById(id);
let toastTimer;
function toast(message){$('toast').textContent=message;$('toast').classList.add('show');clearTimeout(toastTimer);toastTimer=setTimeout(()=>$('toast').classList.remove('show'),3200)}
async function api(path,options={}){const r=await fetch(path,{...options,headers:{'Content-Type':'application/json',...(options.headers||{})}});const d=await r.json();if(!r.ok||!d.ok)throw new Error(d.error||`HTTP ${r.status}`);return d.data}
async function getTemperature(){try{const d=await api('/api/temperature');$('temperature').innerHTML=`${Number(d.temperature).toFixed(1)}<small> °C</small>`;$('temperature-note').textContent='Updated just now'}catch(e){toast(e.message)}}
async function getDevice(device){try{const d=await api(`/api/${device}`);renderState(device,d);toast(`${device} status received`)}catch(e){toast(e.message)}}
function renderState(device,d){if(device==='lamp')$('lamp-state').textContent=d.state??'Unknown';if(device==='door')$('door-state').textContent=d.state??'Unknown';if(device==='fan'){const n=Number(d.rpm??0);$('fan-value').textContent=n;$('fan-slider').value=n}if(device==='pir')$('pir-state').textContent=d.motion?'MOTION':'Clear'}
async function putDevice(device,payload){try{const d=await api(`/api/${device}`,{method:'PUT',body:JSON.stringify(payload)});renderState(device,d);toast(`${device} updated and confirmed`)}catch(e){toast(`Not confirmed: ${e.message}`)}}
function addEvent(e){const list=$('history');if(list.querySelector('.empty'))list.innerHTML='';const li=document.createElement('li');const t=document.createElement('time');t.textContent=new Date(Number(e.timestamp)*1000).toLocaleTimeString();li.append(t,document.createTextNode(`${e.device.toUpperCase()} · ${e.message}`));list.prepend(li);$('alert').textContent=`Security alert: ${e.message}`;$('alert').classList.remove('hidden')}
async function loadHistory(){try{const r=await fetch('/api/events');const d=await r.json();if(d.ok)d.events.slice().reverse().forEach(addEvent)}catch(e){}}
const stream=new EventSource('/api/stream');stream.addEventListener('security',e=>addEvent(JSON.parse(e.data)));stream.onerror=()=>{};
loadHistory();
