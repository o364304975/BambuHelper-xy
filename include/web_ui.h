#pragma once
#include <Arduino.h>

// ============================ 共享样式 ============================
static const char WEB_CSS[] PROGMEM = R"CSS(:root{--bg:#0b0f14;--card:#151c26;--card2:#1c2532;--line:#26303f;--text:#e8eef6;--muted:#8a97a8;--accent:#00c853}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font-family:-apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Hiragino Sans GB","Microsoft YaHei",sans-serif;font-size:14px;line-height:1.5}
.wrap{max-width:860px;margin:0 auto;padding:0 14px 36px}
header{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px;padding:16px 0 12px}
.brand{display:flex;align-items:center;gap:10px}
.logo{width:40px;height:40px;border-radius:10px;background:linear-gradient(135deg,var(--accent),#69f0ae);color:#06140c;font-weight:800;display:flex;align-items:center;justify-content:center;font-size:15px;letter-spacing:.5px;flex:0 0 auto}
h1{font-size:17px;margin:0;font-weight:700}
.brand small{color:var(--muted);font-size:12px}
.pills{display:flex;gap:8px;flex-wrap:wrap;max-width:100%}
.pill{padding:4px 10px;border-radius:999px;font-size:12px;background:var(--card2);border:1px solid var(--line);color:var(--muted);white-space:nowrap;max-width:100%;overflow:hidden;text-overflow:ellipsis}
.pill.ok{color:#69f0ae;border-color:#1b5e3a;background:#10251a}
.pill.warn{color:#ffd54f;border-color:#5d4a12;background:#2a2110}
.pill.bad{color:#ff8a80;border-color:#6b2420;background:#2c1413}
nav.tabs{display:flex;gap:8px;margin:6px 0 14px;overflow:auto}
.tab{flex:0 0 auto;padding:9px 16px;border-radius:10px;border:1px solid var(--line);background:#131a23;color:#a9b6c6;font-size:14px;cursor:pointer;text-decoration:none;white-space:nowrap}
.tab.active{background:var(--accent);border-color:var(--accent);color:#06140c;font-weight:700}
.card{background:var(--card);border:1px solid #222c3a;border-radius:14px;padding:14px;margin-bottom:12px}
.cardTitle{font-weight:700;font-size:15px;margin-bottom:10px;display:flex;align-items:baseline;justify-content:space-between;gap:8px;flex-wrap:wrap}
.cardTitle small{font-weight:400;color:var(--muted);font-size:12px}
.hero{padding:16px}
.row{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.badge{padding:4px 12px;border-radius:999px;font-weight:700;font-size:13px;color:#0b0f14;background:#8a97a8;flex:0 0 auto}
.file{color:#c7d2e0;font-size:13px;flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.progress{height:14px;border-radius:999px;background:var(--card2);overflow:hidden;margin:14px 0 8px}
.bar{height:100%;width:0;border-radius:999px;background:linear-gradient(90deg,var(--accent),#69f0ae);transition:width .3s}
.progressMeta{display:flex;justify-content:space-between;gap:8px;color:var(--muted);font-size:13px;flex-wrap:wrap}
.progressMeta b{color:var(--text);font-size:16px}
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:10px;margin-bottom:12px}
.metric{padding:12px;margin:0}
.metric .label{color:var(--muted);font-size:12px;margin-bottom:4px}
.metric .val{font-size:20px;font-weight:700;color:var(--text)}
.metric .val small{font-size:12px;font-weight:400;color:var(--muted);margin-left:4px}
.alert{border:1px solid #6b2420;background:#2c1413;color:#ff8a80;border-radius:12px;padding:12px 14px;margin-bottom:12px;font-size:13px}
.alert a{color:#ffb4ab}
.hidden{display:none!important}
.amsRow{display:flex;align-items:center;gap:10px;padding:8px 0;border-top:1px solid #1e2836}
.amsRow:first-child{border-top:0}
.swatch{width:30px;height:30px;border-radius:8px;border:1px solid #334052;flex:0 0 auto}
.amsType{font-weight:700;width:96px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;flex:0 0 auto}
.amsBarWrap{flex:1;height:8px;border-radius:999px;background:var(--card2);overflow:hidden}
.amsBar{height:100%;background:var(--accent);border-radius:999px}
.amsPct{width:48px;text-align:right;color:#c7d2e0;flex:0 0 auto}
.amsUnit{margin:10px 0 2px;font-size:12px;color:#8a97a8;font-weight:700;letter-spacing:.5px}
.amsUnit:first-child{margin-top:2px}
.muted{color:var(--muted)}
.kv{display:grid;grid-template-columns:110px 1fr;row-gap:8px;font-size:13px}
.kv div:nth-child(odd){color:var(--muted)}
.kv div{word-break:break-all}
label{display:block;color:#a9b6c6;font-size:13px;margin:10px 0 5px}
input[type=text],input[type=password],input[type=number],select,textarea{width:100%;background:#0f151d;border:1px solid var(--line);border-radius:10px;color:var(--text);padding:10px 12px;font-size:14px;outline:none;font-family:inherit}
textarea{min-height:74px;resize:vertical;font-family:Consolas,Menlo,monospace;font-size:12px;line-height:1.45;word-break:break-all}
input:focus,select:focus,textarea:focus{border-color:var(--accent)}
input[type=range]{width:100%;accent-color:var(--accent)}
input[type=checkbox]{width:18px;height:18px;accent-color:var(--accent)}
input[type=file]{color:var(--muted);font-size:13px;max-width:100%}
label.check{display:flex;align-items:center;gap:8px;color:#c7d2e0;margin-top:14px;cursor:pointer}
.subBox{margin-top:8px;padding:2px 12px 10px;border:1px solid var(--line);border-radius:12px;background:#101720}
.btn{display:inline-block;padding:9px 14px;border-radius:10px;border:1px solid #2c394b;background:#1b2532;color:var(--text);font-size:14px;cursor:pointer;text-decoration:none;font-family:inherit;line-height:1.3}
.btn:hover{border-color:#3d4d63}
.btn:disabled{opacity:.45;cursor:not-allowed}
.btn.primary{background:var(--accent);border-color:var(--accent);color:#06140c;font-weight:700}
.btn.danger{border-color:#6b2420;color:#ff8a80;background:#2c1413}
.btn.big{width:100%;padding:12px;font-size:15px;margin-bottom:12px;text-align:center}
.btn.sm{padding:6px 10px;font-size:12px}
.btns{display:flex;gap:10px;flex-wrap:wrap}
.seg{display:flex;border:1px solid #2c394b;border-radius:10px;overflow:hidden}
.seg button{background:#131a23;border:0;border-right:1px solid #2c394b;color:#a9b6c6;padding:8px 12px;font-size:13px;cursor:pointer;font-family:inherit}
.seg button:last-child{border-right:0}
.seg button.active{background:var(--accent);color:#06140c;font-weight:700}
.seg button:disabled{opacity:.45;cursor:not-allowed}
.msg{font-size:13px;min-height:20px;margin-top:8px;color:var(--muted);word-break:break-word}
.msg.ok{color:#69f0ae}
.msg.bad{color:#ff8a80}
.hint{color:var(--muted);font-size:12px;margin:8px 0 0}
.hint b{color:#c7d2e0}
.controlRow{margin-top:14px}
.controlRow .label{color:var(--muted);font-size:13px;display:block;margin-bottom:6px}
.slots{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.slotCard{background:var(--card);border:1px solid #222c3a;border-radius:14px;padding:12px;cursor:pointer;transition:border-color .2s}
.slotCard.active{border-color:var(--accent);box-shadow:0 0 0 1px var(--accent) inset}
.slotTop{display:flex;align-items:center;gap:6px;margin-bottom:6px}
.slotName{font-weight:700;flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.slotCard .sn{font-size:12px;color:var(--muted);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.tag{display:inline-block;padding:1px 8px;border-radius:6px;font-size:11px;border:1px solid var(--line);background:var(--card2);color:var(--muted);flex:0 0 auto;white-space:nowrap}
.tag.ok{color:#69f0ae;border-color:#1b5e3a}
.tag.bad{color:#ff8a80;border-color:#6b2420}
.miniBar{height:6px;border-radius:999px;background:var(--card2);overflow:hidden;margin-top:8px}
.miniBar i{display:block;height:100%;background:var(--accent);width:0}
.slotCard .st{margin-top:6px;display:flex;justify-content:space-between;font-size:12px;gap:8px}
.slotCard .st span:first-child{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;min-width:0}
.slotCard .st span:last-child{flex:0 0 auto}
.empty{color:var(--muted);text-align:center;padding:30px 10px}
.methodBar{display:flex;gap:8px;margin-bottom:8px;flex-wrap:wrap}
.methodBar button{padding:8px 18px;border-radius:10px;border:1px solid #2c394b;background:#131a23;color:#a9b6c6;font-size:14px;cursor:pointer;font-family:inherit}
.methodBar button.on{background:var(--accent);border-color:var(--accent);color:#06140c;font-weight:700}
.two{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.chk{display:flex;flex-wrap:wrap;gap:8px 18px;margin-top:4px}
.chk label{display:flex;align-items:center;gap:6px;margin:0;color:#c7d2e0;font-size:13px;cursor:pointer}
@media(max-width:560px){.slots{grid-template-columns:1fr}.two{grid-template-columns:1fr}.wrap{padding:0 12px 30px}}
footer{color:#5b6675;font-size:12px;text-align:center;padding:14px 0}
)CSS";

// ============================ 共享脚本 ============================
static const char WEB_JS[] PROGMEM = R"JS(var THEMES = ['#00c853', '#2979ff', '#ff6d00', '#aa00ff'];
var $ = function (id) { return document.getElementById(id); };
var themeInited = false;

function pad(n) { n = Number(n).toString(16).toUpperCase(); while (n.length < 8) n = '0' + n; return '0x' + n; }
function trim(v) { return String(v == null ? '' : v).replace(/^\s+|\s+$/g, ''); }
function esc(s) {
  return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
    if (c === '&') return '&amp;'; if (c === '<') return '&lt;'; if (c === '>') return '&gt;';
    if (c === '"') return '&quot;'; return '&#39;';
  });
}

function api(path, body) {
  var opt = body !== undefined
    ? { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) }
    : { method: 'GET', cache: 'no-store' };
  return fetch(path, opt).then(function (r) {
    return r.text().then(function (t) {
      var d = null;
      try { d = t ? JSON.parse(t) : null; } catch (e) { d = null; }
      if (!r.ok || d === null) {
        throw new Error((d && d.error) ? d.error : ('请求失败 HTTP ' + r.status));
      }
      return d;
    });
  });
}

function applyTheme(idx) {
  var c = THEMES[Number(idx) % THEMES.length] || THEMES[0];
  document.documentElement.style.setProperty('--accent', c);
}

function setPill(el, text, cls) {
  if (!el) return;
  el.textContent = text;
  el.className = 'pill ' + cls;
}

function fmtRemain(min) {
  if (min === null || min === undefined || min < 0) return '--';
  if (min < 60) return min + ' 分钟';
  return Math.floor(min / 60) + ' 小时 ' + (min % 60) + ' 分';
}

function fmtUptime(sec) {
  sec = Math.floor(sec || 0);
  var d = Math.floor(sec / 86400);
  var h = Math.floor((sec % 86400) / 3600);
  var m = Math.floor((sec % 3600) / 60);
  var s = sec % 60;
  if (d > 0) return d + ' 天 ' + h + ' 小时 ' + m + ' 分';
  if (h > 0) return h + ' 小时 ' + m + ' 分';
  if (m > 0) return m + ' 分 ' + s + ' 秒';
  return s + ' 秒';
}

function stateColor(st) {
  var map = { RUNNING: '#00c853', PAUSE: '#ffb300', FINISH: '#00c853', FAILED: '#f44336',
    IDLE: '#8a97a8', OFFLINE: '#8a97a8', PREPARE: '#29b6f6', SLICING: '#29b6f6' };
  return map[st] || '#8a97a8';
}

function isJobState(st) {
  return st === 'RUNNING' || st === 'PAUSE' || st === 'PREPARE' || st === 'SLICING' || st === 'FINISH';
}

function updateHeader(d) {
  var w = d.wifi || {};
  if (w.connected) setPill($('pillWifi'), 'WiFi 已连接 · ' + w.ip, 'ok');
  else if (w.ap) setPill($('pillWifi'), '配网热点 · ' + w.apSsid, 'warn');
  else setPill($('pillWifi'), 'WiFi 未连接', 'bad');

  var ps = d.printers || [];
  var bound = 0, online = 0;
  for (var i = 0; i < ps.length; i++) {
    if (ps[i].bound) {
      bound++;
      if (ps[i].connected && ps[i].hasReport) online++;
    }
  }
  var pp = $('pillPrinter');
  if (bound === 0) setPill(pp, '未绑定打印机', 'warn');
  else if (online === bound) setPill(pp, '打印机 ' + online + '/' + bound + ' 在线', 'ok');
  else if (online > 0) setPill(pp, '打印机 ' + online + '/' + bound + ' 在线', 'warn');
  else setPill(pp, '打印机未连接', 'bad');

  var fw = $('fwver');
  if (fw && d.fw) fw.textContent = '固件 v' + d.fw;
  if (!themeInited && d.config && d.config.theme !== undefined) {
    applyTheme(d.config.theme);
    themeInited = true;
  }
}

function pollBack(onBack, onTimeout, maxTries) {
  var retry = 0, limit = maxTries || 45, done = false;
  var timer = setInterval(function () {
    if (done) return;
    retry++;
    fetch('/api/status', { cache: 'no-store' }).then(function (r) {
      if (r.ok && !done) { done = true; clearInterval(timer); if (onBack) onBack(); }
    }).catch(function () {});
    if (retry > limit && !done) { done = true; clearInterval(timer); if (onTimeout) onTimeout(); }
  }, 2000);
}
)JS";

// ============================ 页面 0：首次配网（配网热点 192.168.4.1 自动弹出） ============================
static const char PAGE_SETUP[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 首次配网</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 首次配网</h1><small>为设备连接家里的 2.4GHz WiFi</small></div>
  </div>
</header>

<main>
<div class="card">
  <div class="cardTitle">第 1 步 · 连接设备热点</div>
  <div class="kv">
    <div>热点名称</div><div id="apSsid">BambuHelper-CN-XXXX</div>
    <div>热点密码</div><div>12345678</div>
  </div>
  <p class="hint">手机 / 电脑连接以上 WiFi 热点后，通常会自动弹出本页面；若没有弹出，请用浏览器访问 <b>192.168.4.1</b>。</p>
</div>

<div class="card">
  <div class="cardTitle">第 2 步 · 选择要连接的 WiFi <small>仅支持 2.4GHz</small></div>
  <label>WiFi 名称（SSID）</label>
  <div class="row">
    <input type="text" id="suSsid" maxlength="32" placeholder="选择或手动输入 WiFi 名称" style="flex:1;min-width:150px" autocomplete="off">
    <button class="btn" type="button" id="btnScan" onclick="scanWifi()">扫描附近 WiFi</button>
  </div>
  <select id="scanList" class="hidden" style="margin-top:8px" onchange="pickSsid(this)"></select>
  <label>WiFi 密码</label>
  <input type="password" id="suPass" maxlength="64" placeholder="路由器 WiFi 密码（开放网络可留空）" autocomplete="off">
  <p class="hint">请确认路由器为 2.4GHz 频段（名称不带 5G 后缀）；连接失败时设备会保持配网热点并每 5 秒自动重连（无需重启），热点密码 12345678。</p>
</div>

<button class="btn primary big" id="btnSave" onclick="saveWifi()">保存并连接 WiFi</button>
<div id="suMsg" class="msg" style="margin:-4px 0 12px"></div>

<div class="card" id="doneCard" style="display:none">
  <div class="cardTitle">正在连接 WiFi</div>
  <div class="hint" style="margin-top:0">
    1. 设备正在重启并连接刚才选择的 WiFi，配网热点会自动关闭（请稍候约 10~20 秒）。<br>
    2. 把手机 / 电脑切回同一个家里的 WiFi，设备屏幕会显示它获得的新 IP 地址（也可尝试访问 <b>http://bambuhelper.local</b>）。<br>
    3. 用浏览器打开屏幕上的地址，进入「打印机绑定」页面添加打印机即可。<br>
    4. 若一直连不上：设备会保持 / 自动重新开启配网热点 <b id="apSsid2">BambuHelper-CN-XXXX</b>（密码 12345678），并在后台每 5 秒自动重连路由器；重新连接热点并刷新本页即可修改 WiFi，或快速点击设备按钮 8 次重新进入配网模式。
  </div>
</div>
</main>

<footer>BambuHelper 中文版 · 首次配网 · 所有配置仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var origSsid = '';

function pickSsid(sel) {
  if (sel.value) { $('suSsid').value = sel.value; sel.classList.add('hidden'); }
}

function scanWifi() {
  var btn = $('btnScan');
  var msg = $('suMsg');
  btn.disabled = true;
  btn.textContent = '扫描中...';
  api('/api/scan').then(function (list) {
    var sel = $('scanList');
    sel.innerHTML = '';
    if (!list || !list.length) {
      msg.textContent = '未扫描到附近 WiFi，请确认路由器已开启并可直接手动输入名称';
      msg.className = 'msg bad';
    } else {
      var o0 = document.createElement('option');
      o0.value = '';
      o0.textContent = '请选择扫描到的 WiFi（共 ' + list.length + ' 个）';
      sel.appendChild(o0);
      list.forEach(function (n) {
        var o = document.createElement('option');
        o.value = n.ssid;
        o.textContent = n.ssid + '（' + n.rssi + ' dBm' + (n.sec ? '，已加密' : '，开放') + '）';
        sel.appendChild(o);
      });
      sel.classList.remove('hidden');
    }
    btn.disabled = false;
    btn.textContent = '扫描附近 WiFi';
  }).catch(function (e) {
    btn.disabled = false;
    btn.textContent = '扫描附近 WiFi';
    msg.textContent = '扫描失败：' + e.message;
    msg.className = 'msg bad';
  });
}

function saveWifi() {
  var msg = $('suMsg');
  var ssid = trim($('suSsid').value);
  var pass = $('suPass').value || '';
  if (!ssid) {
    msg.textContent = '请先选择或输入 WiFi 名称';
    msg.className = 'msg bad';
    return;
  }
  var body = { wifiSsid: ssid, useStatic: false, staticIp: '', gateway: '', subnet: '', dns: '' };
  if (pass || ssid !== origSsid) body.wifiPass = pass;
  var btn = $('btnSave');
  btn.disabled = true;
  msg.textContent = '正在保存并连接 WiFi...';
  msg.className = 'msg';
  api('/api/config', body).then(function () {
    msg.textContent = '已保存！设备正在重启并连接「' + ssid + '」，配网热点将自动关闭。';
    msg.className = 'msg ok';
    btn.textContent = '已保存，等待设备连接...';
    $('doneCard').style.display = '';
  }).catch(function (e) {
    btn.disabled = false;
    msg.textContent = '保存失败：' + e.message;
    msg.className = 'msg bad';
  });
}

api('/api/status').then(function (d) {
  if (d && d.wifi && d.wifi.apSsid) {
    $('apSsid').textContent = d.wifi.apSsid;
    $('apSsid2').textContent = d.wifi.apSsid;
  }
  if (d && d.config && d.config.wifiSsid) {
    origSsid = d.config.wifiSsid;
    $('suSsid').value = origSsid;
  }
}).catch(function () {});
</script>
</body>
</html>
)HTML";

// ============================ 页面 1：实时监控 ============================
static const char PAGE_MONITOR[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · 实时监控</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab active" href="/">实时监控</a>
  <a class="tab" href="/bind">打印机绑定</a>
  <a class="tab" href="/wifi">WiFi 配置</a>
  <a class="tab" href="/display">屏幕显示</a>
  <a class="tab" href="/io">IO 接口</a>
  <a class="tab" href="/ota">固件更新</a>
</nav>

<main>
<section id="emptyBox" class="card empty hidden">
  还没有绑定打印机。<br><br>
  <a class="btn primary" href="/bind">前往「打印机绑定」添加打印机</a>
</section>

<div id="monitorBox" class="hidden">
  <div class="slots" id="slotCards" style="margin-bottom:12px"></div>

  <div class="card hero">
    <div class="row">
      <span id="stBadge" class="badge">等待数据</span>
      <span id="stFile" class="file">--</span>
    </div>
    <div class="progress"><div id="bar" class="bar"></div></div>
    <div class="progressMeta">
      <span><b id="stPct">--%</b></span>
      <span id="stRemain">剩余 --</span>
      <span id="stLayer">层数 --</span>
    </div>
  </div>

  <div id="errBox" class="alert hidden">
    打印机上报错误：<b id="errCode">--</b>。请查看
    <a href="https://wiki.bambulab.com/zh/x1/troubleshooting/hmscode" target="_blank" rel="noopener">Bambu 官方 HMS 错误说明</a>
    或 Bambu Handy 中的错误提示。
  </div>

  <div class="grid">
    <div class="card metric"><div class="label">喷嘴温度</div><div class="val"><span id="vNozzle">--</span><small id="vNozzleT">/ --°C</small></div></div>
    <div class="card metric"><div class="label">热床温度</div><div class="val"><span id="vBed">--</span><small id="vBedT">/ --°C</small></div></div>
    <div class="card metric"><div class="label">腔体温度</div><div class="val"><span id="vChamber">--</span><small>°C</small></div></div>
    <div class="card metric"><div class="label">冷却风扇</div><div class="val"><span id="vFan">--</span><small>%</small></div></div>
  </div>

  <div id="amsWrap" class="card">
    <div class="cardTitle">AMS 耗材 <small id="amsMeta"></small></div>
    <div id="amsList" class="muted">--</div>
  </div>

  <div class="card">
    <div class="cardTitle">打印机信息 <small id="pInfoSub"></small></div>
    <div class="kv">
      <div>绑定方式</div><div id="infoBind">--</div>
      <div>打印机序列号</div><div id="infoSn">--</div>
      <div>连接地址</div><div id="infoAddr">--</div>
      <div>连接状态</div><div id="infoConn">--</div>
      <div>最近上报</div><div id="infoReport">--</div>
    </div>
    <div class="btns" style="margin-top:12px">
      <a class="btn" href="/bind">管理绑定</a>
    </div>
  </div>

  <div class="card">
    <div class="cardTitle">腔体灯控制 <small id="ctlHint"></small></div>
    <div class="btns">
      <button class="btn" id="btnLightOn" onclick="control('light_on')">开灯</button>
      <button class="btn" id="btnLightOff" onclick="control('light_off')">关灯</button>
    </div>
    <div id="ctlMsg" class="msg"></div>
    <p class="hint">控制指令通过当前选中打印机的绑定通道发送（局域网或云端），需要打印机在线。</p>
  </div>
</div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var curSlot = -1;
var lastStatus = null;

function displayedSlot(d) {
  var ps = d.printers || [];
  if (curSlot >= 0 && ps[curSlot] && ps[curSlot].bound) return curSlot;
  for (var i = 0; i < ps.length; i++) if (ps[i].bound) return i;
  return 0;
}

function selectSlot(i) { curSlot = i; if (lastStatus) render(lastStatus); }

function renderCards(ps, sel) {
  var html = '';
  for (var i = 0; i < ps.length; i++) {
    var p = ps[i];
    if (!p.bound) continue;
    var on = p.connected && p.hasReport;
    var stateText = on ? (p.stateText || '在线') : (p.connected ? '等待数据' : '未连接');
    html += '<div class="slotCard' + (i === sel ? ' active' : '') + '" onclick="selectSlot(' + i + ')">'
      + '<div class="slotTop"><span class="slotName">' + esc(p.name || ('打印机 ' + (i + 1))) + '</span>'
      + '<span class="tag">' + esc(p.bindTypeName) + '</span>'
      + '<span class="tag ' + (on ? 'ok' : 'bad') + '">' + esc(stateText) + '</span></div>'
      + '<div class="sn">' + esc(p.serial || '--') + '</div>'
      + '<div class="miniBar"><i style="width:' + (on ? Math.max(0, Math.min(100, p.progress || 0)) : 0) + '%"></i></div>'
      + '<div class="st"><span class="muted">' + (on && p.file ? esc(p.file) : '&nbsp;') + '</span><span>' + (on && isJobState(p.state) ? ((p.progress || 0) + '%') : '') + '</span></div>'
      + '</div>';
  }
  $('slotCards').innerHTML = html;
}

function renderAms(p, has) {
  var list = $('amsList');
  list.innerHTML = '';
  var all = p.trays || [];
  var units = Number(p.amsUnits || 0);
  var slotsCfg = p.amsSlots || [];
  if (!units && all.length) units = 1;
  if (!all.length && !units) {
    $('amsMeta').textContent = '';
    var empty = document.createElement('div');
    empty.className = 'muted';
    empty.textContent = has ? '未检测到 AMS 耗材单元' : (p.connected ? '等待打印机上报...' : '打印机未连接');
    list.appendChild(empty);
    return;
  }
  $('amsMeta').textContent = (units > 1 ? ('共 ' + units + ' 台 AMS · ') : '') +
    '温度 ' + p.amsTemp + '°C · 湿度 ' + p.amsHumidity + '%';

  // 按 AMS 单元分组，槽位号 -> 托盘信息
  var maps = {};
  var maxSlot = {};
  for (var i = 0; i < all.length; i++) {
    var u = Number(all[i].unit || 0);
    var sl = Number(all[i].slot || 0);
    if (!maps[u]) maps[u] = {};
    maps[u][sl] = all[i];
    if (!(u in maxSlot) || sl + 1 > maxSlot[u]) maxSlot[u] = sl + 1;
  }
  var unitCount = Math.max(units, 1);
  for (var u2 = 0; u2 < unitCount; u2++) {
    var map = maps[u2] || {};
    var slotN = Number(slotsCfg[u2] || 0);
    if (!slotN) slotN = maxSlot[u2] || 4;
    if (slotN < 4) slotN = 4;
    if (slotN > 9) slotN = 9;
    if (units > 1) {
      var head = document.createElement('div');
      head.className = 'amsUnit';
      head.textContent = 'AMS ' + (u2 + 1) + ' · ' + slotN + ' 槽' + (Object.keys(map).length ? '' : '（空）');
      list.appendChild(head);
    }
    for (var s = 0; s < slotN; s++) {
      var t = map[s];
      var row = document.createElement('div');
      row.className = 'amsRow';
      var sw = document.createElement('span');
      sw.className = 'swatch';
      var ty = document.createElement('span');
      ty.className = 'amsType';
      var tag = (units > 1 ? ('AMS' + (u2 + 1) + ' 槽') : '槽') + (s + 1);
      var barWrap = document.createElement('div');
      barWrap.className = 'amsBarWrap';
      var bar = document.createElement('div');
      bar.className = 'amsBar';
      var pct = document.createElement('span');
      pct.className = 'amsPct';
      if (!t) {
        sw.style.background = 'transparent';
        sw.style.border = '1px dashed #4a5568';
        ty.className = 'amsType muted';
        ty.textContent = '空 · ' + tag;
        barWrap.className = 'amsBarWrap';
        pct.textContent = '--';
      } else {
        var col = String(t.color || '808080').replace(/[^0-9a-fA-F]/g, '');
        while (col.length < 6) col += '0';
        sw.style.background = '#' + col.substring(0, 6);
        ty.textContent = (t.type || '未知') + ' · ' + tag;
        var remain = Number(t.remain);
        if (isNaN(remain) || remain < 0) remain = 0;
        bar.style.width = Math.min(100, remain) + '%';
        pct.textContent = (t.remain === null || t.remain === undefined || t.remain < 0) ? '未知' : (t.remain + '%');
      }
      barWrap.appendChild(bar);
      row.appendChild(sw); row.appendChild(ty); row.appendChild(barWrap); row.appendChild(pct);
      list.appendChild(row);
    }
  }
}

function setCtrlEnabled(enabled) {
  ['btnLightOn', 'btnLightOff'].forEach(function (id) {
    var el = $(id);
    if (el) el.disabled = !enabled;
  });
}

function render(d) {
  lastStatus = d;
  updateHeader(d);
  var ps = d.printers || [];
  var bound = 0;
  for (var i = 0; i < ps.length; i++) if (ps[i].bound) bound++;
  if (!bound) {
    $('emptyBox').classList.remove('hidden');
    $('monitorBox').classList.add('hidden');
    return;
  }
  $('emptyBox').classList.add('hidden');
  $('monitorBox').classList.remove('hidden');

  var sel = displayedSlot(d);
  var p = ps[sel] || {};
  renderCards(ps, sel);

  var st = p.state || 'OFFLINE';
  var has = !!(p.connected && p.hasReport);
  var badge = $('stBadge');
  if (has) {
    badge.textContent = p.stateText || '未知状态';
    badge.style.background = stateColor(st);
  } else {
    badge.textContent = p.connected ? '等待数据' : '未连接';
    badge.style.background = '#5b6675';
  }

  var fileEl = $('stFile');
  fileEl.style.color = '';
  if (p.error && p.error !== 0) {
    fileEl.textContent = '打印错误 ' + (p.errorHex || pad(p.error));
    fileEl.style.color = '#ff8a80';
  } else {
    fileEl.textContent = p.file || (has ? '暂无打印任务' : '等待打印机上报...');
  }

  $('bar').style.width = (has ? Math.max(0, Math.min(100, p.progress || 0)) : 0) + '%';
  $('stPct').textContent = (has ? (p.progress || 0) : '--') + '%';
  $('stRemain').textContent = '剩余 ' + (has ? fmtRemain(p.remainingMin) : '--');
  $('stLayer').textContent = '层数 ' + (has && p.totalLayers > 0 ? ((p.layerNum || 0) + ' / ' + p.totalLayers) : '--');

  $('vNozzle').textContent = has ? Math.round(p.nozzle) : '--';
  $('vNozzleT').textContent = '/ ' + (has ? Math.round(p.nozzleTarget) : '--') + '°C';
  $('vBed').textContent = has ? Math.round(p.bed) : '--';
  $('vBedT').textContent = '/ ' + (has ? Math.round(p.bedTarget) : '--') + '°C';
  $('vChamber').textContent = has ? Math.round(p.chamber) : '--';
  $('vFan').textContent = has ? (p.fan || 0) : '--';

  var errBox = $('errBox');
  if (p.error && p.error !== 0) {
    errBox.classList.remove('hidden');
    $('errCode').textContent = (p.errorHex || pad(p.error)) + '（十进制 ' + p.error + '）';
  } else {
    errBox.classList.add('hidden');
  }

  renderAms(p, has);

  $('pInfoSub').textContent = '槽位 ' + (sel + 1);
  $('infoBind').textContent = p.bindTypeName || '--';
  $('infoSn').textContent = p.serial || '--';
  $('infoAddr').textContent = (p.bindType === 0) ? (p.ip || '--') : ('云端 ' + (p.region === 'g' ? '国际区' : '中国区'));
  $('infoConn').textContent = p.connected ? (p.hasReport ? '已连接' : '已连接，等待首次上报') : '未连接';
  $('infoReport').textContent = (p.reportAgo !== undefined && p.reportAgo >= 0) ? (p.reportAgo + ' 秒前') : '--';

  var canCtrl = !!(p.connected && p.hasReport);
  setCtrlEnabled(canCtrl);
  $('ctlHint').textContent = canCtrl ? ('当前控制：' + (p.name || ('打印机 ' + (sel + 1))) + ' · ' + (p.stateText || st)) : '打印机未连接，无法发送控制指令';
}

function refresh() {
  api('/api/status').then(render).catch(function () {
    setPill($('pillWifi'), '设备离线，正在重连...', 'bad');
    setPill($('pillPrinter'), '打印机状态未知', 'bad');
  });
}

function actionName(a) {
  var map = { pause: '暂停打印', resume: '继续打印', stop: '停止打印', light_on: '打开腔体灯', light_off: '关闭腔体灯', speed: '调整速度', refresh: '刷新状态' };
  return map[a] || a;
}

function control(action, value) {
  var msg = $('ctlMsg');
  var slot = lastStatus ? displayedSlot(lastStatus) : 0;
  api('/api/control', { slot: slot, action: action, value: value || 0 }).then(function (r) {
    msg.textContent = r.ok ? '指令已发送：' + actionName(action) : ('发送失败：' + (r.error || '未知原因'));
    msg.className = 'msg ' + (r.ok ? 'ok' : 'bad');
    setTimeout(refresh, 500);
  }).catch(function (e) {
    msg.textContent = '发送失败：' + e.message;
    msg.className = 'msg bad';
  });
}

refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)HTML";

// ============================ 页面 2：打印机绑定 ============================
static const char PAGE_BIND[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · 打印机绑定</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab" href="/">实时监控</a>
  <a class="tab active" href="/bind">打印机绑定</a>
  <a class="tab" href="/wifi">WiFi 配置</a>
  <a class="tab" href="/display">屏幕显示</a>
  <a class="tab" href="/io">IO 接口</a>
  <a class="tab" href="/ota">固件更新</a>
</nav>

<main>
<div class="card">
  <div class="cardTitle">已绑定打印机 <small>最多 2 台 · 点击「绑定到此槽位」或「编辑」</small></div>
  <div class="slots" id="bindSlots"><div class="empty">加载中...</div></div>
</div>

<div class="card" id="editorCard">
  <div class="cardTitle" id="editorTitle">绑定打印机</div>
  <input type="hidden" id="edSlot" value="0">
  <label>绑定方式</label>
  <div class="methodBar" id="methodBar">
    <button type="button" data-m="0" onclick="pickMethod(0)">局域网</button>
    <button type="button" data-m="1" onclick="pickMethod(1)">令牌</button>
    <button type="button" data-m="2" onclick="pickMethod(2)">账号</button>
  </div>
  <div id="methodHint" class="hint" style="margin:0 0 10px"></div>

  <label>打印机名称（可选）</label>
  <input type="text" id="fName" maxlength="31" placeholder="例如 客厅 A1 / 1 号机">

  <div id="boxLan">
    <label>局域网打印机</label>
    <div class="row">
      <select id="lanList" style="flex:1;min-width:150px" onchange="pickLan(this)">
        <option value="">点击右侧「扫描局域网」自动发现打印机</option>
      </select>
      <button class="btn" type="button" id="btnLanScan" onclick="scanLan()">扫描局域网</button>
    </div>
    <p class="hint">扫描通过 SSDP（UDP 2021）发现同一网络内的拓竹打印机，选择后自动填入 IP 与序列号，再填写 8 位访问码即可。</p>
    <label>打印机 IP 地址</label>
    <input type="text" id="fIp" maxlength="15" placeholder="例如 192.168.1.50">
    <label>打印机序列号</label>
    <input type="text" id="fSn" maxlength="31" placeholder="例如 01P00A123456789">
    <label>局域网访问码（8 位）</label>
    <input type="text" id="fCode" maxlength="16" placeholder="在打印机屏幕上查看访问码">
    <p class="hint">打印机需开启「仅局域网 / LAN 模式」：在打印机 设置 → 仅局域网（或网络）页面中可查看访问码；部分型号也可在局域网扫描结果中直接看到序列号。</p>
  </div>

  <div id="boxCloud">
    <label>区域</label>
    <select id="fRegion">
      <option value="c">中国区（api.bambulab.cn）</option>
      <option value="g">国际区（api.bambulab.com）</option>
    </select>
  </div>

  <div id="boxToken">
    <label>访问令牌（Access Token）</label>
    <textarea id="fToken" maxlength="767" placeholder="粘贴 Bambu 云端访问令牌（JWT），编辑时留空表示保持已保存的令牌"></textarea>
    <label>云端用户名 UID（可选）</label>
    <input type="text" id="fUid" maxlength="23" placeholder="留空自动从令牌解析，如 u_1234567890">
    <p class="hint">令牌可在已登录 Bambu Studio / Bambu Handy 的配置文件或登录信息中获取，有效期约 3 个月。输入令牌后点击下方「查找账号下的打印机」选择打印机，再点击「保存绑定」。</p>
  </div>

  <div id="boxAccount">
    <label>Bambu 账号（邮箱 / 手机号）</label>
    <input type="text" id="fAccount" maxlength="63" placeholder="例如 name@example.com">
    <label>账号密码</label>
    <input type="password" id="fPassword" maxlength="63" placeholder="编辑时留空表示保持已保存的密码">
    <div class="btns" style="margin-top:12px">
      <button class="btn primary" type="button" id="btnAcctLogin" onclick="acctLoginStep1()">保存</button>
    </div>
    <p class="hint">先填写账号密码并点击「保存」，拓竹云端会向该账号邮箱 / 手机发送验证码。</p>
    <div id="boxCode" class="hidden">
      <label>验证码</label>
      <div class="row">
        <input type="text" id="fVcode" maxlength="8" placeholder="输入收到的验证码" style="flex:1;min-width:140px;letter-spacing:2px">
        <button class="btn primary" type="button" id="btnAcctCode" onclick="acctLoginStep2()">验证码登录</button>
      </div>
      <p class="hint">输入邮箱 / 短信收到的验证码完成登录；登录成功后点击下方「查找账号下的打印机」选择打印机，再点击「保存绑定」。</p>
    </div>
    <div id="acctMsg" class="msg"></div>
  </div>

  <div id="boxSerial">
    <label>打印机序列号（设备 ID）</label>
    <div class="row">
      <input type="text" id="fCldSn" maxlength="31" placeholder="留空则自动选择账号下第一台打印机" style="flex:1;min-width:150px">
      <button class="btn" type="button" id="btnFindDev" onclick="fetchDevices()">查找账号下的打印机</button>
    </div>
    <select id="deviceList" class="hidden" style="margin-top:8px" onchange="pickDevice(this)"></select>
    <div id="uidLine" class="hint"></div>
  </div>

  <div class="btns" style="margin-top:14px">
    <button class="btn primary" id="btnBind" onclick="savePrinter()">保存绑定</button>
    <button class="btn" type="button" onclick="resetEditor()">清空表单</button>
  </div>
  <div id="bindMsg" class="msg"></div>
</div>

<div class="card">
  <div class="cardTitle">绑定方式说明</div>
  <div class="hint" style="margin-top:0">
    · <b>局域网</b>：点击「扫描局域网」自动发现打印机并选择（或手动填写 IP / 序列号），填写 8 位访问码后保存绑定，直连延迟低、不依赖外网。<br>
    · <b>令牌</b>：粘贴 Bambu 云端访问令牌，点击「查找账号下的打印机」，从列表选择后保存绑定，通过云端 MQTT 监控；绑定第 2 台时令牌可留空，直接复用已保存的令牌。<br>
    · <b>账号</b>：填写账号密码并点击「保存」，输入收到的验证码完成登录；登录成功后点击「查找账号下的打印机」，选择后保存绑定。同一账号只需登录一次，绑定第 2 台时无需再输入密码 / 验证码。<br>
    · 最多绑定 2 台；屏幕根据打印状态自动显示：2 台都在打印时上下分屏，仅 1 台在打印时显示该台信息与 AMS，都没有打印任务时显示日期和时间。亮度、夜间模式、时间格式、提示灯光等在「屏幕显示」页面设置。
  </div>
</div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var lastStatus = null;
var method = 0;
var acctLogin = { ok: false, token: '', uid: '', account: '', region: 'c' };
var tokFind = { uid: '' };
var lanFound = [];

function setMsg(text, ok) {
  var msg = $('bindMsg');
  msg.textContent = text || '';
  msg.className = 'msg ' + (ok ? 'ok' : 'bad');
}

function setAcctMsg(text, ok) {
  var el = $('acctMsg');
  el.textContent = text || '';
  el.className = 'msg ' + (ok ? 'ok' : 'bad');
}

function savedCloud(type) {
  var ps = (lastStatus && lastStatus.printers) || [];
  for (var i = 0; i < ps.length; i++) {
    var p = ps[i];
    if (!p.bound || !p.hasToken) continue;
    if (type === 1 && (p.bindType === 1 || p.bindType === 2)) return p;
    if (type === 2 && p.bindType === 2 && p.account) return p;
  }
  // 设备独立保存的云端登录凭据（解绑槽位后仍保留，可一直绑定打印机而无需重新登录 / 输入令牌）
  // 注意：只有确实保存了「登录令牌」才算已登录；仅保存了账号/密码时需要先点「保存」完成一次验证码登录
  var cs = lastStatus && lastStatus.cloudSaved;
  if (cs) {
    if (type === 1 && (cs.token || cs.hasToken)) {
      return { slot: -1, account: '', region: cs.token ? (cs.tokenRegion || 'c') : (cs.accountRegion || 'c'), saved: true };
    }
    if (type === 2 && cs.account && cs.hasToken) {
      return { slot: -1, account: cs.account, region: cs.accountRegion || 'c', saved: true };
    }
  }
  return null;
}

// 是否已有可直接复用的账号凭据（有效令牌，或已保存账号密码可由设备自动换新令牌）
function hasUsableSaved() {
  if (savedCloud(2)) return true;
  var cs = lastStatus && lastStatus.cloudSaved;
  return !!(cs && cs.account && cs.hasPassword);
}

function savedWhere(sc) {
  return (sc && sc.slot >= 0) ? ('槽位 ' + (sc.slot + 1)) : '本机';
}

function pickMethod(m) {
  method = Number(m);
  var btns = document.querySelectorAll('#methodBar button');
  for (var i = 0; i < btns.length; i++) {
    btns[i].className = (Number(btns[i].getAttribute('data-m')) === method) ? 'on' : '';
  }
  $('boxLan').classList.toggle('hidden', method !== 0);
  $('boxToken').classList.toggle('hidden', method !== 1);
  $('boxAccount').classList.toggle('hidden', method !== 2);
  $('boxCloud').classList.toggle('hidden', method === 0);
  $('boxSerial').classList.toggle('hidden', method === 0);
  var hints = [
    '局域网方式：点击「扫描局域网」自动发现同一网络内的打印机，选择后填写 8 位访问码，点击「保存绑定」即可直连。',
    '令牌方式：粘贴 Bambu 云端访问令牌，点击「查找账号下的打印机」，从列表选择打印机后点击「保存绑定」。',
    '账号方式：填写 Bambu 账号和密码并点击「保存」，输入收到的验证码完成登录；登录成功后点击「查找账号下的打印机」，选择打印机后点击「保存绑定」。'
  ];
  var sc1 = (method === 1) ? savedCloud(1) : null;
  var sc2 = (method === 2) ? savedCloud(2) : null;
  if (method === 1) {
    if (sc1) {
      hints[1] = '令牌方式：设备已保存登录令牌（' + savedWhere(sc1) + '），令牌留空即可直接复用（无需重新输入令牌）；点击「查找账号下的打印机」→ 选择打印机 → 保存绑定。';
      $('fToken').placeholder = '已保存登录令牌（' + savedWhere(sc1) + '），留空直接复用；粘贴新令牌则覆盖';
      if (sc1.region) $('fRegion').value = sc1.region;
    } else {
      $('fToken').placeholder = '粘贴 Bambu 云端访问令牌（JWT），输入一次后设备会记住，之后绑定无需再填';
    }
  }
  if (method === 2) {
    var cs2 = lastStatus && lastStatus.cloudSaved;
    if (sc2) {
      hints[2] = '账号方式：设备已保存账号 ' + sc2.account + '（' + savedWhere(sc2) + '）的登录令牌，无需重新输入密码或验证码；直接点击「查找账号下的打印机」→ 选择打印机 → 保存绑定。仅令牌过期时才需填写密码点击「保存」重新登录。';
      $('fPassword').placeholder = '已登录，无需再填密码（令牌过期时再填写并点「保存」）';
      if (!$('fAccount').value) $('fAccount').value = sc2.account;
      if (sc2.region) $('fRegion').value = sc2.region;
    } else if (cs2 && cs2.account) {
      if (!$('fAccount').value) $('fAccount').value = cs2.account;
      if (cs2.accountRegion) $('fRegion').value = cs2.accountRegion;
      if (cs2.hasPassword) {
        hints[2] = '账号方式：设备已保存账号 ' + cs2.account + ' 与密码（本机），但登录令牌尚未保存或已失效。请直接点击下方「保存」获取验证码并完成一次登录，之后即可一直绑定 / 重新绑定打印机，无需再次登录或输入密码。';
        $('fPassword').placeholder = '已保存密码，无需重新填写；请直接点击「保存」完成验证码登录';
      } else {
        hints[2] = '账号方式：填写 Bambu 账号和密码并点击「保存」，输入收到的验证码完成登录（只需登录一次，之后绑定任意打印机都自动复用）；登录成功后点击「查找账号下的打印机」选择打印机后点击「保存绑定」。';
        $('fPassword').placeholder = '请输入 Bambu 账号密码（首次登录需验证码）';
      }
    } else {
      $('fPassword').placeholder = '编辑时留空表示保持已保存的密码';
    }
  }
  $('methodHint').textContent = hints[method] || '';
}

function resetAcctState() {
  acctLogin = { ok: false, token: '', uid: '', account: '', region: $('fRegion') ? $('fRegion').value : 'c' };
  tokFind = { uid: '' };
  $('boxCode').classList.add('hidden');
  $('fVcode').value = '';
  $('btnAcctLogin').textContent = '保存';
  $('btnAcctLogin').disabled = false;
  $('btnAcctLogin').className = 'btn primary';
  setAcctMsg('', true);
  $('deviceList').classList.add('hidden');
  $('deviceList').innerHTML = '';
  $('uidLine').textContent = '';
}

function resetEditor() {
  $('fName').value = ''; $('fIp').value = ''; $('fSn').value = ''; $('fCode').value = '';
  $('fToken').value = ''; $('fUid').value = ''; $('fAccount').value = ''; $('fPassword').value = '';
  $('fCldSn').value = '';
  $('lanList').innerHTML = ''; lanFound = [];
  var o0 = document.createElement('option');
  o0.value = ''; o0.textContent = '点击右侧「扫描局域网」自动发现打印机';
  $('lanList').appendChild(o0);
  resetAcctState();
  $('fToken').placeholder = '粘贴 Bambu 云端访问令牌（JWT），编辑时留空表示保持已保存的令牌';
  $('fPassword').placeholder = '编辑时留空表示保持已保存的密码';
  $('editorTitle').textContent = '绑定打印机（槽位 ' + (Number($('edSlot').value) + 1) + '）';
  $('bindMsg').textContent = ''; $('bindMsg').className = 'msg';
  pickMethod(method);
}

function openEditor(slot, bindType) {
  $('edSlot').value = slot;
  resetEditor();
  var p = (lastStatus && lastStatus.printers) ? lastStatus.printers[slot] : null;
  // 绑定方式：点击未绑定槽位时保持当前选择的绑定方式（不再重置为局域网）；编辑已绑定槽位时按其原绑定方式显示
  if (bindType >= 0) pickMethod(bindType);
  else pickMethod(method);
  $('editorTitle').textContent = (p && p.bound ? '编辑打印机' : '绑定打印机') + '（槽位 ' + (slot + 1) + '）';
  if (p && p.bound) {
    $('fName').value = p.name || '';
    $('fRegion').value = p.region || 'c';
    if (p.bindType === 0) {
      $('fIp').value = p.ip || '';
      $('fSn').value = p.serial || '';
      $('fCode').value = p.accessCode || '';
    } else {
      $('fCldSn').value = p.serial || '';
      if (p.bindType === 1) {
        $('fUid').value = p.uid || '';
        $('fToken').placeholder = p.hasToken ? '已保存令牌（留空则保持不变，也可以重新粘贴新令牌）' : '粘贴访问令牌';
      } else {
        $('fAccount').value = p.account || '';
        $('fPassword').placeholder = p.hasPassword ? '已保存密码（留空则保持不变）' : '账号密码';
      }
    }
  }
  try { $('editorCard').scrollIntoView({ behavior: 'smooth', block: 'start' }); }
  catch (e) { $('editorCard').scrollIntoView(); }
}

// ---------------- 局域网扫描 ----------------
function scanLan() {
  var btn = $('btnLanScan');
  btn.disabled = true; btn.textContent = '扫描中...';
  setMsg('正在扫描局域网内的拓竹打印机（约 3 秒）...', true);
  api('/api/lan/scan').then(function (r) {
    btn.disabled = false; btn.textContent = '扫描局域网';
    lanFound = r.devices || [];
    var sel = $('lanList'); sel.innerHTML = '';
    if (!lanFound.length) {
      var o0 = document.createElement('option');
      o0.value = ''; o0.textContent = '未发现打印机，请检查 WiFi 是否与打印机在同一网络';
      sel.appendChild(o0);
      setMsg('未扫描到局域网打印机：请确认设备与打印机连接同一路由器（未开启 AP 隔离）且打印机已开机；也可以手动填写 IP、序列号和访问码', false);
      return;
    }
    var o = document.createElement('option');
    o.value = ''; o.textContent = '请选择扫描到的打印机（共 ' + lanFound.length + ' 台）';
    sel.appendChild(o);
    for (var i = 0; i < lanFound.length; i++) {
      var d = lanFound[i];
      var op = document.createElement('option');
      op.value = String(i);
      var mode = d.mode === 'lan' ? '仅局域网' : (d.mode === 'cloud' ? '云端模式' : '');
      op.textContent = (d.name || d.model || '拓竹打印机') + '（' + (d.model || '--') +
        (d.serial ? ' · ' + d.serial : '') + ' · ' + d.ip + (mode ? ' · ' + mode : '') + '）';
      sel.appendChild(op);
    }
    setMsg('发现 ' + lanFound.length + ' 台打印机，请从下拉框选择后填写访问码', true);
  }).catch(function (e) {
    btn.disabled = false; btn.textContent = '扫描局域网';
    setMsg('扫描失败：' + e.message, false);
  });
}

function pickLan(sel) {
  if (sel.value === '') return;
  var d = lanFound[Number(sel.value)];
  if (!d) return;
  $('fIp').value = d.ip || '';
  $('fSn').value = d.serial || '';
  if (!$('fName').value) $('fName').value = d.name || d.model || '';
  var tip = d.mode === 'cloud' ? '。当前打印机为云端模式：局域网直连需先在打印机开启「仅局域网」模式，否则请改用令牌 / 账号方式绑定' : '';
  setMsg('已选择 ' + d.ip + (d.serial ? '（序列号 ' + d.serial + '）' : '（未识别到序列号，请手动填写）') +
    '，请填写 8 位局域网访问码后点击「保存绑定」' + tip, true);
  try { $('fCode').focus(); } catch (e) {}
}

// ---------------- 账号登录（保存 → 验证码 → 登录成功） ----------------
function acctLoginStep1() {
  var account = trim($('fAccount').value);
  var password = $('fPassword').value || '';
  var region = $('fRegion').value;
  var slot = Number($('edSlot').value);
  if (!account) { setAcctMsg('请填写 Bambu 账号（邮箱 / 手机号）', false); return; }
  if (!password && acctLogin.token) {
    setAcctMsg('当前已登录，无需重复登录；直接点击「查找账号下的打印机」即可', true);
    return;
  }
  if (!password) {
    var sc = savedCloud(2);
    if (sc && trim(sc.account).toLowerCase() === account.toLowerCase()) {
      setAcctMsg('已复用设备保存的账号登录令牌（' + savedWhere(sc) + '），无需重新登录；直接点击「查找账号下的打印机」选择打印机即可（仅令牌过期时才需填写密码重新登录）', true);
      return;
    }
    // 仅保存了账号密码（令牌不存在或已失效）：仍然允许点「保存」，设备会用已保存的密码登录并发送验证码
    var csL = lastStatus && lastStatus.cloudSaved;
    if (!(csL && csL.hasPassword && trim(csL.account).toLowerCase() === account.toLowerCase())) {
      setAcctMsg('请填写账号密码', false);
      return;
    }
  }
  var btn = $('btnAcctLogin');
  btn.disabled = true;
  setAcctMsg('正在保存账号并登录拓竹云端，请稍候...', true);
  api('/api/cloud/login', { region: region, account: account, password: password, slot: slot }).then(function (r) {
    btn.disabled = false;
    acctLogin.account = account;
    acctLogin.region = region;
    if (r.needCode) {
      acctLogin.ok = false; acctLogin.token = ''; acctLogin.uid = '';
      $('boxCode').classList.remove('hidden');
      $('fVcode').value = '';
      setAcctMsg(r.message || '验证码已发送，请输入验证码完成登录', true);
      try { $('fVcode').focus(); } catch (e) {}
    } else {
      acctLogin.ok = true;
      acctLogin.token = r.token || '';
      acctLogin.uid = r.uid || '';
      $('boxCode').classList.add('hidden');
      btn.textContent = '已登录';
      btn.className = 'btn';
      setAcctMsg(r.message || '登录成功，请点击「查找账号下的打印机」选择打印机', true);
    }
  }).catch(function (e) {
    btn.disabled = false;
    setAcctMsg('保存失败：' + e.message, false);
  });
}

function acctLoginStep2() {
  var code = trim($('fVcode').value);
  if (!code) { setAcctMsg('请输入收到的验证码', false); return; }
  var btn = $('btnAcctCode');
  btn.disabled = true;
  setAcctMsg('正在验证验证码并登录...', true);
  api('/api/cloud/code', {
    region: acctLogin.region || $('fRegion').value,
    account: acctLogin.account || trim($('fAccount').value),
    code: code,
    slot: Number($('edSlot').value)
  }).then(function (r) {
    btn.disabled = false;
    acctLogin.ok = true;
    acctLogin.token = r.token || '';
    acctLogin.uid = r.uid || '';
    $('boxCode').classList.add('hidden');
    $('btnAcctLogin').textContent = '已登录';
    $('btnAcctLogin').className = 'btn';
    setAcctMsg(r.message || '登录成功，请点击「查找账号下的打印机」选择打印机', true);
  }).catch(function (e) {
    btn.disabled = false;
    setAcctMsg('登录失败：' + e.message, false);
  });
}

// ---------------- 查找账号下的打印机（令牌 / 账号通用） ----------------
function fetchDevices() {
  var slot = Number($('edSlot').value);
  var body = { region: $('fRegion').value, slot: slot };
  if (method === 1) {
    body.token = trim($('fToken').value); // 编辑 / 新绑定留空时由设备复用已保存的令牌
  } else {
    body.account = trim($('fAccount').value);
    body.password = $('fPassword').value || '';
    body.token = acctLogin.token || '';
    if (!body.account && !body.token && !savedCloud(2)) { setMsg('请填写 Bambu 账号（首次登录）', false); return; }
    if (!body.token && !body.password && !savedCloud(2) && !hasUsableSaved()) {
      setMsg('该账号尚未登录：请填写账号密码并点击「保存」，输入验证码完成首次登录', false);
      return;
    }
  }
  var btn = $('btnFindDev');
  btn.disabled = true; btn.textContent = '查找中...';
  setMsg('正在查找账号下的打印机，请稍候...', true);
  api('/api/cloud/devices', body).then(function (r) {
    btn.disabled = false; btn.textContent = '查找账号下的打印机';
    var list = r.devices || [];
    if (r.region) $('fRegion').value = r.region;
    if (r.uid) {
      if (method === 1) { tokFind.uid = r.uid; $('fUid').value = r.uid; }
      else acctLogin.uid = r.uid;
      $('uidLine').textContent = '云端 UID：' + r.uid;
    }
    var sel = $('deviceList'); sel.innerHTML = '';
    if (!list.length) { setMsg('该账号下没有已绑定的打印机', false); return; }
    var o = document.createElement('option');
    o.value = ''; o.textContent = '请选择账号下的打印机（共 ' + list.length + ' 台）';
    sel.appendChild(o);
    for (var i = 0; i < list.length; i++) {
      var d = list[i];
      var op = document.createElement('option');
      op.value = d.id;
      op.setAttribute('data-name', d.name || '');
      op.textContent = (d.name || '未命名') + '（' + (d.model || d.id) + '，' + (d.online ? '在线' : '离线') + '）';
      sel.appendChild(op);
    }
    sel.classList.remove('hidden');
    setMsg('已找到 ' + list.length + ' 台打印机，请从下拉框选择后点击「保存绑定」', true);
  }).catch(function (e) {
    btn.disabled = false; btn.textContent = '查找账号下的打印机';
    setMsg('获取失败：' + e.message, false);
  });
}

function pickDevice(sel) {
  if (!sel.value) return;
  $('fCldSn').value = sel.value;
  if (!$('fName').value) {
    var n = sel.options[sel.selectedIndex].getAttribute('data-name');
    if (n) $('fName').value = n;
  }
  setMsg('已选择：' + sel.options[sel.selectedIndex].textContent + '，点击「保存绑定」完成绑定', true);
}

function savePrinter() {
  var slot = Number($('edSlot').value);
  var body = { slot: slot, bindType: method, name: trim($('fName').value), region: $('fRegion').value };
  if (method === 0) {
    body.ip = trim($('fIp').value);
    body.serial = trim($('fSn').value);
    body.accessCode = trim($('fCode').value);
    if (!body.ip) { setMsg('请先扫描并选择打印机，或填写打印机 IP 地址', false); return; }
    if (!body.serial) { setMsg('请填写打印机序列号（可从局域网扫描结果自动填入）', false); return; }
    if (!body.accessCode) { setMsg('请填写 8 位局域网访问码', false); return; }
  } else {
    body.serial = trim($('fCldSn').value);
    if (method === 1) {
      body.token = trim($('fToken').value);
      body.uid = trim($('fUid').value) || tokFind.uid;
    } else {
      body.account = trim($('fAccount').value);
      body.password = $('fPassword').value || '';
      body.token = acctLogin.token || '';
      body.uid = acctLogin.uid || '';
      if (!body.account) {
        var sc2 = savedCloud(2);
        if (sc2 && sc2.account) body.account = sc2.account;
      }
      if (!body.account) { setMsg('请填写 Bambu 账号（邮箱）', false); return; }
      if (!body.token && !body.password && !savedCloud(2) && !hasUsableSaved()) {
        setMsg('该账号尚未登录：请填写账号密码并点击「保存」，输入验证码完成首次登录', false);
        return;
      }
    }
    if (!body.serial) { setMsg('请先点击「查找账号下的打印机」并从列表选择打印机（或手动填写序列号）', false); return; }
  }
  var btn = $('btnBind');
  btn.disabled = true;
  setMsg(method === 0 ? '正在保存绑定...' : '正在保存绑定并校验令牌，请稍候（最长约 15 秒）...', true);
  api('/api/printer', body).then(function (r) {
    btn.disabled = false;
    resetEditor();
    setMsg(r.message || '绑定成功，正在连接打印机...', true);
    refreshBind();
  }).catch(function (e) {
    btn.disabled = false;
    setMsg('绑定失败：' + e.message, false);
  });
}

function unbindSlot(i) {
  if (!confirm('确定解绑槽位 ' + (i + 1) + ' 的打印机吗？')) return;
  api('/api/printer/unbind', { slot: i }).then(function () {
    if (Number($('edSlot').value) === i) resetEditor();
    refreshBind();
  }).catch(function (e) { setMsg('解绑失败：' + e.message, false); });
}

function reloginSlot(i) {
  setMsg('正在使用已保存的账号密码重新登录并刷新令牌...', true);
  api('/api/printer/relogin', { slot: i }).then(function (r) {
    setMsg(r.message || '重新登录成功，正在重新连接...', true);
    refreshBind();
  }).catch(function (e) { setMsg('重新登录失败：' + e.message, false); });
}

function renderSlots(d) {
  var ps = d.printers || [];
  var html = '';
  for (var i = 0; i < ps.length; i++) {
    var p = ps[i];
    if (p.bound) {
      var on = p.connected && p.hasReport;
      var stateText = on ? (p.stateText || '在线') : (p.connected ? '等待数据' : '未连接');
      html += '<div class="slotCard" style="cursor:default">'
        + '<div class="slotTop"><span class="slotName">' + esc(p.name || ('打印机 ' + (i + 1))) + '</span>'
        + '<span class="tag">' + esc(p.bindTypeName) + '</span>'
        + '<span class="tag ' + (on ? 'ok' : 'bad') + '">' + esc(stateText) + '</span></div>'
        + '<div class="sn">槽位 ' + (i + 1) + ' · ' + esc(p.serial || '--') + '</div>'
        + '<div class="btns" style="margin-top:10px">'
        + '<button class="btn sm" onclick="openEditor(' + i + ',' + p.bindType + ')">编辑</button>'
        + (p.bindType === 2 ? '<button class="btn sm" onclick="reloginSlot(' + i + ')">重新登录</button>' : '')
        + '<button class="btn sm danger" onclick="unbindSlot(' + i + ')">解绑</button>'
        + '</div></div>';
    } else {
      html += '<div class="slotCard" style="cursor:default;opacity:.8">'
        + '<div class="slotTop"><span class="slotName muted">槽位 ' + (i + 1) + ' · 未绑定</span></div>'
        + '<div class="sn">支持局域网 / 令牌 / 账号三种绑定方式</div>'
        + '<div class="btns" style="margin-top:10px"><button class="btn sm primary" onclick="openEditor(' + i + ',-1)">绑定到此槽位</button></div>'
        + '</div>';
    }
  }
  $('bindSlots').innerHTML = html;
}

function refreshBind() {
  api('/api/status').then(function (d) {
    lastStatus = d;
    updateHeader(d);
    renderSlots(d);
  }).catch(function () { setPill($('pillWifi'), '设备离线，正在重连...', 'bad'); });
}

// 输入变化时重置已登录 / 已查找状态
(function () {
  var el;
  if ((el = $('fAccount'))) el.addEventListener('input', function () {
    if (acctLogin.ok || acctLogin.token) {
      acctLogin.ok = false; acctLogin.token = ''; acctLogin.uid = '';
      $('btnAcctLogin').textContent = '保存';
      $('btnAcctLogin').className = 'btn primary';
      $('btnAcctLogin').disabled = false;
      setAcctMsg('', true);
      $('deviceList').classList.add('hidden');
    }
  });
  if ((el = $('fPassword'))) el.addEventListener('input', function () {
    if (acctLogin.ok || acctLogin.token) {
      acctLogin.ok = false; acctLogin.token = ''; acctLogin.uid = '';
      $('btnAcctLogin').textContent = '保存';
      $('btnAcctLogin').className = 'btn primary';
      $('deviceList').classList.add('hidden');
    }
  });
  if ((el = $('fToken'))) el.addEventListener('input', function () {
    tokFind.uid = '';
    $('deviceList').classList.add('hidden');
    $('uidLine').textContent = '';
  });
  if ((el = $('fRegion'))) el.addEventListener('change', function () {
    acctLogin.ok = false; acctLogin.token = ''; acctLogin.uid = '';
    $('btnAcctLogin').textContent = '保存';
    $('btnAcctLogin').className = 'btn primary';
    $('btnAcctLogin').disabled = false;
    $('boxCode').classList.add('hidden');
    $('deviceList').classList.add('hidden');
    tokFind.uid = '';
    setAcctMsg('', true);
  });
})();

pickMethod(0);
refreshBind();
setInterval(refreshBind, 3000);
</script>
</body>
</html>
)HTML";

// ============================ 页面 3：WiFi 配置 ============================
static const char PAGE_WIFI[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · WiFi 配置</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab" href="/">实时监控</a>
  <a class="tab" href="/bind">打印机绑定</a>
  <a class="tab active" href="/wifi">WiFi 配置</a>
  <a class="tab" href="/display">屏幕显示</a>
  <a class="tab" href="/io">IO 接口</a>
  <a class="tab" href="/ota">固件更新</a>
</nav>

<main>
<div class="card">
  <div class="cardTitle">当前网络状态</div>
  <div class="kv">
    <div>WiFi 状态</div><div id="wStat">--</div>
    <div>已连接 WiFi</div><div id="wSsid">--</div>
    <div>设备 IP</div><div id="wIp">--</div>
    <div>信号强度</div><div id="wRssi">--</div>
    <div>配网热点</div><div id="wAp">--</div>
  </div>
</div>

<div class="card">
  <div class="cardTitle">WiFi 设置 <small>修改 WiFi 或主机名后保存，设备将自动重启</small></div>
  <label>WiFi 名称（SSID）</label>
  <div class="row">
    <input type="text" id="cfgSsid" maxlength="32" placeholder="选择或手动输入 WiFi 名称" style="flex:1;min-width:160px">
    <button class="btn" id="btnScan" onclick="scanWifi()">扫描附近 WiFi</button>
  </div>
  <select id="scanList" class="hidden" style="margin-top:8px" onchange="pickSsid(this)"></select>
  <p class="hint">点击「扫描附近 WiFi」会临时搜索周围网络，约需 3~5 秒；仅支持 2.4GHz WiFi。</p>
  <label>WiFi 密码</label>
  <input type="password" id="cfgPass" maxlength="64" placeholder="路由器 WiFi 密码（开放网络可留空）">
  <label>设备主机名（mDNS）</label>
  <input type="text" id="cfgHost" maxlength="32" placeholder="bambuhelper">
  <p class="hint">设置后可通过 http://主机名.local 访问本页面，仅支持字母、数字和短横线。</p>
  <label class="check"><input type="checkbox" id="cfgUseStatic" onchange="toggleStatic()"> 使用静态 IP 地址（不勾选则自动获取 DHCP）</label>
  <div id="staticBox" class="subBox hidden">
    <label>IP 地址</label>
    <input type="text" id="cfgStaticIp" maxlength="15" placeholder="例如 192.168.1.35">
    <label>子网掩码</label>
    <input type="text" id="cfgSubnet" maxlength="15" placeholder="255.255.255.0">
    <label>默认网关</label>
    <input type="text" id="cfgGateway" maxlength="15" placeholder="例如 192.168.1.1">
    <label>DNS 服务器（可选）</label>
    <input type="text" id="cfgDns" maxlength="15" placeholder="留空则使用网关">
    <p class="hint">静态 IP 需与路由器同网段且未被其他设备占用。例如路由器为 192.168.1.1 时，可把本机固定为 192.168.1.35。</p>
  </div>
</div>

<button class="btn primary big" id="btnSave" onclick="saveWifi()">保存设置</button>
<div id="saveMsg" class="msg" style="margin:-4px 0 12px"></div>

<div class="card">
  <div class="cardTitle">说明</div>
  <div class="hint" style="margin-top:0">
    · 保存成功且未修改 WiFi / 主机名 / 静态 IP 时，设备不重启，立即应用新设置。<br>
    · 屏幕显示（亮度、主题、夜间模式、时间日期格式、提示灯光等）请在「屏幕显示」页面设置。<br>
    · 修改 WiFi、主机名或静态 IP 后设备会自动重启并重新连接网络；若新 WiFi 连接失败，15 秒后会自动开启配网热点（BambuHelper-CN-XXXX，密码 12345678，地址 192.168.4.1）。
  </div>
</div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var wifiFilled = false;

function toggleStatic() {
  $('staticBox').classList.toggle('hidden', !$('cfgUseStatic').checked);
}

function fillForm(c) {
  c = c || {};
  $('cfgSsid').value = c.wifiSsid || '';
  $('cfgPass').value = c.wifiPass || '';
  $('cfgHost').value = c.hostname || '';
  $('cfgUseStatic').checked = !!c.useStatic;
  $('cfgStaticIp').value = c.staticIp || '';
  $('cfgGateway').value = c.gateway || '';
  $('cfgSubnet').value = c.subnet || '255.255.255.0';
  $('cfgDns').value = c.dns || '';
  toggleStatic();
  wifiFilled = true;
}

function renderWifi(d) {
  var w = d.wifi || {};
  $('wStat').textContent = w.connected ? '已连接路由器' : (w.ap ? '配网模式（热点已开启）' : '未连接');
  $('wSsid').textContent = w.connected ? (w.ssid || '--') : '--';
  $('wIp').textContent = w.connected ? w.ip : (w.ap ? (w.apIp + '（配网热点）') : '--');
  $('wRssi').textContent = w.connected ? (w.rssi + ' dBm') : '--';
  $('wAp').textContent = w.ap ? (w.apSsid + ' / 密码 12345678') : '未开启';
  if (!wifiFilled) fillForm(d.config);
}

function refreshWifi() {
  api('/api/status').then(function (d) {
    updateHeader(d);
    renderWifi(d);
  }).catch(function () { setPill($('pillWifi'), '设备离线，正在重连...', 'bad'); });
}

function pickSsid(sel) {
  if (sel.value) { $('cfgSsid').value = sel.value; sel.classList.add('hidden'); }
}

function scanWifi() {
  var btn = $('btnScan');
  btn.disabled = true;
  btn.textContent = '扫描中...';
  api('/api/scan').then(function (list) {
    var sel = $('scanList');
    sel.innerHTML = '';
    if (!list || !list.length) {
      alert('未扫描到附近的 WiFi 网络，请重试。');
    } else {
      var o0 = document.createElement('option');
      o0.value = '';
      o0.textContent = '请选择扫描到的 WiFi（共 ' + list.length + ' 个）';
      sel.appendChild(o0);
      list.forEach(function (n) {
        var o = document.createElement('option');
        o.value = n.ssid;
        o.textContent = n.ssid + '（' + n.rssi + ' dBm' + (n.sec ? '，已加密' : '，开放') + '）';
        sel.appendChild(o);
      });
      sel.classList.remove('hidden');
    }
    btn.disabled = false;
    btn.textContent = '扫描附近 WiFi';
  }).catch(function (e) {
    alert('扫描失败：' + e.message);
    btn.disabled = false;
    btn.textContent = '扫描附近 WiFi';
  });
}

function saveWifi() {
  var msg = $('saveMsg');
  var ssid = trim($('cfgSsid').value);
  var pass = $('cfgPass').value || '';
  var host = trim($('cfgHost').value) || 'bambuhelper';
  var useStatic = $('cfgUseStatic').checked;
  var staticIp = trim($('cfgStaticIp').value);
  var gateway = trim($('cfgGateway').value);
  var subnet = trim($('cfgSubnet').value) || '255.255.255.0';
  var dns = trim($('cfgDns').value);
  var ipRe = /^\d{1,3}(\.\d{1,3}){3}$/;
  if (useStatic) {
    if (!ipRe.test(staticIp) || !ipRe.test(gateway) || !ipRe.test(subnet) || (dns && !ipRe.test(dns))) {
      msg.textContent = '静态 IP、网关、子网掩码格式不正确（DNS 可留空）';
      msg.className = 'msg bad';
      return;
    }
  }
  var body = {
    wifiSsid: ssid, wifiPass: pass, hostname: host,
    useStatic: useStatic, staticIp: staticIp, gateway: gateway, subnet: subnet, dns: dns
  };
  var btn = $('btnSave');
  btn.disabled = true;
  msg.textContent = '正在保存...';
  msg.className = 'msg';
  api('/api/config', body).then(function (r) {
    if (r.reboot) {
      msg.textContent = '保存成功，设备正在重启并连接新网络，请稍候...';
      msg.className = 'msg ok';
      pollBack(function () { location.reload(); }, function () {
        msg.textContent = '等待超时：如果修改了 WiFi，请连接新的配网热点后访问 ' + (r.apIp || '192.168.4.1');
        msg.className = 'msg bad';
        btn.disabled = false;
      });
    } else {
      msg.textContent = '保存成功，设置已生效';
      msg.className = 'msg ok';
      btn.disabled = false;
      refreshWifi();
    }
  }).catch(function (e) {
    msg.textContent = '保存失败：' + e.message;
    msg.className = 'msg bad';
    btn.disabled = false;
  });
}

refreshWifi();
setInterval(refreshWifi, 2000);
</script>
</body>
</html>
)HTML";

// ============================ 页面 4：屏幕显示设置 ============================
static const char PAGE_DISPLAY[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · 屏幕显示设置</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab" href="/">实时监控</a>
  <a class="tab" href="/bind">打印机绑定</a>
  <a class="tab" href="/wifi">WiFi 配置</a>
  <a class="tab active" href="/display">屏幕显示</a>
  <a class="tab" href="/io">IO 接口</a>
  <a class="tab" href="/ota">固件更新</a>
</nav>

<main>
<div class="card">
  <div class="cardTitle">亮度与主题 <small>保存后立即生效</small></div>
  <label>白天屏幕亮度：<span id="briVal">80</span>%</label>
  <input type="range" id="cfgBri" min="10" max="100" step="5" oninput="document.getElementById('briVal').textContent=this.value">
  <label>界面主题色</label>
  <select id="cfgTheme" onchange="applyTheme(this.value)">
    <option value="0">翠绿</option>
    <option value="1">湖蓝</option>
    <option value="2">活力橙</option>
    <option value="3">紫罗兰</option>
  </select>
</div>

<div class="card">
  <div class="cardTitle">夜间模式 <small>按时间段自动降低屏幕亮度</small></div>
  <div class="two">
    <div>
      <label>夜间开始时间（时）</label>
      <select id="cfgNightStart"></select>
    </div>
    <div>
      <label>夜间结束时间（时）</label>
      <select id="cfgNightEnd"></select>
    </div>
  </div>
  <label>夜间亮度：<span id="nbriVal">20</span>%</label>
  <input type="range" id="cfgNightBri" min="5" max="100" step="5" oninput="document.getElementById('nbriVal').textContent=this.value">
  <p class="hint">例如 22 → 7 表示 22:00 至次日 07:00 使用夜间亮度；开始与结束相同表示不启用夜间模式。时间来自网络 NTP 对时，未对时成功前使用白天亮度。</p>
</div>

<div class="card">
  <div class="cardTitle">时间与日期 <small id="clockPreview">等待对时...</small></div>
  <div class="two">
    <div>
      <label>时间格式</label>
      <select id="cfgTimeFmt">
        <option value="0">24 小时制（23:05）</option>
        <option value="1">12 小时制（11:05 PM）</option>
      </select>
    </div>
    <div>
      <label>日期格式</label>
      <select id="cfgDateFmt">
        <option value="0">年-月-日（2026-12-24）</option>
        <option value="1">月/日（12/24）</option>
        <option value="2">日/月（24/12）</option>
      </select>
    </div>
  </div>
  <p class="hint">两台打印机都没有打印任务时，屏幕自动显示日期和时间（大号时间 + 日期 + 星期）；一旦有打印机开始打印，自动切换到打印信息画面。</p>
</div>

<button class="btn primary big" id="btnSave" onclick="saveDisplay()">保存屏幕设置</button>
<div id="saveMsg" class="msg" style="margin:-4px 0 12px"></div>

<div class="card">
  <div class="cardTitle">屏幕显示逻辑 <small>随打印状态自动切换</small></div>
  <div class="hint" style="margin-top:0">
    · <b>2 台都在打印</b>：上下分屏，两个半屏分别显示打印机名称、打印模型名称、喷嘴温度、热床温度、打印进度条。<br>
    · <b>仅 1 台在打印</b>：单台全屏显示打印机名称、打印模型名称、喷嘴温度、热床温度、AMS 耗材信息、打印进度条。<br>
    · <b>都没有打印任务</b>：显示日期和时间。<br>
    · 屏幕随打印状态自动切换，不自动轮播；接上 TTP223 触摸按钮后，单击可依次切换「自动 → 日期时间 → 打印机 1 → 打印机 2」。<br>
    · 按钮 / 指示灯 / 蜂鸣器的引脚与灯光模式（常亮 / 呼吸 / 快闪）、亮度、蜂鸣器开关，请到上方「IO 接口」页面设置。<br>
    · 尚未绑定打印机时显示「尚未绑定打印机」与本机 IP，用浏览器打开该地址配置。
  </div>
</div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var filled = false;

function fillHours() {
  var opts = '';
  for (var h = 0; h < 24; h++) {
    var hh = (h < 10 ? '0' : '') + h;
    opts += '<option value="' + h + '">' + hh + ':00</option>';
  }
  $('cfgNightStart').innerHTML = opts;
  $('cfgNightEnd').innerHTML = opts;
}

function fillForm(c) {
  c = c || {};
  $('cfgBri').value = c.brightness || 80;
  $('briVal').textContent = c.brightness || 80;
  $('cfgTheme').value = c.theme || 0;
  $('cfgNightStart').value = (c.nightStart === undefined ? 22 : c.nightStart);
  $('cfgNightEnd').value = (c.nightEnd === undefined ? 7 : c.nightEnd);
  $('cfgNightBri').value = c.nightBrightness || 20;
  $('nbriVal').textContent = c.nightBrightness || 20;
  $('cfgTimeFmt').value = c.timeFormat || 0;
  $('cfgDateFmt').value = c.dateFormat || 0;
  applyTheme(c.theme || 0);
  themeInited = true;
  filled = true;
}

function refreshDisplay() {
  api('/api/status').then(function (d) {
    updateHeader(d);
    if (!filled) fillForm(d.config);
  }).catch(function () { setPill($('pillWifi'), '设备离线，正在重连...', 'bad'); });
  api('/api/time').then(function (t) {
    if (t.synced) $('clockPreview').textContent = '当前时间：' + (t.display || t.time);
    else $('clockPreview').textContent = '等待 NTP 对时...';
  }).catch(function () {});
}

function saveDisplay() {
  var msg = $('saveMsg');
  var body = {
    brightness: Number($('cfgBri').value),
    theme: Number($('cfgTheme').value),
    nightStart: Number($('cfgNightStart').value),
    nightEnd: Number($('cfgNightEnd').value),
    nightBrightness: Number($('cfgNightBri').value),
    timeFormat: Number($('cfgTimeFmt').value),
    dateFormat: Number($('cfgDateFmt').value)
  };
  var btn = $('btnSave');
  btn.disabled = true;
  msg.textContent = '正在保存...';
  msg.className = 'msg';
  api('/api/display', body).then(function (r) {
    btn.disabled = false;
    msg.textContent = r.message || '屏幕设置已保存并立即生效';
    msg.className = 'msg ok';
    setTimeout(function () { location.reload(); }, 600);
  }).catch(function (e) {
    btn.disabled = false;
    msg.textContent = '保存失败：' + e.message;
    msg.className = 'msg bad';
  });
}

fillHours();
refreshDisplay();
setInterval(refreshDisplay, 2000);
</script>
</body>
</html>
)HTML";

// ============================ 页面：IO 接口（按钮 / 指示灯 / 蜂鸣器） ============================
static const char PAGE_IO[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · IO 接口设置</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab" href="/">实时监控</a>
  <a class="tab" href="/bind">打印机绑定</a>
  <a class="tab" href="/wifi">WiFi 配置</a>
  <a class="tab" href="/display">屏幕显示</a>
  <a class="tab active" href="/io">IO 接口</a>
  <a class="tab" href="/ota">固件更新</a>
</nav>

<main>
<div class="card">
  <div class="cardTitle">IO 引脚设置 <small>保存后立即生效（无需重启）</small></div>
  <div class="two">
    <div>
      <label>TTP223 触摸按钮（输入脚）</label>
      <select id="ioBtn"></select>
    </div>
    <div>
      <label>指示灯（输出脚）</label>
      <select id="ioLed"></select>
    </div>
  </div>
  <div class="two">
    <div>
      <label>蜂鸣器（输出脚）</label>
      <select id="ioBuz"></select>
    </div>
    <div>
      <label>指示灯点亮电平</label>
      <select id="ledActive">
        <option value="0">高电平点亮（输出高 = 亮）</option>
        <option value="1">低电平点亮（输出低 = 亮）</option>
      </select>
    </div>
  </div>
  <p class="hint">默认引脚（ESP32-S3）：按钮 GPIO4、指示灯 GPIO2、蜂鸣器 GPIO5；三个引脚不能相同，也不能选用屏幕已占用的引脚（保存时会校验）。TTP223 接线：VCC→3V3、GND→GND、OUT→所选 GPIO，触摸时输出高电平。</p>
</div>

<div class="card">
  <div class="cardTitle">触摸按钮切换画面 <small>单击切换画面 · 长按调节指示灯亮度</small></div>
  <p class="hint" style="margin-top:0">每点击一次按顺序切换：<b>自动</b>（按打印状态显示：都没打印显示日期时间 / 一台打印全屏 / 两台都打印上下分屏）→ <b>日期时间</b> → <b>打印机 1</b> → <b>打印机 2</b> → 自动。只列出已绑定的打印机，最多 4 个画面。按钮为点动输出（触摸时高电平、松开低电平，TTP223 默认模式）。</p>
  <p class="hint"><b>长按（约 0.8 秒）</b>调节指示灯亮度：按住不放每 0.05 秒亮度 +1%，范围 <b>0% ~ 100%</b> 循环（到 100% 后从 0% 继续）；松开自动保存到 NVS 记忆（掉电不丢），长按不会切换画面。调节时屏幕底部会提示当前亮度。</p>
  <p class="hint"><b>重新配网：</b>6 秒内快速点击按钮 8 次，立即清空已保存的 WiFi 配置并进入重新配网模式（开启配网热点 <b id="apSsidIo">BambuHelper-CN-XXXX</b>，密码 12345678，地址 192.168.4.1）。连续点击 4 次起屏幕底部会提示还差几次。配网连接失败时设备会保持热点并每 5 秒自动重连，重连成功后热点自动关闭。</p>
</div>

<div class="card">
  <div class="cardTitle">指示灯 <small>亮度与打印完成 / 报错灯光 · 可测试</small></div>
  <label>指示灯亮度：<span id="ledBriVal">100</span>%（0 = 关闭，1~100 = 亮度百分比）</label>
  <input type="range" id="ledBri" min="0" max="100" step="1" oninput="document.getElementById('ledBriVal').textContent=this.value">
  <div class="two">
    <div>
      <label>打印完成灯光</label>
      <div class="row" style="gap:8px;flex-wrap:nowrap">
        <select id="ledFinish" style="flex:1;min-width:0">
          <option value="0">关闭</option>
          <option value="1">常亮</option>
          <option value="2">呼吸灯</option>
          <option value="3">快闪</option>
        </select>
        <button class="btn" onclick="testLed('ledFinish')">测试</button>
      </div>
    </div>
    <div>
      <label>打印错误 / 失败灯光</label>
      <div class="row" style="gap:8px;flex-wrap:nowrap">
        <select id="ledError" style="flex:1;min-width:0">
          <option value="0">关闭</option>
          <option value="1">常亮</option>
          <option value="2">呼吸灯</option>
          <option value="3">快闪</option>
        </select>
        <button class="btn" onclick="testLed('ledError')">测试</button>
      </div>
    </div>
  </div>
  <div id="ioTestMsg" class="msg" style="margin-top:6px"></div>
  <p class="hint">点击「测试」立即按上方所选灯光与亮度预览 4 秒（无需先保存，到时自动恢复正常状态）。日常状态：联网待机常亮，配网热点快闪；打印完成或报错时按所选灯光效果显示（错误优先于完成）。亮度通过 PWM 调节，同时作用于常亮、呼吸与快闪。</p>
</div>

<div class="card">
  <div class="cardTitle">蜂鸣器 <small>打印完成 / 报错提示音 · 可测试</small></div>
  <label class="check"><input type="checkbox" id="buzzerOn"> 蜂鸣器提示开关</label>
  <div class="btns" style="margin-top:10px">
    <button class="btn" onclick="testBuzzer('finish')">测试完成音（响 3 声）</button>
    <button class="btn" onclick="testBuzzer('error')">测试报错音（长响 3 秒）</button>
  </div>
  <p class="hint">打印完成：响 3 声（共 3 秒）；打印报错 / 失败：长响 3 秒。测试按钮不受上方开关影响，可直接试听。蜂鸣器默认高电平响（有源蜂鸣器；若模块为低电平触发可在 config.h 修改 BUZZER_ON / BUZZER_OFF）。</p>
</div>

<button class="btn primary big" id="btnSave" onclick="saveIo()">保存 IO 设置</button>
<div id="saveMsg" class="msg" style="margin:-4px 0 12px"></div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var filledIo = false;

function buildPinOptions(chip) {
  var isS3 = String(chip || '').indexOf('S3') >= 0;
  var max = isS3 ? 48 : 21;
  var html = '';
  for (var p = 0; p <= max; p++) {
    if (isS3 && p >= 22 && p <= 25) continue;   // ESP32-S3 无 GPIO22~25
    html += '<option value="' + p + '">GPIO' + p + '</option>';
  }
  $('ioBtn').innerHTML = html;
  $('ioLed').innerHTML = html;
  $('ioBuz').innerHTML = html;
}

function fillIo(c, chip) {
  c = c || {};
  buildPinOptions(chip);
  $('ioBtn').value = (c.ioBtnPin === undefined ? 4 : c.ioBtnPin);
  $('ioLed').value = (c.ioLedPin === undefined ? 2 : c.ioLedPin);
  $('ioBuz').value = (c.ioBuzzerPin === undefined ? 5 : c.ioBuzzerPin);
  $('ledActive').value = (c.ledActiveLow === undefined ? 0 : c.ledActiveLow);
  $('ledBri').value = (c.ledBrightness === undefined ? 100 : c.ledBrightness);
  $('ledBriVal').textContent = $('ledBri').value;
  $('ledFinish').value = (c.ledFinish === undefined ? 1 : c.ledFinish);
  $('ledError').value = (c.ledError === undefined ? 3 : c.ledError);
  $('buzzerOn').checked = !!c.buzzerOn;
}

function refreshIo() {
  api('/api/status').then(function (d) {
    updateHeader(d);
    if (d.wifi && d.wifi.apSsid && $('apSsidIo')) $('apSsidIo').textContent = d.wifi.apSsid;
    if (!filledIo) {
      fillIo(d.config, d.chip);
      filledIo = true;
    }
  }).catch(function () { setPill($('pillWifi'), '设备离线，正在重连...', 'bad'); });
}

function saveIo() {
  var msg = $('saveMsg');
  var body = {
    ioBtnPin: Number($('ioBtn').value),
    ioLedPin: Number($('ioLed').value),
    ioBuzzerPin: Number($('ioBuz').value),
    ledActiveLow: Number($('ledActive').value),
    ledBrightness: Number($('ledBri').value),
    ledFinish: Number($('ledFinish').value),
    ledError: Number($('ledError').value),
    buzzerOn: $('buzzerOn').checked
  };
  var btn = $('btnSave');
  btn.disabled = true;
  msg.textContent = '正在保存...';
  msg.className = 'msg';
  api('/api/io', body).then(function (r) {
    btn.disabled = false;
    msg.textContent = r.message || 'IO 设置已保存并立即生效';
    msg.className = 'msg ok';
    setTimeout(function () { location.reload(); }, 700);
  }).catch(function (e) {
    btn.disabled = false;
    msg.textContent = '保存失败：' + e.message;
    msg.className = 'msg bad';
  });
}

function testLed(id) {
  var msg = $('ioTestMsg');
  msg.textContent = '正在测试灯光...';
  msg.className = 'msg';
  api('/api/io/test', { led: Number($(id).value), brightness: Number($('ledBri').value), durationMs: 4000 }).then(function (r) {
    msg.textContent = r.message || '灯光测试已开始（4 秒后自动恢复）';
    msg.className = 'msg ok';
  }).catch(function (e) {
    msg.textContent = '测试失败：' + e.message;
    msg.className = 'msg bad';
  });
}

function testBuzzer(kind) {
  var msg = $('ioTestMsg');
  api('/api/io/test', { buzzer: kind }).then(function (r) {
    msg.textContent = r.message || '蜂鸣器测试已开始';
    msg.className = 'msg ok';
  }).catch(function (e) {
    msg.textContent = '测试失败：' + e.message;
    msg.className = 'msg bad';
  });
}

refreshIo();
setInterval(refreshIo, 2000);
</script>
</body>
</html>
)HTML";

// ============================ 页面 5：固件更新 ============================
static const char PAGE_OTA[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BambuHelper 中文版 · 固件更新</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">
    <div class="logo">BH</div>
    <div><h1>BambuHelper 中文版</h1><small id="fwver">固件加载中...</small></div>
  </div>
  <div class="pills">
    <span id="pillWifi" class="pill">WiFi：检测中...</span>
    <span id="pillPrinter" class="pill">打印机：检测中...</span>
  </div>
</header>

<nav class="tabs">
  <a class="tab" href="/">实时监控</a>
  <a class="tab" href="/bind">打印机绑定</a>
  <a class="tab" href="/wifi">WiFi 配置</a>
  <a class="tab" href="/display">屏幕显示</a>
  <a class="tab" href="/io">IO 接口</a>
  <a class="tab active" href="/ota">固件更新</a>
</nav>

<main>
<div class="card">
  <div class="cardTitle">当前固件</div>
  <div class="kv">
    <div>固件名称</div><div>BambuHelper 中文版</div>
    <div>固件版本</div><div id="otaFw">--</div>
    <div>芯片型号</div><div id="otaChip">--</div>
    <div>运行时间</div><div id="otaUp">--</div>
  </div>
</div>

<div class="card">
  <div class="cardTitle">在线自动检测升级 <small>自动检测新版本并一键升级</small></div>
  <div class="kv">
    <div>当前版本</div><div id="autoCur">--</div>
    <div>仓库最新版本</div><div id="autoLatest">--</div>
    <div>更新说明</div><div id="autoNotes">--</div>
    <div>检测 / 升级状态</div><div id="autoMsg">--</div>
  </div>
  <label class="check"><input type="checkbox" id="autoOtaChk" onchange="toggleAutoOta(this.checked)"> 自动检测并升级固件（每 6 小时检测一次，发现新版本自动下载升级并重启）</label>
  <div class="btns" style="margin-top:10px">
    <button class="btn primary" id="btnCheckOta" onclick="checkOta()">检查更新</button>
    <button class="btn" id="btnUpgradeOta" onclick="upgradeOta()">立即升级</button>
  </div>
  <div class="progress" style="margin-top:12px"><div id="autoBar" class="bar" style="width:0"></div></div>
  <div class="progressMeta"><span id="autoPct">空闲</span><span id="autoPct2"></span></div>
  <p class="hint">设备每 6 小时自动从云端检测一次新版本（多线路自动回退），发现更高版本时自动下载对应芯片的固件并写入备用分区，完成后自动重启；也可以点击「检查更新」「立即升级」手动操作。升级过程中请保持供电。</p>
</div>

<div class="card">
  <div class="cardTitle">本地上传固件更新 <small>选择 .bin 应用固件后点击更新</small></div>
  <div class="row">
    <input type="file" id="otaFile" accept=".bin" onchange="filePicked()">
  </div>
  <div class="progress" style="margin-top:12px"><div id="otaBar" class="bar" style="width:0"></div></div>
  <div class="progressMeta"><span id="otaPct">等待选择固件</span><span id="otaSize"></span></div>
  <div class="btns" style="margin-top:10px">
    <button class="btn primary" id="btnOtaUpload" onclick="startUpload()">开始上传并更新</button>
  </div>
  <p class="hint">请上传 PlatformIO 编译生成的 <b>firmware.bin</b>（应用固件），不要上传 firmware.factory.bin 合并包。更新过程中请保持供电，不要断电；上传完成后设备会自动校验并重启。</p>
</div>

<div class="card">
  <div class="cardTitle">在线固件更新 <small>从网络地址下载 .bin 并更新</small></div>
  <label>固件地址（http:// 或 https://）</label>
  <input type="text" id="otaUrl" maxlength="255" placeholder="例如 http://192.168.1.10/BambuHelper-CN-v0.2-esp32s3.bin">
  <div class="progress" style="margin-top:12px"><div id="urlBar" class="bar" style="width:0"></div></div>
  <div class="progressMeta"><span id="urlMsg">等待开始</span><span id="urlPct"></span></div>
  <div class="btns" style="margin-top:10px">
    <button class="btn primary" id="btnOtaUrl" onclick="startUrl()">开始在线更新</button>
  </div>
  <p class="hint">设备会下载该地址的固件并写入备用分区，成功后自动重启。需要设备与固件地址网络互通（可在电脑上临时开启 HTTP 服务，或使用局域网内的文件服务器地址）。</p>
</div>

<div class="card">
  <div class="cardTitle">系统操作</div>
  <div class="btns">
    <button class="btn" onclick="doReboot()">重启设备</button>
    <button class="btn danger" onclick="doReset()">恢复出厂设置</button>
  </div>
  <p class="hint">恢复出厂设置会清除 WiFi、屏幕配置与全部打印机绑定，并重新开启配网热点。</p>
</div>
</main>

<footer>BambuHelper 中文版 · 本地配置门户 · 所有配置与账号信息仅保存在设备本地</footer>
</div>
<script src="/app.js"></script>
<script>
var otaBusy = false;
var urlTimer = null;
var autoPollTimer = null;

function refreshOta() {
  api('/api/status').then(function (d) {
    updateHeader(d);
    $('otaFw').textContent = 'v' + (d.fw || '--');
    $('otaChip').textContent = d.chip || '--';
    $('otaUp').textContent = fmtUptime(d.uptime);
    renderAutoOta(d.ota);
  }).catch(function () { setPill($('pillWifi'), '设备离线，正在重连...', 'bad'); });
}

function renderAutoOta(o) {
  if (!o) return;
  $('autoCur').textContent = 'v' + (o.current || '');
  $('autoLatest').textContent = o.latest ? ('v' + o.latest) : (o.checked ? '--' : '尚未检测');
  $('autoNotes').textContent = o.notes ? o.notes : (o.hasNew ? '（无说明）' : '--');
  if (o.upgrading) {
    $('autoMsg').textContent = '正在升级：' + (o.msg || '下载固件中...');
    $('autoBar').style.width = Math.max(0, Math.min(100, Number(o.progress) || 0)) + '%';
    $('autoPct').textContent = '升级中 ' + (Number(o.progress) || 0) + '%';
    startAutoPoll();
  } else if (o.busy) {
    $('autoMsg').textContent = '正在检查更新...';
  } else if (o.hasNew) {
    $('autoMsg').textContent = '发现新版本 v' + o.latest + (o.auto ? '，将自动升级（也可点击「立即升级」）' : '，可点击「立即升级」');
  } else if (o.error) {
    $('autoMsg').textContent = '检测失败：' + o.error + '（可点击「检查更新」重试）';
  } else if (o.checked) {
    $('autoMsg').textContent = '已是最新版本' + (o.lastCheckAgo >= 0 ? '（' + o.lastCheckAgo + ' 秒前检测）' : '');
  } else {
    $('autoMsg').textContent = o.msg || '尚未检查更新';
  }
  if ($('autoOtaChk').checked !== !!o.auto) $('autoOtaChk').checked = !!o.auto;
  $('btnUpgradeOta').disabled = !o.hasNew || !!o.upgrading;
}

function startAutoPoll() {
  if (autoPollTimer) return;
  autoPollTimer = setInterval(function () {
    api('/api/status').then(function (d) {
      if (d && d.ota) renderAutoOta(d.ota);
    }).catch(function () { /* 升级成功设备正在重启，忽略 */ });
  }, 1000);
}

function checkOta() {
  var btn = $('btnCheckOta');
  btn.disabled = true;
  $('autoMsg').textContent = '正在检查 GitHub 仓库最新版本，请稍候...';
  api('/api/ota/check', {}).then(function (r) {
    btn.disabled = false;
    $('autoLatest').textContent = r.latest ? ('v' + r.latest) : '--';
    $('autoNotes').textContent = r.notes ? r.notes : '--';
    $('autoMsg').textContent = r.message || '检查完成';
    refreshOta();
  }).catch(function (e) {
    btn.disabled = false;
    $('autoMsg').textContent = '检查失败：' + e.message;
  });
}

function upgradeOta() {
  if (!confirm('确定立即下载新版本固件并升级吗？升级过程中请不要断电。')) return;
  api('/api/ota/upgrade', {}).then(function (r) {
    $('autoMsg').textContent = r.message || '已开始升级...';
    startAutoPoll();
  }).catch(function (e) {
    $('autoMsg').textContent = '启动升级失败：' + e.message;
  });
}

function toggleAutoOta(on) {
  api('/api/ota/auto', { enabled: !!on }).then(function (r) {
    $('autoMsg').textContent = r.message || '已保存';
  }).catch(function (e) {
    $('autoMsg').textContent = '保存失败：' + e.message;
    $('autoOtaChk').checked = !on;
  });
}

function setBar(barId, pct, text, pctId) {
  $(barId).style.width = Math.max(0, Math.min(100, pct)) + '%';
  $(pctId).textContent = text;
}

function filePicked() {
  var f = $('otaFile').files[0];
  if (!f) {
    $('otaPct').textContent = '等待选择固件';
    $('otaSize').textContent = '';
    $('otaBar').style.width = '0';
    return;
  }
  $('otaPct').textContent = '已选择：' + f.name;
  $('otaSize').textContent = (f.size / 1048576).toFixed(2) + ' MB';
  $('otaBar').style.width = '0';
}

function startUpload() {
  if (otaBusy) return;
  var f = $('otaFile').files[0];
  if (!f) { alert('请先选择固件文件（firmware.bin）'); return; }
  if (!/\.bin$/i.test(f.name)) { alert('请选择 .bin 固件文件'); return; }
  if (!confirm('确定开始更新固件吗？更新过程中请不要断电。')) return;
  otaBusy = true;
  $('btnOtaUpload').disabled = true;
  var fd = new FormData();
  fd.append('firmware', f, f.name);
  var xhr = new XMLHttpRequest();
  xhr.open('POST', '/api/ota', true);
  xhr.upload.onprogress = function (e) {
    if (!e.lengthComputable) return;
    var p = Math.min(99, Math.round(e.loaded * 100 / e.total));
    $('otaBar').style.width = p + '%';
    $('otaPct').textContent = '正在上传固件 ' + p + '% ...';
  };
  xhr.onload = function () {
    var d = null;
    try { d = JSON.parse(xhr.responseText); } catch (e) { d = null; }
    if (xhr.status === 200 && d && d.ok) {
      $('otaBar').style.width = '100%';
      $('otaPct').textContent = '固件校验通过，设备正在重启...';
      pollBack(function () { location.reload(); }, function () {
        $('otaPct').textContent = '等待设备重启超时，请手动刷新页面';
        otaBusy = false;
        $('btnOtaUpload').disabled = false;
      });
    } else {
      otaBusy = false;
      $('btnOtaUpload').disabled = false;
      $('otaBar').style.width = '0';
      $('otaPct').textContent = '更新失败：' + ((d && d.error) ? d.error : ('HTTP ' + xhr.status));
    }
  };
  xhr.onerror = function () {
    otaBusy = false;
    $('btnOtaUpload').disabled = false;
    $('otaBar').style.width = '0';
    $('otaPct').textContent = '上传失败：连接中断';
  };
  $('otaBar').style.width = '0';
  $('otaPct').textContent = '正在上传固件...';
  xhr.send(fd);
}

function startUrl() {
  if (otaBusy) return;
  var url = trim($('otaUrl').value);
  if (!/^https?:\/\/.+/i.test(url)) { alert('请输入以 http:// 或 https:// 开头的固件地址'); return; }
  if (!confirm('确定从该地址下载固件并更新吗？')) return;
  otaBusy = true;
  $('btnOtaUrl').disabled = true;
  $('urlBar').style.width = '0';
  $('urlMsg').textContent = '正在连接...';
  $('urlPct').textContent = '';
  api('/api/ota/url', { url: url }).then(function () {
    urlTimer = setInterval(function () {
      api('/api/ota/progress').then(function (d) {
        var pct = Number(d.progress) || 0;
        $('urlBar').style.width = pct + '%';
        $('urlMsg').textContent = d.msg || '下载中...';
        $('urlPct').textContent = d.running ? (pct + '%') : '';
        if (d.done) {
          clearInterval(urlTimer);
          urlTimer = null;
          $('urlBar').style.width = '100%';
          $('urlMsg').textContent = d.msg || '更新成功，设备正在重启...';
          pollBack(function () { location.reload(); }, function () {
            $('urlMsg').textContent = '等待设备重启超时，请手动刷新页面';
            otaBusy = false;
            $('btnOtaUrl').disabled = false;
          });
        } else if (d.failed) {
          clearInterval(urlTimer);
          urlTimer = null;
          $('urlMsg').textContent = '更新失败：' + (d.msg || '未知错误');
          $('urlPct').textContent = '';
          otaBusy = false;
          $('btnOtaUrl').disabled = false;
        }
      }).catch(function () { /* 设备可能在下载或重启中，继续轮询 */ });
    }, 800);
  }).catch(function (e) {
    $('urlMsg').textContent = '启动失败：' + e.message;
    otaBusy = false;
    $('btnOtaUrl').disabled = false;
  });
}

function doReboot() {
  if (!confirm('确定要重启设备吗？')) return;
  api('/api/reboot', {}).catch(function () {});
  alert('设备正在重启，请稍候...');
  pollBack(function () { location.reload(); }, function () { location.reload(); }, 20);
}

function doReset() {
  if (!confirm('确定要恢复出厂设置吗？所有配置和打印机绑定将被清除，设备会重新开启配网热点。')) return;
  api('/api/reset', {}).catch(function () {});
  alert('已恢复出厂设置，设备正在重启。请连接热点 BambuHelper-CN-XXXX 后访问 192.168.4.1');
  setTimeout(function () { location.reload(); }, 6000);
}

refreshOta();
setInterval(refreshOta, 3000);
</script>
</body>
</html>
)HTML";
