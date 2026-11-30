#pragma once
#include <Arduino.h>

// Painel web local gravado na flash (PROGMEM).
static const char UI_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Decibel Monitor</title>
<style>
:root{--bg:#0b1220;--card:#121c31;--line:#22304d;--txt:#e8eefc;--mut:#8fa3c7;--ok:#35d07f;--warn:#f5c542;--bad:#ff6b5e;--accent:#4f8cff}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:radial-gradient(900px 500px at 20% -10%,#17305c 0,#0b1220 60%);color:var(--txt);min-height:100vh}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:18px 22px;max-width:1000px;margin:0 auto}
h1{font-size:20px;margin:0;letter-spacing:.5px}
h2{font-size:15px;margin:0 0 14px;color:var(--mut);font-weight:600;text-transform:uppercase;letter-spacing:.8px}
main{max-width:1000px;margin:0 auto;padding:0 22px 28px}
.pill{font-size:12px;padding:5px 10px;border-radius:999px;border:1px solid var(--line);color:var(--mut)}
.pill.ok{color:var(--ok);border-color:#1f6b47}
.pill.bad{color:var(--bad);border-color:#6b2a24}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin-bottom:14px}
.card{background:linear-gradient(180deg,#15213a,#101a2e);border:1px solid var(--line);border-radius:14px;padding:16px}
.card span{display:block;font-size:11px;color:var(--mut);text-transform:uppercase;letter-spacing:.7px}
.card strong{display:block;font-size:18px;margin:8px 0 4px;font-weight:650}
.card small{color:var(--mut);font-size:12px}
.big strong{font-size:42px;line-height:1;color:#fff}
.tag{display:inline-block!important;font-size:11px;padding:3px 8px;border-radius:999px;margin-top:6px;background:#1b2944;color:var(--mut);letter-spacing:.5px}
.tag.ok{background:#123b28;color:var(--ok)}
.tag.warn{background:#3b3212;color:var(--warn)}
.tag.danger{background:#3d2114;color:#ff9b54}
.tag.critical{background:#401a17;color:var(--bad)}
section.card{margin-bottom:14px}
form{display:grid;gap:12px}
label{display:grid;gap:6px;font-size:12px;color:var(--mut)}
input{width:100%;background:#0c1526;border:1px solid var(--line);border-radius:10px;padding:10px 12px;color:var(--txt);font-size:14px;outline:none}
input:focus{border-color:var(--accent)}
.row{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}
button{cursor:pointer;border:1px solid var(--line);background:#16233d;color:var(--txt);padding:10px 14px;border-radius:10px;font-size:13px;font-weight:600}
button:hover{border-color:var(--accent)}
button.primary{background:var(--accent);border-color:var(--accent);color:#071022}
button.danger{color:var(--bad);border-color:#5b2a26}
.actions{display:flex;flex-wrap:wrap;gap:10px;margin-top:14px}
#toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%) translateY(20px);opacity:0;background:#0e1a2e;border:1px solid var(--line);padding:10px 16px;border-radius:10px;font-size:13px;transition:.2s;pointer-events:none}
#toast.show{opacity:1;transform:translateX(-50%) translateY(0)}
@media(max-width:760px){.grid{grid-template-columns:1fr 1fr}.row{grid-template-columns:1fr}}
@media(max-width:460px){.grid{grid-template-columns:1fr}}
</style>
</head>
<body>
<header><h1>Decibel Monitor</h1><span id="wifi" class="pill">--</span></header>
<main>
<div class="grid">
  <div class="card big"><span>Nivel atual</span><strong><span id="db">--</span><small style="font-size:16px"> dB</small></strong><span id="classif" class="tag">--</span></div>
  <div class="card"><span>Rede</span><strong id="ssid">--</strong><small id="netinfo">--</small></div>
  <div class="card"><span>Local</span><strong id="localName">--</strong><small>envio a cada <span id="periodLabel">--</span> s</small></div>
  <div class="card"><span>Ultimo envio</span><strong id="last">--</strong><small id="next">--</small></div>
</div>
<section class="card">
  <h2>Configuracao</h2>
  <form id="form">
    <label>URL do site (vazio = nao envia)<input id="site" placeholder="https://seu-site.com" autocomplete="off"></label>
    <label>Nome do local<input id="localInput" maxlength="39" autocomplete="off"></label>
    <div class="row">
      <label>Offset de calibracao (dB)<input id="offset" type="number" step="0.1"></label>
      <label>Periodo de envio (s)<input id="periodInput" type="number" min="60" max="3600"></label>
      <label>Brilho dos LEDs (0-255)<input id="bright" type="number" min="0" max="255"></label>
    </div>
    <div><button class="primary" type="submit">Salvar configuracoes</button></div>
  </form>
  <div class="actions">
    <button type="button" id="btnUpload">Enviar agora</button>
    <button type="button" id="btnWifi" class="danger">Trocar Wi-Fi</button>
    <button type="button" id="btnRestart" class="danger">Reiniciar</button>
  </div>
</section>
<p style="color:#8fa3c7;font-size:12px">API: <code>/api/state</code> - POST <code>/api/config</code>, <code>/api/upload</code>, <code>/api/wifi/reset</code>, <code>/api/restart</code></p>
</main>
<div id="toast"></div>
<script>
const $=id=>document.getElementById(id);
let formFilled=false;
function mmss(s){s=Math.max(0,s|0);return String(Math.floor(s/60)).padStart(2,'0')+':'+String(s%60).padStart(2,'0');}
function toast(msg){const t=$('toast');t.textContent=msg;t.classList.add('show');clearTimeout(t._h);t._h=setTimeout(()=>t.classList.remove('show'),2600);}
async function api(path,body){const opt={method:body?'POST':'GET'};if(body){opt.headers={'Content-Type':'application/json'};opt.body=JSON.stringify(body);}const r=await fetch(path,opt);if(!r.ok)throw new Error(await r.text());return r.json();}
function classOf(c){if(c==='SEGURO')return'ok';if(c==='ATENCAO')return'warn';if(c==='PERIGOSO')return'danger';return'critical';}
function fillForm(s){$('site').value=s.site||'';$('localInput').value=s.local||'';$('offset').value=Number(s.offset).toFixed(1);$('periodInput').value=s.period;$('bright').value=s.brightness;}
async function load(){
  try{
    const s=await api('/api/state');
    $('db').textContent=Number(s.db).toFixed(1);
    const c=$('classif');c.textContent=s.classificacao;c.className='tag '+classOf(s.classificacao);
    $('wifi').textContent=s.wifi?'online':'offline';$('wifi').className='pill '+(s.wifi?'ok':'bad');
    $('ssid').textContent=s.wifi?(s.ssid||'-'):'sem rede';
    $('netinfo').textContent=s.wifi?(s.ip+' - '+s.rssi+' dBm'):'segure BOOT por 3s';
    $('localName').textContent=s.local;
    $('periodLabel').textContent=s.period;
    $('last').textContent=s.last_upload_msg||'aguardando';
    $('next').textContent='proximo em '+mmss(s.seconds_to_upload);
    if(!formFilled&&document.activeElement.tagName!=='INPUT'){fillForm(s);formFilled=true;}
  }catch(e){$('wifi').textContent='sem conexao';$('wifi').className='pill bad';}
}
$('form').addEventListener('submit',async e=>{
  e.preventDefault();
  try{
    const s=await api('/api/config',{site:$('site').value.trim(),local:$('localInput').value.trim(),offset:parseFloat($('offset').value),period:parseInt($('periodInput').value),brightness:parseInt($('bright').value)});
    fillForm(s);formFilled=true;toast('Configuracoes salvas');
  }catch(e){toast('Erro: '+e.message);}
});
$('btnUpload').addEventListener('click',async()=>{try{await api('/api/upload',{});toast('Envio solicitado');await load();}catch(e){toast('Erro: '+e.message);}});
$('btnWifi').addEventListener('click',async()=>{if(!confirm('Apagar a rede salva e reiniciar no modo de configuracao Wi-Fi?'))return;try{await api('/api/wifi/reset',{});toast('Reiniciando no modo Wi-Fi...')}catch(e){toast('Erro: '+e.message);}});
$('btnRestart').addEventListener('click',async()=>{if(!confirm('Reiniciar o dispositivo?'))return;try{await api('/api/restart',{});toast('Reiniciando...')}catch(e){toast('Erro: '+e.message);}});
load();setInterval(load,2000);
</script>
</body>
</html>
)rawliteral";
