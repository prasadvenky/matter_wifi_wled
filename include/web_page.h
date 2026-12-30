/*
 * Matter WiFi WLED Bridge - Web UI Page
 *
 * The single page served at "/". Everything is inline, because the page also has
 * to work in the setup network, where there is no internet access.
 *
 * Two kinds of requests are made:
 * - to the bridge (/api/...): list of lights, status, pairing, WiFi, firmware
 * - straight to the lamps (http://<lamp>/json/...): on/off, brightness, colors,
 *   effects, presets and the sleep timer. WLED allows this from any page. The
 *   bridge reads the lamps every few seconds, so Matter apps follow along.
 *
 * Favorites and room photos are kept in the browser, scenes made with "New scene"
 * are saved as presets on the lamps, and rooms are part of the bridge's config.
 *
 * To work on this page without a bridge: python3 tools/preview_ui.py
 *
 * Many of the icons are, or are based on, Google's Material Icons, licensed under
 * the Apache License 2.0 (https://www.apache.org/licenses/LICENSE-2.0). Some were
 * changed or redrawn. The room and scene pictures were drawn for this project.
 */

#pragma once

#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#1d1b1e">
<meta name="mobile-web-app-capable" content="yes">
<title>Matter WLED Bridge</title>
<link rel="icon" type="image/svg+xml" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 32 32'%3E%3Crect width='32' height='32' rx='8' fill='%237b0091'/%3E%3Cpath d='M18 4L8 18h6l-2 10 10-14h-6z' fill='%23fff'/%3E%3C/svg%3E">
<style>
:root { --bg:#1d1b1e; --pane:#231b24; --nav:#2b1d2c; --card:#2d272f; --line:#8f8791; --ink:#ece6ec;
        --dim:#c9c0ca; --purple:#7b0091; --switch:#9a25ae; --blue:#0059c7; --bad:#ffb4ab; color-scheme:dark; }
* { box-sizing:border-box; margin:0; padding:0; }
[hidden] { display:none !important; }
html, body { height:100%; }
body { font:400 15px/1.4 Roboto, system-ui, -apple-system, 'Segoe UI', sans-serif; background:var(--bg);
       color:var(--ink); display:flex; flex-direction:column; overflow:hidden;
       -webkit-tap-highlight-color:transparent; }
button, input, select { font:inherit; color:inherit; }
button { background:none; border:0; cursor:pointer; }
a { color:#d9b3ff; }
svg { width:24px; height:24px; fill:currentColor; display:block; flex:none; }
:focus-visible { outline:2px solid #fff; outline-offset:2px; }
.icon-btn { width:48px; height:48px; display:grid; place-items:center; border-radius:50%; flex:none; }

/* Switch */
.sw { position:relative; width:52px; height:32px; flex:none; display:block; }
.sw input { position:absolute; inset:-8px 0; width:100%; height:48px; opacity:0; cursor:pointer; z-index:1; }
.sw i { position:absolute; inset:0; border-radius:16px; background:#0005; border:2px solid var(--line); transition:background .15s; }
.sw i::after { content:""; position:absolute; left:6px; top:6px; width:16px; height:16px; border-radius:50%;
               background:var(--dim); transition:all .15s; }
.sw input:checked + i { background:var(--switch); border-color:transparent; }
.sw input:checked + i::after { left:22px; top:2px; width:24px; height:24px; background:#fff; }
.sw input:focus-visible + i { outline:2px solid #fff; outline-offset:2px; }
.sw input:disabled { cursor:default; }
.sw input:disabled + i { opacity:.4; }

/* Slider */
.sl { -webkit-appearance:none; appearance:none; display:block; width:100%; height:32px; background:none; cursor:pointer;
      --v:50%; --c:#fff; }
.sl::-webkit-slider-runnable-track { height:4px; border-radius:2px;
      background:var(--track, linear-gradient(90deg, var(--c) var(--v), color-mix(in srgb, var(--c) 50%, transparent) var(--v))); }
.sl::-moz-range-track { height:4px; border-radius:2px;
      background:var(--track, linear-gradient(90deg, var(--c) var(--v), color-mix(in srgb, var(--c) 50%, transparent) var(--v))); }
.sl::-webkit-slider-thumb { -webkit-appearance:none; width:20px; height:20px; margin-top:-8px; border-radius:50%;
      background:var(--c); border:0; box-shadow:0 1px 3px #0006; }
.sl::-moz-range-thumb { width:20px; height:20px; border-radius:50%; background:var(--c); border:0; box-shadow:0 1px 3px #0006; }
.sl.color { --c:#fff; }
.sl.color::-webkit-slider-runnable-track { height:12px; border-radius:6px; }
.sl.color::-moz-range-track { height:12px; border-radius:6px; }
.sl.color::-webkit-slider-thumb { margin-top:-6px; width:24px; height:24px; border:3px solid #fff; background:var(--thumb,#fff); }
.sl.color::-moz-range-thumb { width:18px; height:18px; border:3px solid #fff; background:var(--thumb,#fff); }
.sl:disabled { opacity:.4; cursor:default; }

/* Pages */
main { flex:1; min-height:0; position:relative; }
.page { position:absolute; inset:0; display:none; overflow-y:auto; }
body[data-tab=home] #home, body[data-tab=devices] #devices, body[data-tab=entertainment] #entertainment,
body[data-tab=automation] #automation, body[data-tab=settings] #settings { display:block; }
body[data-tab=home] #home { display:grid; grid-template-columns:1fr; overflow:hidden; }
.pane { overflow-y:auto; min-height:0; height:100%; position:relative; }
.pane, .page { scrollbar-width:thin; scrollbar-color:#6b616d transparent; }
.top { height:64px; display:grid; grid-template-columns:1fr auto 1fr; align-items:center; padding:0 16px;
       padding-top:env(safe-area-inset-top); box-sizing:content-box; }
.top h1 { font-size:22px; font-weight:400; grid-column:2; }
.top .sw { justify-self:end; }
#listPane { padding:0 8px 88px; }
#listPane .top { padding-left:8px; padding-right:8px; }
#roomPane { background:var(--pane); display:none; padding-bottom:88px; }
body.detail #roomPane { display:block; }
body.detail #listPane { display:none; }
.fab { position:absolute; right:16px; bottom:16px; height:56px; min-width:56px; border-radius:16px; background:var(--blue);
       color:#fff; display:flex; align-items:center; justify-content:center; gap:12px; font-weight:500; z-index:5;
       box-shadow:0 3px 8px #0008; }
.fab.wide { padding:0 20px 0 16px; }
#addFab { right:16px; }
#sceneFab { display:none; }
body.detail[data-tab=home] #sceneFab.on { display:flex; }
body.detail[data-tab=home] #addFab { display:none; }
body:not([data-tab=home]):not([data-tab=devices]) #addFab { display:none; }

/* All / Favorites */
.seg { display:grid; grid-auto-flow:column; grid-auto-columns:1fr; height:40px; border:1px solid var(--line); border-radius:20px;
       overflow:hidden; margin-bottom:12px; }
.seg button { font-weight:500; display:flex; align-items:center; justify-content:center; gap:8px; }
.seg button + button { border-left:1px solid var(--line); }
.seg svg { width:18px; height:18px; display:none; }
.seg [aria-pressed=true] { background:var(--purple); color:#fff; }
.seg [aria-pressed=true] svg { display:block; }
.seg button:focus-visible { outline-offset:-4px; }

/* Room cards */
.room { position:relative; min-height:100px; border-radius:12px; margin-bottom:8px; padding:12px 14px 0 16px; background:var(--card);
        color:var(--dim); display:grid; grid-template-columns:24px 1fr auto; column-gap:16px; align-content:start; }
.room.lit { color:#fff; text-shadow:0 1px 2px #0005; }
.room.lit.dark { color:#1c1400; text-shadow:none; }
.room > svg { margin-top:8px; }
.room .name { text-align:left; font-size:16px; letter-spacing:.2px; line-height:22px; display:block; width:100%;
              overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
.room .name::after { content:""; position:absolute; inset:0; border-radius:12px; }
.room .name:focus-visible { outline:0; }
.room .name:focus-visible::after { outline:2px solid #fff; outline-offset:-2px; }
.room .kinds { display:flex; gap:1px; height:20px; overflow:hidden; font-size:12px; line-height:20px; white-space:nowrap; }
.room .kinds svg { width:18px; height:18px; }
.room .sw { margin-top:4px; }
.room .sw, .room .sl { z-index:1; }
.room .sl { position:relative; grid-column:1/-1; margin-top:7px; }
.room.lit.dark .sl { --c:#1c1400; }
.room.off .sl { opacity:.45; }
.room[aria-current=true]::before { content:""; position:absolute; left:-8px; top:20px; bottom:20px; width:4px; border-radius:0 4px 4px 0;
        background:#fff; display:none; }

/* Room header */
.hero { position:relative; height:183px; padding-top:env(safe-area-inset-top); box-sizing:content-box; overflow:hidden;
        color:#fff; border-bottom:1px solid #4a424c; }
.hero .art { position:absolute; inset:0; background:#2b2024 center/cover; }
.hero .art svg { width:100%; height:100%; }
.hero .art::after { content:""; position:absolute; inset:0; background:linear-gradient(#0006, #0002 40%, #0007); }
.hero > :not(.art) { position:relative; }
.hero .bar { display:flex; align-items:center; padding:32px 4px 0 16px; text-shadow:0 1px 3px #000a; }
.hero h2 { font-size:22px; font-weight:400; flex:1; min-width:0; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
.hero .sw { margin-right:8px; }
.hero .sl { width:calc(100% - 64px); margin:0 24px 0 40px; }
#backBtn { margin-left:-12px; }
.tabs { display:grid; grid-template-columns:repeat(3,1fr); position:absolute !important; left:0; right:0; bottom:0; }
.tabs button { height:48px; display:grid; place-items:center; border-bottom:3px solid transparent; }
.tabs [aria-selected=true] { border-color:#fff; }
.tabs button:focus-visible { outline-offset:-4px; }
#sleepBtn.on { color:#ffd98a; }

/* Tiles: scenes and effects */
.grid { display:grid; grid-template-columns:repeat(auto-fill, minmax(148px,1fr)); gap:8px; padding:8px; }
.tile { position:relative; height:60px; border-radius:12px; display:flex; align-items:center; color:#fff; background:var(--card); }
.tile.dark { color:#16110a; }
.tile .go { position:absolute; inset:0; border-radius:12px; display:flex; align-items:center; text-align:left; font-size:13px;
            line-height:16px; width:100%; padding-right:10px; }
.tile .pic { width:60px; height:60px; border-radius:12px; overflow:hidden; display:grid; place-items:center; flex:none; margin-right:8px; }
.tile .pic svg { width:28px; height:28px; }
.tile .pic svg.full { width:60px; height:60px; }
.tile .go span:last-child { overflow:hidden; display:-webkit-box; -webkit-line-clamp:2; -webkit-box-orient:vertical; }
.tile .more { position:absolute; right:0; top:0; width:32px; height:32px; display:grid; place-items:center; }
.tile .more svg { width:20px; height:20px; }
.tile.now { box-shadow:0 0 0 2px #fff; }
.grid.small .tile { height:48px; }
.grid.small .go { padding:0 12px; }
.sub { font-size:13px; font-weight:500; color:var(--dim); padding:12px 16px 0; }
.note { color:var(--dim); padding:16px; font-size:14px; }
.pals { display:flex; gap:8px; overflow-x:auto; padding:8px 16px 12px; scrollbar-width:thin; }
.pals button { flex:none; width:84px; font-size:11px; line-height:14px; color:var(--dim); text-align:center; }
.pals i { display:block; height:32px; border-radius:8px; margin-bottom:4px; background:#555; }
.pals [aria-pressed=true] { color:#fff; }
.pals [aria-pressed=true] i { box-shadow:0 0 0 2px var(--pane), 0 0 0 4px #fff; }
.pals { padding-top:10px; }
.pair { display:grid; grid-template-columns:72px 1fr; align-items:center; gap:12px; padding:0 16px; font-size:13px; color:var(--dim); }

/* Cards on the other pages, and lamps in a room */
.cols { display:grid; grid-template-columns:repeat(auto-fit, minmax(min(300px,100%),1fr)); gap:12px; padding:8px 16px 96px; align-items:start; }
.box { background:var(--card); border-radius:12px; padding:16px; min-width:0; }
.box h3 { font-size:16px; font-weight:500; margin-bottom:8px; }
.box p { font-size:14px; color:var(--dim); margin-bottom:12px; }
.box p:last-child { margin-bottom:0; }
.lamp { margin:8px; }
.lampHead { display:flex; align-items:center; gap:12px; }
.lampHead > div { flex:1; min-width:0; }
.lampHead b { font-weight:500; display:block; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
.lampHead small { color:var(--dim); font-size:12px; display:block; overflow:hidden; text-overflow:ellipsis; }
.dot { width:36px; height:36px; border-radius:50%; background:#444; flex:none; display:grid; place-items:center; }
.dot svg { width:20px; height:20px; }
.chips { display:flex; flex-wrap:wrap; gap:8px; margin:8px 0; }
.chip { height:32px; padding:0 14px; border-radius:8px; border:1px solid var(--line); font-size:13px; font-weight:500; }
.chip[aria-pressed=true] { background:var(--purple); border-color:var(--purple); color:#fff; }
.lamp label.cap { font-size:12px; color:var(--dim); display:block; margin-top:4px; }
.btn { height:40px; padding:0 20px; border-radius:20px; font-weight:500; font-size:14px; background:#4a3b4d; color:#fff;
       display:inline-flex; align-items:center; text-decoration:none; }
.btn.main { background:var(--blue); }
.btn.bad { background:#93000a; }
.btn:disabled { opacity:.5; cursor:default; }
.row { display:flex; flex-wrap:wrap; gap:8px; }
.kv { display:grid; grid-template-columns:auto 1fr; gap:4px 16px; font-size:14px; }
.kv dt { color:var(--dim); }
.kv dd { text-align:right; overflow-wrap:anywhere; }
.code { font:500 22px/1.3 ui-monospace, Menlo, Consolas, monospace; letter-spacing:2px; }
.notice { background:#5a3f00; border-radius:12px; padding:12px 16px; margin:0 0 12px; font-size:14px; display:flex; gap:12px;
          align-items:center; flex-wrap:wrap; }
.notice span { flex:1 1 200px; }
#settings .notice, #devices .notice { margin:8px 16px 4px; }
.field { display:block; margin-bottom:12px; font-size:13px; color:var(--dim); }
.field input, .field select, .find { width:100%; height:48px; margin-top:4px; padding:0 12px; font-size:16px; color:var(--ink);
       background:#1d171e; border:1px solid var(--line); border-radius:8px; }
.field input[type=file] { padding:10px 12px; font-size:14px; }
.find { margin:8px 16px 0; width:calc(100% - 32px); display:block; }
.two { display:grid; grid-template-columns:1fr 1fr; gap:12px; }
.check { display:flex; align-items:center; gap:8px; font-size:14px; color:var(--dim); margin-bottom:12px; }
.check input { width:18px; height:18px; accent-color:var(--switch); }
#logOutput { background:#120e13; color:#c8e6c0; font:12px/1.5 ui-monospace, Menlo, Consolas, monospace; border-radius:8px; padding:10px;
       height:240px; overflow:auto; white-space:pre; margin-top:12px; }
.meter { height:8px; border-radius:4px; background:#0006; overflow:hidden; margin:12px 0 4px; }
.meter i { display:block; height:100%; width:0; background:#a8c7ff; transition:width .3s; }

/* Bottom navigation */
nav { background:var(--nav); display:grid; grid-template-columns:repeat(5,1fr); flex:none; padding-bottom:env(safe-area-inset-bottom); }
nav a { height:80px; padding-top:12px; text-align:center; font-size:12px; font-weight:500; letter-spacing:.3px; color:#cdbfce;
        text-decoration:none; min-width:0; }
nav a svg { margin:4px auto; }
nav a i { display:block; width:64px; max-width:100%; height:32px; border-radius:16px; margin:0 auto 4px; overflow:hidden; }
nav a[aria-current=page] { color:#fff; }
nav a[aria-current=page] i { background:var(--blue); }
nav a:focus-visible { outline-offset:-4px; }

/* Dialogs, menus, messages */
dialog { margin:auto; border:0; border-radius:24px; background:#352c37; color:var(--ink); padding:24px; width:min(440px, calc(100vw - 32px));
         max-height:calc(100dvh - 48px); overflow-y:auto; }
dialog::backdrop { background:#000a; }
dialog h3 { font-size:20px; font-weight:400; margin-bottom:12px; }
dialog p { color:var(--dim); font-size:14px; margin-bottom:16px; }
dialog .row { justify-content:flex-end; margin-top:16px; }
dialog .chips { margin:0 0 8px; }
.found { display:block; width:100%; text-align:left; background:#1d171e; border:2px solid transparent; border-radius:12px;
         padding:10px 12px; margin-top:8px; font-size:13px; color:var(--dim); }
.found b { display:block; font-weight:500; font-size:14px; color:var(--ink); }
.found[aria-pressed=true] { border-color:#c58bd3; }
#menu { position:fixed; z-index:20; min-width:180px; max-width:280px; background:#3b303d; border-radius:8px; padding:8px 0;
        box-shadow:0 6px 20px #000a; }
#menu button { display:block; width:100%; min-height:44px; text-align:left; padding:8px 16px; font-size:14px; }
#menu button:hover, #menu button:focus-visible { background:#fff2; outline:0; }
#menu .bad { color:var(--bad); }
#toast { position:fixed; left:50%; bottom:100px; transform:translateX(-50%); background:#ece6ec; color:#241b26; border-radius:8px;
         padding:12px 16px; font-size:14px; z-index:30; opacity:0; pointer-events:none; transition:opacity .2s; width:max-content;
         max-width:calc(100vw - 32px); }
#toast.on { opacity:1; }

@media (max-width:420px) { nav a { font-size:11px; letter-spacing:0; } }
@media (min-width:640px) {
  body[data-tab=home] #home { grid-template-columns:minmax(300px,1fr) minmax(320px,1fr); }
  #listPane, body.detail #listPane, #roomPane, body.detail #roomPane { display:block; }
  #backBtn { display:none; }
  body[data-tab=home] #sceneFab.on { display:flex; }
  body[data-tab=home] #addFab, body.detail[data-tab=home] #addFab { display:flex; right:auto; left:calc(50% - 72px); }
  .room[aria-current=true]::before { display:block; }
}
@media (min-width:1000px) {
  body[data-tab=home] #home { grid-template-columns:400px 1fr; }
  body[data-tab=home] #addFab, body.detail[data-tab=home] #addFab { left:328px; }
  .grid { grid-template-columns:repeat(auto-fill, minmax(180px,1fr)); }
  .hero { height:220px; }
  .hero .bar { padding-top:44px; }
  .hero .sl { margin-top:6px; }
  .lamp { max-width:640px; }
}
@media (prefers-reduced-motion:reduce) { * { transition:none !important; } }
</style>
</head>
<body data-tab="home">

<main>
  <section id="home" class="page" aria-label="Home">
    <div class="pane" id="listPane">
      <header class="top"><h1>Home</h1>
        <label class="sw"><input type="checkbox" role="switch" id="allSwitch" aria-label="All lights"><i></i></label></header>
      <div class="notice restartNotice" hidden><span>Changes are saved. Matter apps see them after a restart. Your lamps stay as they are.</span>
        <button class="btn" data-do="restart">Restart</button></div>
      <div class="seg" id="filter">
        <button data-fav="0" aria-pressed="true"><svg viewBox="0 0 24 24"><path d="M9 16.2 4.8 12l-1.4 1.4L9 19 21 7l-1.4-1.4z"/></svg>All</button>
        <button data-fav="1" aria-pressed="false"><svg viewBox="0 0 24 24"><path d="M9 16.2 4.8 12l-1.4 1.4L9 19 21 7l-1.4-1.4z"/></svg>Favorites</button>
      </div>
      <div id="roomList"><p class="note">Loading your lights…</p></div>
    </div>
    <div class="pane" id="roomPane">
      <div id="roomBody"></div>
    </div>
  </section>

  <section id="devices" class="page" aria-label="Devices">
    <header class="top"><h1>Devices</h1></header>
    <div class="notice restartNotice" hidden><span>Changes are saved. Matter apps see them after a restart. Your lamps stay as they are.</span>
      <button class="btn" data-do="restart">Restart</button></div>
    <div class="cols" id="deviceList"></div>
  </section>

  <section id="entertainment" class="page" aria-label="Entertainment">
    <header class="top"><h1>Entertainment</h1></header>
    <div id="funBody"></div>
  </section>

  <section id="automation" class="page" aria-label="Automation">
    <header class="top"><h1>Automation</h1></header>
    <div class="cols" id="autoBody"></div>
  </section>

  <section id="settings" class="page" aria-label="Settings">
    <header class="top"><h1>Settings</h1></header>
    <div class="notice restartNotice" hidden><span>Changes are saved. Matter apps see them after a restart. Your lamps stay as they are.</span>
      <button class="btn" data-do="restart">Restart</button></div>
    <div class="cols">
      <div class="box" id="wifiSetup" hidden>
        <h3>WiFi setup</h3>
        <form id="wifiForm">
          <label class="field">Network name<input id="wifiSSID" autocomplete="off" autocapitalize="none" required></label>
          <label class="field">Password<input type="password" id="wifiPass" autocomplete="off"></label>
          <button class="btn main">Connect</button>
        </form>
      </div>
      <div class="box">
        <h3>Matter WLED Bridge</h3>
        <dl class="kv">
          <dt>WiFi</dt><dd id="wifiStatus">…</dd>
          <dt>Address</dt><dd id="ipStatus">…</dd>
          <dt>Matter</dt><dd id="matterStatus">…</dd>
          <dt>Lights</dt><dd id="lightCountStatus">…</dd>
        </dl>
      </div>
      <div class="box" id="pairingCard" hidden>
        <h3>Matter pairing</h3>
        <div id="pairingOpen">
          <p>Use this code to add the bridge in Apple Home, Google Home or Alexa. Pairing stays open for 15 minutes after a restart.</p>
          <div class="code" id="pairingCode"></div>
          <div id="qrLink" style="margin-top:8px"></div>
        </div>
        <div id="pairingClosed">
          <p>Pairing is closed. Restart the bridge to open it for 15 minutes. Your lamps stay as they are.</p>
          <button class="btn" data-do="restart">Restart</button>
        </div>
        <p id="pairingDone">Paired. To use a second app as well, turn on pairing mode for this bridge in the app you already use. That app then shows a new code for the second one.</p>
      </div>
      <div class="box">
        <h3>Firmware update</h3>
        <label class="field">Firmware file (.bin)<input type="file" accept=".bin" id="otaFile"></label>
        <button class="btn" data-do="ota">Upload and install</button>
        <div id="otaProgress" hidden><div class="meter"><i id="otaBar"></i></div><p id="otaStatus" role="status"></p></div>
      </div>
      <div class="box">
        <h3>Reset</h3>
        <p>Matter reset removes the bridge from Apple Home, Google Home and Alexa. Factory reset also erases WiFi and your list of lights.</p>
        <div class="row">
          <button class="btn" data-do="restart">Restart</button>
          <button class="btn bad" data-do="matterReset">Matter reset</button>
          <button class="btn bad" data-do="factoryReset">Factory reset</button>
        </div>
      </div>
      <div class="box">
        <h3>Device logs</h3>
        <div class="row">
          <button class="btn" data-do="logs">Show logs</button>
          <button class="btn" data-do="clearLogs">Clear</button>
          <label class="check" style="margin:0"><input type="checkbox" id="logAuto">Keep updating</label>
        </div>
        <div id="logOutput" hidden></div>
      </div>
    </div>
  </section>

  <button class="fab" id="addFab" data-do="addLight" aria-label="Add a light"><svg viewBox="0 0 24 24"><path d="M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6z"/></svg></button>
  <button class="fab wide" id="sceneFab" data-do="newScene"><svg viewBox="0 0 24 24"><path d="M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6z"/></svg>New scene</button>
</main>

<nav id="nav" aria-label="Main"></nav>

<dialog id="lightDialog">
  <form id="lightForm">
    <h3 id="lightTitle">Add light</h3>
    <label class="field">Name<input id="lightName" maxlength="31" required></label>
    <label class="field">Room<input id="lightRoom" maxlength="31" list="roomNames" placeholder="Leave empty to give it its own card"></label>
    <datalist id="roomNames"></datalist>
    <label class="field">WLED address<input id="wledHost" maxlength="63" autocapitalize="none" autocomplete="off" placeholder="192.168.1.50 or wled-abcdef.local" required></label>
    <div class="two">
      <label class="field">Type<select id="lightType"><option value="RGB">RGB</option><option value="RGBW">RGBW</option>
        <option value="RGBCCT">RGBCCT (warm + cool white)</option></select></label>
      <label class="field">Port<input type="number" id="wledPort" min="1" max="65535" value="80" required></label>
    </div>
    <button type="button" class="btn" id="discoverBtn">Find lamps on my network</button>
    <div id="discoveryResults" role="status"></div>
    <div class="row"><button type="button" class="btn" data-close>Cancel</button><button class="btn main">Save</button></div>
  </form>
</dialog>

<dialog id="usageModal">
  <h3 id="usageTitle"></h3>
  <p id="usageDesc"></p>
  <p>Help make Matter WiFi WLED Bridge better by sharing anonymous hardware details like chip type and LED count. This helps us understand how the bridge is used. No personal data or network activity is ever collected.</p>
  <label class="check"><input type="checkbox" id="usageSaveChoice">Save my choice for future updates</label>
  <div class="row"><button class="btn" data-usage="0">Skip</button><button class="btn main" data-usage="1">Report update</button></div>
</dialog>

<dialog id="ask">
  <form method="dialog">
    <h3 id="askTitle"></h3><p id="askText"></p>
    <label class="field" id="askField" hidden><span id="askLabel"></span><input id="askInput" maxlength="31" autocomplete="off"></label>
    <div class="row"><button class="btn" value="" formnovalidate>Cancel</button><button class="btn main" id="askOk" value="ok"></button></div>
  </form>
</dialog>

<dialog id="sleepDialog">
  <h3>Sleep timer</h3>
  <p id="sleepText"></p>
  <div class="chips" id="sleepChips"></div>
  <div class="row"><button class="btn" id="sleepStop">Stop timer</button><button class="btn" data-close>Close</button></div>
</dialog>

<input type="file" id="photoFile" accept="image/*" hidden>
<div id="menu" role="menu" hidden></div>
<div id="toast" role="status"></div>

<script>
// ── Small helpers ───────────────────────────────────────────────────────────
const $ = (s, root = document) => root.querySelector(s);
const $$ = (s, root = document) => [...root.querySelectorAll(s)];
const esc = s => String(s ?? '').replace(/[&<>"'`]/g, c => '&#' + c.charCodeAt(0) + ';');
const clamp = (v, lo, hi) => Math.min(hi, Math.max(lo, v));
const pct = (v, lo, hi) => (100 * (v - lo) / (hi - lo)).toFixed(1) + '%';

// What only matters to this browser: favorites, photos, WLED's effect lists
const store = {
  get(key, fallback) { try { return JSON.parse(localStorage.getItem('mwled.' + key)) ?? fallback; } catch (e) { return fallback; } },
  set(key, value) {
    try {
      if (value === null) localStorage.removeItem('mwled.' + key);
      else localStorage.setItem('mwled.' + key, JSON.stringify(value));
      return true;
    } catch (e) { return false; }
  }
};

async function request(url, options = {}, timeout = 8000) {
  const stop = new AbortController();
  const timer = setTimeout(() => stop.abort(), timeout);
  try {
    const r = await fetch(url, { ...options, signal: stop.signal });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    const text = await r.text();
    try { return JSON.parse(text); } catch (e) { return text; }
  } finally { clearTimeout(timer); }
}
const post = (url, body, timeout) => request(url, {
  method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body ?? {})
}, timeout);

let toastTimer;
function toast(text) {
  $('#toast').textContent = text;
  $('#toast').classList.add('on');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => $('#toast').classList.remove('on'), 3500);
}

// Asks for a yes (resolves to true/false), or for a text if label is given (text/null)
function ask(title, text, ok, { label, value = '', bad } = {}) {
  const d = $('#ask'), input = $('#askInput');
  $('#askTitle').textContent = title;
  $('#askText').textContent = text;
  $('#askText').hidden = !text;
  $('#askField').hidden = !label;
  $('#askLabel').textContent = label || '';
  $('#askOk').textContent = ok;
  $('#askOk').className = 'btn ' + (bad ? 'bad' : 'main');
  input.value = value;
  input.required = !!label;
  d.returnValue = '';
  d.showModal();
  if (label) input.select();
  return new Promise(done => d.addEventListener('close', () => {
    const yes = d.returnValue === 'ok';
    done(label ? (yes ? input.value.trim() || null : null) : yes);
  }, { once: true }));
}

function openMenu(button, items) {
  const m = $('#menu');
  m.innerHTML = items.map((it, i) => `<button role="menuitem" data-i="${i}" class="${it.bad ? 'bad' : ''}">${esc(it.text)}</button>`).join('');
  m.hidden = false;
  const b = button.getBoundingClientRect(), h = m.offsetHeight, w = m.offsetWidth;
  m.style.left = clamp(b.right - w, 8, innerWidth - w - 8) + 'px';
  m.style.top = (b.bottom + h > innerHeight - 8 ? Math.max(8, b.top - h) : b.bottom) + 'px';
  m.onclick = e => {
    const it = items[e.target.dataset.i];
    if (!it) return;
    closeMenu();
    it.run();
  };
  m.onkeydown = e => {
    const all = $$('button', m), at = all.indexOf(document.activeElement);
    if (e.key === 'ArrowDown') all[(at + 1) % all.length].focus();
    else if (e.key === 'ArrowUp') all[(at + all.length - 1) % all.length].focus();
    else if (e.key === 'Escape') { closeMenu(); button.focus(); }
    else return;
    e.preventDefault();
  };
  $('button', m).focus();
}
const closeMenu = () => { $('#menu').hidden = true; };

// ── Icons and artwork ───────────────────────────────────────────────────────
const svg = (body, cls = '') => `<svg viewBox="0 0 24 24" class="${cls}" aria-hidden="true">${body}</svg>`;
const P = d => svg(`<path d="${d}"/>`);
const ICON = {
  home: P('M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z'),
  devices: svg('<path fill-rule="evenodd" d="M5 0h14a5 5 0 0 1 5 5v14a5 5 0 0 1-5 5H5a5 5 0 0 1-5-5V5a5 5 0 0 1 5-5zm7 7.500a4.500 4.500 0 1 0 0 9 4.500 4.500 0 0 0 0-9zm0 2a2.500 2.500 0 1 1 0 5 2.500 2.500 0 0 1 0-5zM7 3a1 1 0 1 0 0 2 1 1 0 0 0 0-2zm5 0a1 1 0 1 0 0 2 1 1 0 0 0 0-2zm5 0a1 1 0 1 0 0 2 1 1 0 0 0 0-2z"/>'),
  entertainment: P('M21.6 16.100l-1.100-7.700A4 4 0 0 0 16.500 5h-9a4 4 0 0 0-4 3.400l-1.100 7.700A2.550 2.550 0 0 0 4.900 19c.7 0 1.300-.3 1.800-.75L9 16h6l2.250 2.250c.5.5 1.100.75 1.800.75a2.550 2.550 0 0 0 2.550-2.900zM11 11H9v2H8v-2H6v-1h2V8h1v2h2zm4-1a1 1 0 1 1 0-2 1 1 0 0 1 0 2zm2 3a1 1 0 1 1 0-2 1 1 0 0 1 0 2z'),
  automation: P('M22 5.700l-4.600-3.900-1.300 1.600 4.600 3.800zM7.900 3.400L6.600 1.900 2 5.700l1.300 1.500zM12.500 8H11v6l4.750 2.850.75-1.230-4-2.370zM12 4a9 9 0 1 0 0 18 9 9 0 0 0 0-18zm0 16a7 7 0 1 1 0-14 7 7 0 0 1 0 14z'),
  settings: P('M19.140 12.940c.04-.3.06-.61.06-.94s-.02-.64-.07-.94l2.030-1.580a.49.49 0 0 0 .12-.61l-1.920-3.320a.49.49 0 0 0-.59-.22l-2.390.96a7 7 0 0 0-1.620-.94l-.36-2.540a.48.48 0 0 0-.48-.41h-3.840a.48.48 0 0 0-.47.41l-.36 2.540a7.300 7.300 0 0 0-1.620.94l-2.390-.96a.48.48 0 0 0-.59.22L2.730 8.870a.47.47 0 0 0 .12.61l2.030 1.580a6 6 0 0 0 0 1.880l-2.030 1.580a.49.49 0 0 0-.12.61l1.920 3.320c.12.22.37.29.59.22l2.390-.96c.5.38 1.030.7 1.620.94l.36 2.540c.05.24.24.41.48.41h3.840c.24 0 .44-.17.47-.41l.36-2.540a7 7 0 0 0 1.620-.94l2.390.96c.22.08.47 0 .59-.22l1.920-3.320a.47.47 0 0 0-.12-.61zM12 15.600a3.600 3.600 0 1 1 0-7.200 3.600 3.600 0 0 1 0 7.200z'),
  back: P('M20 11H7.830l5.590-5.590L12 4l-8 8 8 8 1.410-1.410L7.830 13H20z'),
  more: P('M12 8a2 2 0 1 0 0-4 2 2 0 0 0 0 4zm0 2a2 2 0 1 0 0 4 2 2 0 0 0 0-4zm0 6a2 2 0 1 0 0 4 2 2 0 0 0 0-4z'),
  sleep: svg('<path fill="none" stroke="currentColor" stroke-width="2.200" d="M2 14h5l-5 6h5.500M10 9.500h4.500l-4.500 5.500h5M17 4h4.500L17 9.500h5"/>'),
  bulbTab: P('M9 21a1 1 0 0 0 1 1h4a1 1 0 0 0 1-1v-1H9zm3-19a7 7 0 0 0-4 12.740V17a1 1 0 0 0 1 1h6a1 1 0 0 0 1-1v-2.260A7 7 0 0 0 12 2z'),
  image: P('M21 19V5a2 2 0 0 0-2-2H5a2 2 0 0 0-2 2v14c0 1.100.9 2 2 2h14a2 2 0 0 0 2-2zM8.500 13.500l2.500 3 3.500-4.500 4.500 6H5z'),
  bolt: P('M7 2v11h3v9l7-12h-4l4-8z'),
  music: P('M12 3v10.550A4 4 0 1 0 14 17V7h4V3z'),
  seat: P('M5.350 5.640a2 2 0 1 1 2.300-3.280 2 2 0 0 1-2.300 3.280zM16 19H8.930a3 3 0 0 1-2.960-2.540L4 7H2l1.990 9.760A5 5 0 0 0 8.940 21H16zm.23-4h-4.880l-1.030-4.100c1.580.89 3.280 1.540 5.150 1.220V9.990c-1.630.31-3.440-.27-4.690-1.250L9.140 7.470a2.300 2.300 0 0 0-3.610 2.170l1.350 5.920A3 3 0 0 0 9.830 18h6.850l3.820 3 1.500-1.500z'),
  book: P('M1 6c3-1.300 6.500-1.300 10 .5V20c-3.500-1.700-7-1.700-10-.5zM13 6.500l6-5V13l-6 5zM20.500 5.300c.9.1 1.700.4 2.500.7v13.500c-3-1.200-6.500-1.200-10 .5v-.7l7.500-6z'),
  search: P('M15.500 14h-.79l-.28-.27a6.500 6.500 0 1 0-.7.7l.27.28v.79l5 5L20.490 19zm-6 0a4.500 4.500 0 1 1 0-9 4.500 4.500 0 0 1 0 9z'),
  sun: svg('<circle cx="12" cy="12" r="5.500"/><path fill="none" stroke="currentColor" stroke-width="2" d="M12 .8v3M12 20.200v3M.8 12h3M20.200 12h3M4 4l2 2M18 18l2 2M4 20l2-2M18 6l2-2"/>'),
  dim: P('M20 15.310L23.310 12 20 8.690V4h-4.690L12 .69 8.690 4H4v4.690L.69 12 4 15.310V20h4.690L12 23.310 15.310 20H20zM12 18V6a6 6 0 0 1 0 12z'),
  moon: P('M9.500 4.500A9 9 0 1 0 19.800 17.300 9.500 9.500 0 0 1 9.500 4.500zm-2 2.600a11.500 11.500 0 0 0 8.300 11.700A7 7 0 1 1 7.500 7.100zM15.500 1l1 2.900 3 .1-2.400 1.800.9 2.900-2.500-1.700L13 8.700l.9-2.900L11.500 4l3-.1zM20.500 9l.6 1.700 1.900.1-1.500 1.100.5 1.800-1.500-1-1.500 1 .5-1.800-1.500-1.100 1.900-.1z'),
  // Rooms
  living: P('M21 10a2 2 0 0 0-2 2v3H5v-3a2 2 0 1 0-4 0v5c0 1.100.9 2 2 2v2h2v-2h14v2h2v-2a2 2 0 0 0 2-2v-5a2 2 0 0 0-2-2zm-3-5H6a2 2 0 0 0-2 2v1.150A3 3 0 0 1 6 11v3h12v-3a3 3 0 0 1 2-2.850V7a2 2 0 0 0-2-2z'),
  kitchen: P('M10 2h4v2h5a1 1 0 0 1 1 1v2H4V5a1 1 0 0 1 1-1h5zM2 9h20v3h-2v8a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2v-8H2z'),
  dining: P('M11 9H9V2H7v7H5V2H3v7a4 4 0 0 0 3.750 3.970V22h2.500v-9.030A4 4 0 0 0 13 9V2h-2zm5-3v8h2.500v8H21V2c-2.760 0-5 2.240-5 4z'),
  bedroom: P('M20 10V7a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v3a2 2 0 0 0-2 2v5h1.330L4 19h1l.67-2h12.670l.66 2h1l.67-2H22v-5a2 2 0 0 0-2-2zm-9 0H6V7h5zm7 0h-5V7h5z'),
  garden: P('M7.500 5a5.500 5.500 0 0 1 1 10.900V21h-2v-5.100A5.500 5.500 0 0 1 7.500 5zM17.500 2c3 3.500 5 8 5 11.500 0 1.800-1.600 3.200-4 3.500v4h-2v-4c-1.200-.1-2.300-.6-3-1.300A7.500 7.500 0 0 0 14.200 7c.8-1.800 2-3.600 3.300-5z'),
  bath: P('M7 4a3 3 0 0 0-3 3v5H2v2c0 2.200 1.200 4.100 3 5.200V21h2v-1h10v1h2v-1.800a6 6 0 0 0 3-5.200v-2H6V7a1 1 0 0 1 2 0h2a3 3 0 0 0-3-3z'),
  office: P('M21 3H3a2 2 0 0 0-2 2v11c0 1.100.9 2 2 2h7v2H8v2h8v-2h-2v-2h7a2 2 0 0 0 2-2V5a2 2 0 0 0-2-2zm0 13H3V5h18z'),
  hall: P('M19 19V5a2 2 0 0 0-2-2H7a2 2 0 0 0-2 2v14H3v2h18v-2zm-4-6a1.300 1.300 0 1 1 0-2.600 1.300 1.300 0 0 1 0 2.600z'),
  other: P('M8 2h8l4 11H4zM11 14h2v6h4v2H7v-2h4z'),
  // Lamps
  strip: svg('<path fill="none" stroke="currentColor" stroke-width="5" d="M3 6h13.500a3 3 0 0 1 0 6h-9a3 3 0 0 0 0 6H21"/><path fill="none" stroke="#0007" stroke-width="1.500" stroke-dasharray="1.500 3" d="M4 6h12.500a3 3 0 0 1 0 6h-9a3 3 0 0 0 0 6H21"/>'),
  bulb: P('M7 2h10l1 4-3 9H9L6 6zM10 16.500h4V21l-2 1.500L10 21z'),
  candle: P('M12 1c3 4 4.200 7 4.200 9.500a4.200 4.200 0 0 1-8.400 0C7.800 8 9 5 12 1zM9 16h6v3l-1.500 4h-3L9 19z'),
  spot: P('M5 5.500L16 2l4 8.500-10.500 4zM12.500 14.500h2l1 5.500H18v2H8v-2h5.500z'),
  tube: svg('<rect x="1" y="9" width="22" height="6.500" rx="3" transform="rotate(20 12 12)"/>'),
  ceiling: P('M2 9h20c0 5-4.500 8-10 8S2 14 2 9z'),
  matrix: svg('<path fill="none" stroke="currentColor" stroke-width="2.200" d="M4 4h16v16H4zM4 9.300h16M4 14.700h16M9.300 4v16M14.700 4v16"/>')
};
const roomKind = name => {
  const kinds = [['living', /living|lounge|sofa|couch|family|\bden\b|\btv\b/i], ['kitchen', /kitchen|cook/i], ['dining', /dining|eat/i],
    ['bedroom', /bed|guest|nursery|kid|sleep/i], ['garden', /garden|yard|patio|terrace|balcony|outdoor|porch/i],
    ['bath', /bath|shower|toilet/i], ['office', /office|desk|study|work|pc|gaming/i], ['hall', /hall|entr|stair|corridor|door/i]];
  return (kinds.find(k => k[1].test(name)) || ['other'])[0];
};
const lampKind = l => {
  if (l.info?.leds?.matrix) return 'matrix';
  const kinds = [['bulb', /bulb|globe/i], ['candle', /candle|chandelier/i], ['spot', /spot/i], ['tube', /bar\b|tube|play/i],
    ['ceiling', /ceiling|bowl|pendant/i], ['other', /table|floor|desk lamp|bedside/i]];
  return (kinds.find(k => k[1].test(l.cfg.name)) || ['strip'])[0];
};

// Room pictures. --glow is the color the lamps are showing.
const ART = {
  living: '<path fill="#8a5a3a" d="M100 78h182v44H100z"/><path fill="#6b4129" d="M100 78h182v4H100zM159 84h1v38h-1zM221 84h1v38h-1z"/><path fill="none" stroke="#3b2316" stroke-width="2" d="M122 90h16M182 90h16M244 90h16"/><path fill="#3f6b3a" d="M236 44c-9 5-10 15-4 22h12c7-9 5-18-8-22zM246 40c8 3 12 13 4 26h-8z"/><path fill="#8c2f2a" d="M230 64h22l-3 14h-16z"/><path fill="#c7c04a" d="M196 70h22a11 8 0 0 1-22 0z"/><g fill="#2f4256"><path d="M18 108a9 9 0 0 1 9-9h104a9 9 0 0 1 9 9v30H18zM136 122a9 9 0 0 1 9-9h112a9 9 0 0 1 9 9v30H136zM272 102a9 9 0 0 1 9-9h60v52h-69z"/></g><path fill="#223243" d="M10 134c40-9 90-9 134 2 44-9 88-7 128 2 24-6 44-6 70-4v52H0v-40z"/><path stroke="#101922" stroke-width="2" fill="none" d="M144 136v50M272 138v48"/>',
  kitchen: '<path fill="#5b4a42" d="M0 20h116v44H0zM220 20h116v44H220z"/><path stroke="#2e2521" stroke-width="2" fill="none" d="M58 20v44M278 20v44"/><path fill="#8d8d92" d="M132 0h72v26l16 24H116l16-24z"/><path fill="#c9b8a4" d="M0 112h336v9H0z"/><path fill="#4a3c36" d="M0 121h336v64H0z"/><path stroke="#2e2521" stroke-width="2" d="M84 121v64M168 121v64M252 121v64"/><path fill="#a33a2c" d="M150 92h40v20h-40zM144 95h52v5h-52z"/><path fill="#3f6b3a" d="M40 84c-12 6-10 18-2 22h12c8-6 6-18-10-22z"/><path fill="#d9d2c8" d="M34 100h22l-3 12H37z"/>',
  dining: '<path stroke="#111" stroke-width="1.500" d="M92 0v34M168 0v28M244 0v34"/><path fill="#f3c98a" d="M78 48l8-14h12l8 14zM154 42l8-14h12l8 14zM230 48l8-14h12l8 14z"/><path fill="#7a4d30" d="M48 112h240v9H48z"/><path fill="#5a3722" d="M66 121h9v64h-9zM261 121h9v64h-9z"/><path fill="#2f2430" d="M96 92h30v20H96zM206 92h30v20h-30zM98 121h26v40H98zM208 121h26v40h-26z"/><path fill="#c94f42" d="M156 98h24v14h-24z"/><path fill="#4d7a45" d="M168 74c-14 6-13 18-6 24h12c8-7 7-19-6-24z"/>',
  bedroom: '<path fill="#4e3a52" d="M64 62h208a8 8 0 0 1 8 8v58H56V70a8 8 0 0 1 8-8z"/><path fill="#d8cfda" d="M84 96a8 8 0 0 1 8-8h58a8 8 0 0 1 8 8v26H84zM178 96a8 8 0 0 1 8-8h58a8 8 0 0 1 8 8v26h-74z"/><path fill="#76587c" d="M44 122h248v63H44z"/><path fill="#8b6a92" d="M44 122h248v14H44z"/><path fill="#5a3f30" d="M8 124h30v61H8zM298 124h30v61h-30z"/><path fill="#ffdca6" d="M14 92h18l6 18H8zM304 92h18l6 18h-30z"/><path fill="#ccc" d="M21 110h4v14h-4zM311 110h4v14h-4z"/>',
  garden: '<g fill="#fff"><circle cx="40" cy="22" r="1"/><circle cx="120" cy="14" r="1.200"/><circle cx="190" cy="30" r="1"/><circle cx="296" cy="18" r="1.200"/><circle cx="250" cy="42" r="1"/></g><path fill="#1b3a2a" d="M0 96c60-24 110-14 168-4s110 10 168-8v101H0z"/><path fill="#2a5136" d="M60 26c22 22 30 50 26 74H34c-4-24 4-52 26-74zM280 40c18 16 26 38 22 60h-44c-4-22 4-44 22-60z"/><path fill="#5a3f30" d="M57 100h6v24h-6zM277 100h6v20h-6z"/><path fill="#234a31" d="M0 132c80-20 200-22 336-4v57H0z"/><path fill="#caa66d" d="M150 185c2-24 10-40 16-54h14c-2 16 4 34 16 54z"/><path fill="#ffe0a0" d="M128 118h8v14h-8zM206 118h8v14h-8z"/><path fill="#444" d="M130 132h4v14h-4zM208 132h4v14h-4z"/>',
  other: '<path fill="#6e4a35" d="M40 116h176v8H40z"/><path fill="#4d3224" d="M52 124h8v61h-8zM196 124h8v61h-8z"/><path fill="#ffe0ad" d="M252 34h44l16 44h-76z"/><path fill="#2a2024" d="M271 78h6v96h-6zM250 172h48v6h-48z"/><path fill="#a5503f" d="M68 86h12v30H68zM82 80h10v36H82z"/><path fill="#3f6f86" d="M94 88h14v28H94z"/><path fill="#c9a24a" d="M110 82h9v34h-9z"/><path fill="#4d7a45" d="M172 76c-14 7-13 20-6 26h12c9-7 8-20-6-26z"/><path fill="#e0d6cc" d="M160 100h24l-3 16h-18z"/>'
};
ART.bath = ART.office = ART.hall = ART.other;
const roomArt = kind => `<svg viewBox="0 0 336 185" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
  <defs><radialGradient id="glow" cx=".62" cy="0" r="1"><stop offset="0" stop-color="var(--glow,#4a3a44)"/><stop offset="1" stop-color="var(--glow,#4a3a44)" stop-opacity="0"/></radialGradient></defs>
  <path fill="${kind === 'garden' ? '#101a33' : '#33262a'}" d="M0 0h336v185H0z"/><path fill="url(#glow)" d="M0 0h336v185H0z"/>
  ${kind === 'living' ? '<g fill="none" stroke-width="11" opacity=".55"><circle cx="150" cy="6" r="26" stroke="#7a5aa8"/><circle cx="150" cy="6" r="42" stroke="#c9b04a"/><circle cx="150" cy="6" r="58" stroke="#4f8a4e"/></g>' : ''}
  ${ART[kind]}<path fill="url(#glow)" opacity=".28" d="M0 0h336v185H0z"/></svg>`;

const pic = body => `<svg viewBox="0 0 60 60" class="full" aria-hidden="true">${body}</svg>`;
const grad = (id, stops) => `<defs><linearGradient id="${id}" x2="0" y2="1">${stops.map((c, i) => `<stop offset="${i / (stops.length - 1)}" stop-color="${c}"/>`).join('')}</linearGradient></defs><path fill="url(#${id})" d="M0 0h60v60H0z"/>`;
const blossom = (x, y, r) => `<g transform="translate(${x} ${y}) scale(${r})">` +
  [0, 72, 144, 216, 288].map(a => `<ellipse cy="-5" rx="3.600" ry="5" fill="#f3a3bb" transform="rotate(${a})"/>`).join('') + '<circle r="2" fill="#c9456f"/></g>';

// Colors are for the lamps (vivid), bg is the tile. k is a white in Kelvin.
const SCENES = [
  { name: 'Savanna sunset', bg: '#fa7237', bri: 200, cols: [[255, 90, 10], [255, 24, 12], [255, 160, 30]],
    pic: pic(grad('g1', ['#ffb23e', '#ff8a3c', '#e4502e', '#7c2418']) + '<circle cx="45" cy="26" r="6" fill="#fff3cf"/><path fill="#5d1b14" d="M0 44c18-6 40-5 60-2v18H0z"/><path fill="none" stroke="#3d110d" stroke-width="1.500" d="M12 60C13 44 18 32 26 22M22 60c1-14 5-24 12-30M34 60c0-10 3-18 8-22M6 60c0-10 2-18 6-24"/><path fill="#3d110d" d="M26 22c-1 6-4 9-7 10 1-5 3-8 7-10zM34 30c-1 5-4 8-7 9 1-5 3-7 7-9zM42 38c-1 4-3 6-6 7 1-4 3-6 6-7zM12 36c0 5-2 7-5 9 0-5 2-7 5-9z"/>') },
  { name: 'Tropical twilight', bg: '#f79a2a', bri: 180, cols: [[255, 120, 10], [200, 20, 110], [90, 20, 200]],
    pic: pic(grad('g2', ['#4b3a78', '#8a4a80', '#e2703f', '#ffa53c']) + '<circle cx="12" cy="49" r="4" fill="#ffe28a"/><path fill="#1a1020" d="M0 53h60v7H0zM34 54c2-12 2-20 1-30h3c1 10 1 20 0 30z"/><path fill="none" stroke="#1a1020" stroke-width="3.500" stroke-linecap="round" d="M36 24c-6-8-14-8-20-3M36 24c-9-3-16 2-18 10M36 24c-3-8-8-12-14-13M36 24c4-9 10-11 17-9M36 24c8-4 15-1 18 6M36 24c6 1 11 6 12 14M36 24c-4 3-7 8-7 14"/>') },
  { name: 'Arctic aurora', bg: '#1ea08f', bri: 170, cols: [[0, 255, 130], [0, 130, 255], [110, 20, 255]],
    pic: pic(grad('g3', ['#0c2350', '#12507a', '#1d8a86', '#0b2b3a']) + '<path fill="#5dffc0" opacity=".55" d="M0 34C14 30 20 12 42 0h10C36 14 26 34 0 46z"/><path fill="#b7ffe6" opacity=".6" d="M4 44C24 38 36 20 60 8v8C42 24 28 42 6 50z"/><path fill="#061019" d="M0 52c10-5 18-2 26-4s22-3 34 3v9H0z"/>') },
  { name: 'Spring blossom', bg: '#d08694', bri: 190, cols: [[255, 70, 120], [255, 150, 160], [255, 40, 80]],
    pic: pic(grad('g4', ['#e9eef3', '#f6e7ec', '#e8d3da']) + '<path fill="none" stroke="#6b4a45" stroke-width="2" d="M0 8c16 6 30 20 40 52M16 16c10-2 18-8 24-16"/>' + blossom(12, 14, 1.3) + blossom(30, 10, 1) + blossom(22, 30, 1.4) + blossom(8, 36, 1) + blossom(36, 44, 1.3) + blossom(18, 50, 1.1) + blossom(44, 22, .8)) },
  { name: 'Relax', bg: '#c99643', icon: 'seat', k: 2237, bri: 144 },
  { name: 'Read', bg: '#ffd184', icon: 'book', k: 2890, bri: 255, dark: 1 },
  { name: 'Concentrate', bg: '#ffeec3', icon: 'search', k: 4291, bri: 255, dark: 1 },
  { name: 'Energize', bg: '#f3ffff', icon: 'bolt', k: 6410, bri: 255, dark: 1 },
  { name: 'Bright', bg: '#ffcd76', icon: 'sun', k: 2700, bri: 255, dark: 1 },
  { name: 'Dimmed', bg: '#c99843', icon: 'dim', k: 2700, bri: 77 },
  { name: 'Nightlight', bg: '#94680f', icon: 'moon', k: 2000, bri: 10 }
];

// ── Colors ──────────────────────────────────────────────────────────────────
function kelvinToRgb(k) {
  const t = k / 100;
  const r = t <= 66 ? 255 : 329.7 * (t - 60) ** -0.1332;
  const g = t <= 66 ? 99.47 * Math.log(t) - 161.12 : 288.12 * (t - 60) ** -0.0755;
  const b = t >= 66 ? 255 : t <= 19 ? 0 : 138.52 * Math.log(t - 10) - 305.04;
  return [r, g, b].map(v => Math.round(clamp(v, 0, 255)));
}
function hsvToRgb(h, s) {
  const f = n => { const k = (n + h / 60) % 6; return Math.round(255 * (1 - s * Math.max(0, Math.min(k, 4 - k, 1)))); };
  return [f(5), f(3), f(1)];
}
function rgbToHs([r, g, b]) {
  const max = Math.max(r, g, b), d = max - Math.min(r, g, b);
  const h = !d ? 0 : max === r ? ((g - b) / d + 6) % 6 : max === g ? (b - r) / d + 2 : (r - g) / d + 4;
  return [h * 60, max ? d / max : 0];
}
const luminance = c => { const f = v => (v / 255) ** 2.2; return .2126 * f(c[0]) + .7152 * f(c[1]) + .0722 * f(c[2]); };
const css = c => `rgb(${c.slice(0, 3).map(Math.round).join()})`;
const cctToKelvin = cct => cct > 255 ? cct : 2000 + cct * 4535 / 255;

// What a WLED color looks like. Brightness is left to the slider.
function shown(col, cct) {
  if (!Array.isArray(col)) return null;
  const white = kelvinToRgb(cctToKelvin(cct ?? 60)), w = (col[3] || 0) / 255;
  const c = [0, 1, 2].map(i => (col[i] || 0) + white[i] * w), max = Math.max(...c);
  return max < 1 ? null : c.map(v => v * 255 / max);
}

// Backgrounds for a list of colors, with text that stays readable on it
function backdrop(colors) {
  if (!colors.length) return { image: '', dark: false };
  const avg = colors.reduce((sum, c) => sum + luminance(c), 0) / colors.length;
  const dark = avg > .45 && Math.min(...colors.map(luminance)) > .2;
  const fixed = colors.map(c => {
    const l = luminance(c);
    if (dark) return l < .35 ? c.map(v => v + (255 - v) * .35) : c;
    return c.map(v => v * Math.min(.85, (.27 / Math.max(l, .001)) ** (1 / 2.2)));
  });
  const list = fixed.length > 1 ? fixed : [fixed[0], fixed[0].map(v => v * .9)];
  return { image: `linear-gradient(90deg, ${list.map(css).join(', ')})`, dark };
}

// ── Lamps ───────────────────────────────────────────────────────────────────
let config = { lights: [] };
let lamps = [];        // one entry per configured light, in the same order
let rooms = [];        // [{ name, kind, lamps }]
let current = '';      // name of the room that is open
let tab = 'scenes';    // open tab of the room: lights, scenes, effects
let favOnly = false;
let apMode = false;

function buildLamps() {
  const old = new Map(lamps.map(l => [l.url, l]));
  lamps = config.lights.map(cfg => {
    const url = 'http://' + cfg.wledHost + (cfg.wledPort && cfg.wledPort !== 80 ? ':' + cfg.wledPort : '');
    const l = old.get(url) || { url, base: url, fails: 0, ok: undefined, queue: [], nextPoll: 0, touched: 0, part: 'all' };
    l.cfg = cfg;
    return l;
  });
  const map = new Map();
  for (const l of lamps) {
    const name = l.cfg.room || l.cfg.name;
    map.set(name, [...(map.get(name) || []), l]);
  }
  rooms = [...map].map(([name, list]) => ({ name, lamps: list, kind: roomKind(name) }));
}
const room = () => rooms.find(r => r.name === current);
const lampSegments = l => (l.state?.seg || []).filter(s => s.stop > s.start);
const isOn = l => l.ok ? !!l.state.on : !!l.bridge?.on;
const reachable = list => list.filter(l => l.ok);
// For switches: a lamp that cannot be reached must not keep one on
const anyOn = list => (reachable(list).length ? reachable(list) : list).some(isOn);

// Reads state and info of one lamp
async function poll(l) {
  if (l.polling || l.queue.length || l.sending) return;
  l.polling = true;
  const started = Date.now();
  try {
    const d = await request(l.base + '/json/si', {}, l.ok ? 6000 : 12000);
    l.fails = 0;
    // Looking up a .local name can take seconds, and some phones cannot do it
    if (/\.local(:|$)/.test(l.url) && d.info.ip) l.base = 'http://' + d.info.ip + (/\.local(:\d+)$/.exec(l.url)?.[1] || '');
    if (l.touched < started && !l.queue.length && !l.sending) {
      const presetsChanged = l.presets && l.info?.fs?.pmt !== d.info.fs?.pmt;
      l.state = d.state;
      l.info = d.info;
      if (presetsChanged) loadPresets(l);
    }
    if (!l.ok) { l.ok = true; if (current && room()?.lamps.includes(l)) renderRoomBody(); renderOtherPages(); }
    if (lampSegments(l).some(s => s.fx)) loadLists(l);
  } catch (e) {
    l.base = l.url;  // the address may have changed
    if (++l.fails > 1 && l.ok !== false) { l.ok = false; if (current && room()?.lamps.includes(l)) renderRoomBody(); renderOtherPages(); }
  }
  l.polling = false;
  l.nextPoll = Date.now() + (l.fails === 1 ? 500 : l.ok ? 4000 : 15000);
  paint();
}
setInterval(() => {
  if (document.hidden || apMode) return;
  for (const l of lamps) if (Date.now() >= l.nextPoll) poll(l);
}, 500);
document.addEventListener('visibilitychange', () => { if (!document.hidden) lamps.forEach(l => { l.nextPoll = 0; }); });

// Sends a change to one lamp. The page shows it at once. While a request is on
// its way, a newer change of the same kind replaces the waiting one, so that
// dragging a slider never floods the lamp.
function send(l, body, kind = '') {
  if (!l.ok) return Promise.resolve(false);
  l.touched = Date.now();
  for (const [key, value] of Object.entries(body)) {
    if (key === 'seg') value.forEach(s => Object.assign(l.state.seg.find(x => x.id === s.id) || {}, s));
    else if (key === 'nl') Object.assign(l.state.nl ||= {}, value, { rem: value.on ? value.dur * 60 : -1 });
    else if (key === 'on' || key === 'bri') l.state[key] = value;
  }
  if (!('nl' in body) && !('psave' in body) && !('pdel' in body)) l.state.ps = body.ps ?? -1;
  paint();
  const waiting = kind && l.queue.find(q => q.kind === kind);
  if (waiting) { waiting.body = body; return waiting.done; }
  const item = { kind, body };
  item.done = new Promise(resolve => { item.resolve = resolve; });
  l.queue.push(item);
  drain(l);
  return item.done;
}
async function drain(l) {
  if (l.sending) return;
  l.sending = true;
  while (l.queue.length) {
    const item = l.queue.shift();
    try {
      await post(l.base + '/json/state', item.body, 6000);
      item.resolve(true);
    } catch (e) {
      item.resolve(false);
      l.queue.splice(0).forEach(q => q.resolve(false));
      l.base = l.url;
      toast(l.cfg.name + ' did not answer.');
    }
    l.touched = Date.now();
  }
  l.sending = false;
  l.nextPoll = Date.now() + 600;
  paint();
}

// WLED's names of effects and palettes, and the palettes' colors. Lamps with the
// same firmware share them. Kept in the browser, as a lamp needs a while for it.
const lists = {};
async function loadLists(l) {
  const i = l.info;
  const key = 'lists.' + [i.vid, i.fxcount, i.palcount, i.cpalcount ? i.mac + i.cpalcount : ''].join('_');
  if (l.lists || l.listsFailed > Date.now()) return;
  try {
    lists[key] ||= (async () => {
      const saved = store.get(key);
      if (saved) return saved;
      const get = path => request(l.base + path, {}, 10000);
      const names = await get('/json/eff'), data = await get('/json/fxdata'), palNames = await get('/json/pal');
      const pal = {};
      for (let page = 0, last = 0; page <= last && page < 40; page++) {
        const p = await get('/json/palx?page=' + page);
        last = p.m || 0;
        Object.assign(pal, p.p);
      }
      const fx = names.map((name, id) => {
        const f = (data[id] || '').split(';'), flags = f[3] ?? '';
        return { id, name, music: /[vf]/.test(flags), only2d: flags.includes('2') && !/[01]/.test(flags),
                 pal: +(/(?:^|,)pal=(\d+)/.exec(f[4] || '') || [])[1] || 0 };
      }).filter(f => !/^(RSVD|-)/.test(f.name));
      const result = { fx, pal: Object.entries(pal).map(([id, c]) => ({ id: +id, name: palNames[id] || 'Custom ' + id, c })) };
      store.set(key, result);
      return result;
    })();
    l.lists = await lists[key];
    if (room()?.lamps.includes(l) && tab !== 'lights') renderRoomBody();
    renderOtherPages();
    paint();
  } catch (e) {
    delete lists[key];
    l.listsFailed = Date.now() + 30000;
  }
}

async function loadPresets(l) {
  try {
    const all = await request(l.base + '/presets.json', {}, 10000);
    l.presets = Object.entries(all).filter(([id, p]) => +id > 0 && p && (p.n || p.seg || p.playlist || p.win))
      .map(([id, p]) => ({ id: +id, name: p.n || 'Preset ' + id, p }));
    if (l.presets.some(p => [].concat(p.p.seg || []).some(s => s.fx))) loadLists(l);  // for the colors of their tiles
  } catch (e) { l.presets ||= []; }
  if (room()?.lamps.includes(l) && tab === 'scenes') renderRoomBody();
  renderOtherPages();
}

function paletteColors(l, id, seg) {
  const entry = l.lists?.pal.find(p => p.id === id);
  if (!entry) return [];
  const own = { c1: 0, c2: 1, c3: 2 };
  const out = entry.c.map(c => c === 'r' ? null : typeof c === 'string' ? shown(seg?.col?.[own[c]], seg?.cct) : c.slice(1));
  if (entry.c[0] === 'r') return [[255, 60, 60], [230, 200, 40], [60, 200, 90], [70, 120, 255], [200, 70, 230]];
  const some = out.filter(c => c && Math.max(...c) > 24);
  const step = Math.max(1, some.length / 5);
  return Array.from({ length: Math.min(5, some.length) }, (_, i) => some[Math.floor(i * step)]);
}

// The colors a lamp (or a saved preset) is showing, for its card
function lampColors(l, state = l.state) {
  const parts = [];
  for (const s of [].concat(state?.seg || [])) {
    if (!(s.stop > s.start) || s.on === false) continue;
    // With palette 0 an effect uses its own favorite palette, or else the segment's colors
    const pal = s.fx ? s.pal || l.lists?.fx.find(f => f.id === s.fx)?.pal : 0;
    const colors = pal ? paletteColors(l, pal, s) : [];
    parts.push(colors.length ? colors : (s.fx ? s.col || [] : [s.col?.[0]]).map(c => shown(c, s.cct)).filter(Boolean));
  }
  return joinColors(parts);
}
// One list out of several, without repeating what looks the same
function joinColors(parts) {
  const seen = new Set();
  return parts.filter(p => { const key = p.map(css).join(); return !seen.has(key) && seen.add(key); }).flat();
}
function roomColors(r) {
  const out = joinColors(r.lamps.filter(isOn).map(l =>
    l.ok ? lampColors(l) : [shown([l.bridge.r, l.bridge.g, l.bridge.b, l.bridge.w])].filter(Boolean)));
  const step = Math.max(1, out.length / 8);
  return Array.from({ length: Math.min(8, out.length) }, (_, i) => out[Math.floor(i * step)]);
}
function roomBrightness(r) {
  const on = r.lamps.filter(isOn), list = on.length ? on : r.lamps;
  return Math.round(list.reduce((sum, l) => sum + ((l.ok ? l.state : l.bridge)?.bri || 0), 0) / list.length);
}

// ── Commands ────────────────────────────────────────────────────────────────
const setPower = (list, on) => reachable(list).forEach(l => send(l, { on }, 'on'));
// Lamps that are off stay off, unless the whole room is
function setBrightness(list, bri) {
  const on = reachable(list).filter(isOn);
  (on.length ? on : reachable(list)).forEach(l => send(l, { on: true, bri: clamp(+bri, 1, 255) }, 'bri'));
}
// A color for the lamp's LED type: [r, g, b, w] plus the white balance if it has one
function whiteFor(l, k) {
  const lc = l.info.leds.lc ?? (l.info.leds.rgbw ? 3 : 1);
  if (lc & 4) return { col: [0, 0, 0, 255], cct: Math.round(k) };
  const rgb = kelvinToRgb(k);
  if (!(lc & 2)) return { col: [...rgb, 0] };
  const w = Math.min(...rgb);
  return { col: [...rgb.map(v => v - w), w] };
}
const black = [0, 0, 0, 0];
function partIds(l) {
  const ids = lampSegments(l).map(s => s.id);
  return l.part !== 'all' && ids.includes(l.part) ? [l.part] : ids;
}
function setColor(l, { col, cct }) {
  send(l, { on: true, seg: partIds(l).map(id => ({ id, fx: 0, col: [col, black, black], ...(cct ? { cct } : {}) })) }, 'color' + l.part);
}
function applyScene(list, s) {
  reachable(list).forEach((l, n) => {
    let part;
    if (s.k) {
      const { col, cct } = whiteFor(l, s.k);
      part = { fx: 0, col: [col, black, black], ...(cct ? { cct } : {}) };
    } else {
      // "Palette" effect, standing still, with the "Color Gradient" palette
      const c = s.cols.map((_, i) => [...s.cols[(i + n) % s.cols.length], 0]);
      part = l.info.leds.count > 1 ? { fx: 65, pal: 4, sx: 0, ix: 128, c1: 0, o1: false, o2: false, o3: false, col: c } : { fx: 0, col: c };
    }
    send(l, { on: true, bri: s.bri, seg: lampSegments(l).map(x => ({ id: x.id, ...part })) });
  });
}
function applyEffect(list, fx) {
  reachable(list).forEach(l => {
    const own = l.lists?.fx.find(f => f.name === fx.name);
    if (!own) return;
    const listen = own.music && l.state.AudioReactive && !l.state.AudioReactive.on;
    if (listen) l.state.AudioReactive.on = true;
    send(l, { on: true, seg: lampSegments(l).map(s => ({ id: s.id, fx: own.id, fxdef: true })),
              ...(listen ? { AudioReactive: { enabled: true } } : {}) });
  });
}
function applyPalette(list, name) {
  reachable(list).forEach(l => {
    const pal = l.lists?.pal.find(p => p.name === name);
    if (pal) send(l, { on: true, seg: lampSegments(l).map(s => ({ id: s.id, pal: pal.id })) });
  });
}

// Presets of all lamps in the room, by name
function roomPresets(r) {
  const map = new Map();
  for (const l of reachable(r.lamps)) for (const p of l.presets || []) map.set(p.name, [...(map.get(p.name) || []), { l, ...p }]);
  return [...map].map(([name, on]) => ({ name, on }));
}
async function savePreset(r, name, known) {
  const list = reachable(r.lamps).filter(isOn);
  if (!list.length) return toast('Turn on a lamp in this room first.');
  const saved = await Promise.all(list.map(async l => {
    await loadPresets(l);
    const used = new Set(l.presets.map(p => p.id));
    let id = known?.on.find(p => p.l === l)?.id || l.presets.find(p => p.name === name)?.id || 1;
    if (!l.presets.some(p => p.id === id && p.name === name)) while (used.has(id)) id++;
    return id <= 250 && send(l, { psave: id, n: name, ib: true, sb: true });
  }));
  const ok = saved.filter(Boolean).length;
  toast(ok === list.length ? `"${name}" is saved on ${ok === 1 ? list[0].cfg.name : ok + ' lamps'}.` : `"${name}" was saved on ${ok} of ${list.length} lamps.`);
  setTimeout(() => list.forEach(loadPresets), 1500);  // WLED writes the file a moment later
}
async function newScene() {
  const r = room();
  if (!r) return;
  const name = await ask('New scene', 'Saves how this room looks now, as a preset on its lamps.', 'Save', { label: 'Name' });
  if (!name) return;
  if (roomPresets(r).some(p => p.name === name) && !await ask('Replace scene?', `"${name}" already exists in this room.`, 'Replace')) return;
  savePreset(r, name);
}

// ── Home: list of rooms ─────────────────────────────────────────────────────
const favorites = () => store.get('favorites', []);
function renderRooms() {
  const show = favOnly ? rooms.filter(r => favorites().includes(r.name)) : rooms;
  $('#roomList').innerHTML = show.map(r => `<article class="room" data-room="${esc(r.name)}">${ICON[r.kind]}
    <div style="min-width:0"><button class="name">${esc(r.name)}</button><div class="kinds"></div></div>
    <label class="sw"><input type="checkbox" role="switch" aria-label="${esc(r.name)}"><i></i></label>
    <input type="range" class="sl" min="1" max="255" aria-label="Brightness of ${esc(r.name)}"></article>`).join('') ||
    `<p class="note">${favOnly ? 'No favorites yet. Open a room, then choose “Add to favorites” in its menu.' : 'No lights yet. Tap + to add your first one.'}</p>`;
  $$('#filter button').forEach(b => b.setAttribute('aria-pressed', String((b.dataset.fav === '1') === favOnly)));
  paintNow();  // at once, or the new switches would visibly slide into place
}

let painting = false;
function paint() {
  if (painting) return;
  painting = true;
  requestAnimationFrame(() => { painting = false; paintNow(); });
}
function setSlider(input, value) {
  if (!input) return;
  if (!input.matches(':active')) input.value = value;
  input.style.setProperty('--v', pct(input.value, input.min, input.max));
}
function paintNow() {
  const all = $('#allSwitch');
  all.checked = anyOn(lamps);
  all.disabled = !lamps.some(l => l.ok);
  for (const el of $$('#roomList .room')) {
    const r = rooms.find(x => x.name === el.dataset.room);
    if (!r) continue;
    const on = anyOn(r.lamps), ready = r.lamps.some(l => l.ok), look = backdrop(on ? roomColors(r) : []);
    el.style.backgroundImage = look.image;
    el.className = 'room' + (on ? ' lit' : ' off') + (look.dark ? ' dark' : '');
    el.setAttribute('aria-current', String(r.name === current));
    const kinds = r.lamps.every(l => l.ok === false) ? 'Not reachable' : r.lamps.map(l => ICON[lampKind(l)]).join('');
    const box = $('.kinds', el);
    if (box.dataset.now !== kinds) { box.innerHTML = kinds; box.dataset.now = kinds; }
    $('.sw input', el).checked = on;
    $('.sw input', el).disabled = $('.sl', el).disabled = !ready;
    setSlider($('.sl', el), roomBrightness(r));
  }
  paintRoom();
  for (const el of $$('[data-lampstate]')) {
    const l = lamps[el.dataset.lampstate];
    if (l) el.textContent = lampStatus(l);
  }
}
const lampStatus = l => l.ok === undefined ? 'Connecting…' : !l.ok ? 'Not reachable from this device' : !l.state.on ? 'Off' :
  'On, ' + Math.round(l.state.bri / 2.55) + '%';

// ── Home: one room ──────────────────────────────────────────────────────────
function renderRoom() {
  const r = room(), box = $('#roomBody');
  $('#sceneFab').classList.toggle('on', !!r && tab === 'scenes');
  if (!r) { box.innerHTML = lamps.length ? '' : '<p class="note" style="padding-top:80px;text-align:center">Your scenes show up here once you add a light.</p>'; return; }
  const photo = store.get('photo.' + r.name);
  box.innerHTML = `<header class="hero"><div class="art">${photo ? '' : roomArt(r.kind)}</div>
    <div class="bar"><button class="icon-btn" id="backBtn" aria-label="Back">${ICON.back}</button><h2>${esc(r.name)}</h2>
      <label class="sw"><input type="checkbox" role="switch" id="roomSwitch" aria-label="${esc(r.name)}"><i></i></label>
      <button class="icon-btn" id="sleepBtn" data-do="sleep" aria-label="Sleep timer">${ICON.sleep}</button>
      <button class="icon-btn" id="roomMenu" aria-label="More for ${esc(r.name)}">${ICON.more}</button></div>
    <input type="range" class="sl" id="roomSlider" min="1" max="255" aria-label="Brightness of ${esc(r.name)}">
    <div class="tabs" role="tablist">${[['lights', 'bulbTab', 'Lights'], ['scenes', 'image', 'Scenes'], ['effects', 'bolt', 'Effects']].map(([id, icon, label]) =>
      `<button role="tab" data-tab="${id}" aria-label="${label}" title="${label}" aria-selected="${id === tab}">${ICON[icon]}</button>`).join('')}</div></header>
    <div id="tabBody" role="tabpanel"></div>`;
  if (photo) $('.art', box).style.backgroundImage = `url(${photo})`;
  renderRoomBody();
}

function renderRoomBody() {
  const r = room(), box = $('#tabBody');
  if (!r || !box) return;
  if (box.contains(document.activeElement) && document.activeElement.matches('input:active, #fxFind')) return;
  const ready = reachable(r.lamps);
  if (!ready.length && tab !== 'lights') {
    box.innerHTML = `<p class="note">${r.lamps.some(l => l.ok === undefined) ? 'Connecting to the lamps…' : 'The lamps in this room are not reachable from this device. Check that they have power and that you are on the same WiFi network.'}</p>`;
  } else if (tab === 'scenes') {
    const missing = ready.filter(l => !l.presets && !l.presetsAsked);
    missing.forEach(l => { l.presetsAsked = true; loadPresets(l); });
    box.innerHTML = '<div class="grid">' + SCENES.map((s, i) => `<div class="tile${s.dark ? ' dark' : ''}" style="background:${s.bg}">
        <button class="go" data-scene="${i}"><span class="pic">${s.pic || ICON[s.icon]}</span><span>${s.name}</span></button>
        <button class="more" data-scenemenu="${i}" aria-label="More for ${s.name}">${ICON.more}</button></div>`).join('') +
      roomPresets(r).map(p => {
        const { l, p: data } = p.on[0], look = backdrop(lampColors(l, data));
        const busy = data.playlist || [].concat(data.seg || []).some(s => s.fx);
        return `<div class="tile${look.dark ? ' dark' : ''}" data-presettile="${esc(p.name)}" style="background-image:${look.image || 'none'}">
          <button class="go" data-preset="${esc(p.name)}"><span class="pic">${busy ? ICON.bolt : ICON.bulbTab}</span><span>${esc(p.name)}</span></button>
          <button class="more" data-presetmenu="${esc(p.name)}" aria-label="More for ${esc(p.name)}">${ICON.more}</button></div>`;
      }).join('') + '</div>';
  } else if (tab === 'effects') {
    ready.forEach(loadLists);
    const l = ready.find(x => x.lists);
    if (!l) { box.innerHTML = '<p class="note">Loading effects from the lamp…</p>'; return; }
    const matrix = ready.some(x => x.info.leds.matrix);
    box.innerHTML = `<input type="search" class="find" id="fxFind" placeholder="Search effects" aria-label="Search effects">
      <div class="pair" style="margin-top:8px"><span>Speed</span><input type="range" class="sl" id="fxSpeed" min="0" max="255" aria-label="Speed"></div>
      <div class="pair"><span>Intensity</span><input type="range" class="sl" id="fxIntensity" min="0" max="255" aria-label="Intensity"></div>
      <h3 class="sub">Colors</h3>
      <div class="pals">${l.lists.pal.map(p => {
        const c = paletteColors(l, p.id, lampSegments(l)[0]);
        return `<button data-pal="${esc(p.name)}"><i style="background:${c.length > 1 ? `linear-gradient(90deg,${c.map(css).join()})` : c.length ? css(c[0]) : '#444'}"></i>${esc(p.name.replace(/^\* /, ''))}</button>`;
      }).join('')}</div>
      <h3 class="sub">Effects</h3><div class="grid small">${effectTiles(l.lists.fx.filter(f => matrix || !f.only2d))}</div>`;
  } else {
    box.innerHTML = r.lamps.map(l => lampCard(l)).join('');
  }
  paintNow();
}
const effectTiles = list => list.map(f => `<div class="tile" data-fxname="${esc(f.name)}"><button class="go" data-fx="${esc(f.name)}"><span>${esc(f.name)}</span></button></div>`).join('');

function lampCard(l) {
  const i = lamps.indexOf(l), parts = lampSegments(l);
  return `<div class="box lamp" data-lamp="${i}"><div class="lampHead"><span class="dot">${ICON[lampKind(l)]}</span>
      <div><b>${esc(l.cfg.name)}</b><small data-lampstate="${i}"></small></div>
      <label class="sw"><input type="checkbox" role="switch" data-lampswitch aria-label="${esc(l.cfg.name)}"><i></i></label></div>
    ${l.ok ? `<label class="cap">Brightness<input type="range" class="sl" data-lampbri min="1" max="255"></label>
    ${parts.length > 1 ? `<div class="chips" role="group" aria-label="Part of the lamp"><button class="chip" data-part="all">Whole lamp</button>${parts.map((s, n) =>
      `<button class="chip" data-part="${s.id}">${esc(s.n || 'Part ' + (n + 1))}</button>`).join('')}</div>` : ''}
    <label class="cap">Color<input type="range" class="sl color" data-hue min="0" max="359"></label>
    <label class="cap">Saturation<input type="range" class="sl color" data-sat min="0" max="100"></label>
    <label class="cap">White<input type="range" class="sl color" data-white min="2000" max="6500" step="50"
      style="--track:linear-gradient(90deg,${[2000, 3000, 4000, 5000, 6500].map(k => css(kelvinToRgb(k))).join()})"></label>` : ''}</div>`;
}

function paintRoom() {
  const r = room();
  if (!r || !$('#roomSwitch')) return;
  const on = anyOn(r.lamps), ready = reachable(r.lamps), colors = on ? roomColors(r) : [];
  $('#roomSwitch').checked = on;
  $('#roomSwitch').disabled = $('#roomSlider').disabled = !ready.length;
  setSlider($('#roomSlider'), roomBrightness(r));
  $('.hero .art').style.setProperty('--glow', colors.length ? css(colors[0].map(v => v * .8)) : '#2c2630');
  const timer = ready.find(l => l.state.nl?.on);
  $('#sleepBtn').classList.toggle('on', !!timer);
  $('#sleepBtn').setAttribute('aria-label', timer ? 'Sleep timer, on' : 'Sleep timer');

  for (const el of $$('#tabBody [data-presettile]')) {
    const p = roomPresets(r).find(x => x.name === el.dataset.presettile);
    el.classList.toggle('now', !!p && p.on.every(x => x.l.state.ps === x.id && x.l.state.on));
  }
  for (const el of $$('#tabBody .lamp')) {
    const l = lamps[el.dataset.lamp], lit = isOn(l), c = lit && l.ok ? lampColors(l)[0] : null;
    $('.dot', el).style.background = c ? css(c) : '';
    $('.dot', el).style.color = c && luminance(c) > .3 ? '#1c1400' : '';
    $('[data-lampswitch]', el).checked = lit;
    $('[data-lampswitch]', el).disabled = !l.ok;
    if (!l.ok || !$('[data-hue]', el)) continue;
    setSlider($('[data-lampbri]', el), l.state.bri);
    $$('[data-part]', el).forEach(b => b.setAttribute('aria-pressed', String(b.dataset.part === String(l.part))));
    const seg = lampSegments(l).find(s => s.id === partIds(l)[0]);
    const hue = $('[data-hue]', el), sat = $('[data-sat]', el);
    if (![hue, sat].some(x => x.matches(':active'))) {
      const [h, s] = rgbToHs(shown(seg?.col?.[0], seg?.cct) || [255, 255, 255]);
      if (s > .02) hue.value = h;
      sat.value = s * 100;
    }
    const white = $('[data-white]', el);
    if (seg?.col?.[0]?.[3] && l.info.leds.lc & 4 && !white.matches(':active')) white.value = cctToKelvin(seg.cct);
    const full = css(hsvToRgb(+hue.value, 1));
    hue.style.setProperty('--track', 'linear-gradient(90deg,red,#ff0,lime,cyan,blue,magenta,red)');
    hue.style.setProperty('--thumb', full);
    sat.style.setProperty('--track', `linear-gradient(90deg,#fff,${full})`);
    sat.style.setProperty('--thumb', css(hsvToRgb(+hue.value, sat.value / 100)));
  }
  const seg = ready.map(l => lampSegments(l)[0]).find(Boolean), l = ready.find(x => x.lists);
  if (tab === 'effects' && seg && l) {
    setSlider($('#fxSpeed'), seg.sx);
    setSlider($('#fxIntensity'), seg.ix);
    markEffect($('#tabBody'), r);
    const pal = l.lists.pal.find(p => p.id === seg.pal)?.name;
    $$('#tabBody [data-pal]').forEach(b => b.setAttribute('aria-pressed', String(b.dataset.pal === pal)));
  }
  const fun = rooms.find(x => x.name === funRoom);
  if (fun) markEffect($('#funBody'), fun);
}
function markEffect(box, r) {
  const names = reachable(r.lamps).filter(isOn).map(l => l.lists?.fx.find(f => f.id === lampSegments(l)[0]?.fx)?.name);
  $$('[data-fxname]', box).forEach(t => t.classList.toggle('now', names.includes(t.dataset.fxname)));
}

function roomMenu(button) {
  const r = room(), fav = favorites().includes(r.name), photo = store.get('photo.' + r.name);
  openMenu(button, [
    { text: fav ? 'Remove from favorites' : 'Add to favorites', run() {
      store.set('favorites', fav ? favorites().filter(n => n !== r.name) : [...favorites(), r.name]);
      renderRooms();
    } },
    { text: 'Rename room', async run() {
      const name = await ask('Rename room', '', 'Rename', { label: 'Name', value: r.name });
      if (!name || name === r.name) return;
      const joins = rooms.some(x => x.name === name);
      if (joins && !await ask('Join rooms?', `There already is a room called "${name}". The lamps move there.`, 'Join')) return;
      if (!await saveConfig(config.lights.map((c, i) => r.lamps.includes(lamps[i]) ? { ...c, room: name } : c))) return;
      if (fav) store.set('favorites', [...new Set(favorites().map(n => n === r.name ? name : n))]);
      if (photo) { if (!joins) store.set('photo.' + name, photo); store.set('photo.' + r.name, null); }
      go('home', name, true);
    } },
    { text: photo ? 'Change photo' : 'Choose photo', run: () => $('#photoFile').click() },
    ...(photo ? [{ text: 'Remove photo', run() { store.set('photo.' + r.name, null); renderRoom(); paint(); } }] : []),
    ...r.lamps.map(l => ({ text: `Edit ${l.cfg.name}`, run: () => editLight(lamps.indexOf(l)) })),
    ...r.lamps.map(l => ({ text: `Open ${l.cfg.name} in WLED`, run: () => window.open(l.url, '_blank', 'noopener') }))
  ]);
}
// The photo stays in this browser. Made small first, as browsers keep only a few MB.
$('#photoFile').onchange = async e => {
  const file = e.target.files[0], r = room();
  e.target.value = '';
  if (!file || !r) return;
  const img = new Image();
  img.src = URL.createObjectURL(file);
  try { await img.decode(); } catch (err) { return toast('This picture cannot be opened.'); }
  const scale = Math.min(1, 1000 / img.naturalWidth), canvas = document.createElement('canvas');
  canvas.width = img.naturalWidth * scale;
  canvas.height = img.naturalHeight * scale;
  canvas.getContext('2d').drawImage(img, 0, 0, canvas.width, canvas.height);
  URL.revokeObjectURL(img.src);
  if (!store.set('photo.' + r.name, canvas.toDataURL('image/jpeg', .8))) toast('There is no space left for photos in this browser.');
  renderRoom();
  paint();
};

// ── Sleep timer ─────────────────────────────────────────────────────────────
function openSleep(r) {
  const d = $('#sleepDialog'), timer = reachable(r.lamps).find(l => l.state.nl?.on), on = reachable(r.lamps).filter(isOn);
  if (!on.length) return toast('The lamps in this room are off.');
  $('#sleepText').textContent = timer ? `${r.name} turns off in about ${Math.max(1, Math.round((timer.state.nl.rem ?? 0) / 60))} min.` :
    `${r.name} fades out slowly and then turns off.`;
  $('#sleepChips').innerHTML = [5, 15, 30, 45, 60, 90].map(m => `<button class="chip" data-min="${m}">${m} min</button>`).join('');
  $('#sleepStop').hidden = !timer;
  const set = nl => { reachable(r.lamps).filter(isOn).forEach(l => send(l, { nl })); d.close(); renderOtherPages(); };
  $('#sleepChips').onclick = e => {
    const min = +e.target.dataset.min;
    if (!min) return;
    set({ on: true, dur: min, mode: 1, tbri: 0 });
    toast(`${r.name} turns off in ${min} min.`);
  };
  $('#sleepStop').onclick = () => { set({ on: false }); toast('Sleep timer stopped.'); };
  d.showModal();
}

// ── Devices, Entertainment, Automation ──────────────────────────────────────
let funRoom = '';
function renderOtherPages() {
  const page = document.body.dataset.tab;
  if (page === 'devices') renderDevices();
  if (page === 'entertainment') renderFun();
  if (page === 'automation') renderAuto();
}
function renderDevices() {
  $('#deviceList').innerHTML = lamps.map((l, i) => `<div class="box"><div class="lampHead"><span class="dot">${ICON[lampKind(l)]}</span>
      <div><b>${esc(l.cfg.name)}</b><small data-lampstate="${i}"></small></div>
      <button class="icon-btn" data-devicemenu="${i}" aria-label="More for ${esc(l.cfg.name)}">${ICON.more}</button></div>
    <dl class="kv" style="margin-top:12px"><dt>Room</dt><dd>${esc(l.cfg.room || l.cfg.name)}</dd>
      <dt>Address</dt><dd><a href="${esc(l.url)}" target="_blank" rel="noopener">${esc(l.url.slice(7))}</a></dd>
      <dt>LEDs</dt><dd>${l.info ? l.info.leds.count + ' · ' : ''}${esc(l.cfg.type)}</dd>
      ${l.info ? `<dt>WLED</dt><dd>${esc(l.info.ver)}</dd>` : ''}</dl></div>`).join('') ||
    '<p class="note">No lights yet. Tap + to add your first one.</p>';
  paint();
}
function deviceMenu(button, i) {
  openMenu(button, [
    { text: 'Edit', run: () => editLight(i) },
    { text: 'Open in WLED', run: () => window.open(lamps[i].url, '_blank', 'noopener') },
    { text: 'Remove', bad: true, async run() {
      if (await ask('Remove light?', `"${lamps[i].cfg.name}" disappears from this page and, after a restart, from your Matter apps. The lamp itself keeps its settings.`, 'Remove', { bad: true })) {
        saveConfig(config.lights.filter((_, n) => n !== i));
      }
    } }
  ]);
}

function renderFun() {
  if (!rooms.some(r => r.name === funRoom)) funRoom = current || rooms[0]?.name || '';
  const r = rooms.find(x => x.name === funRoom), box = $('#funBody');
  if (!r) { box.innerHTML = '<p class="note">Add a light first.</p>'; return; }
  const ready = reachable(r.lamps), listening = ready.filter(l => l.state.AudioReactive);
  ready.forEach(loadLists);
  const lists = listening.find(l => l.lists)?.lists, matrix = listening.some(l => l.info.leds.matrix);
  box.innerHTML = `<div class="chips" style="padding:0 16px">${rooms.map(x => `<button class="chip" data-fun="${esc(x.name)}" aria-pressed="${x === r}">${esc(x.name)}</button>`).join('')}</div>` +
    (!ready.length ? '<p class="note">The lamps in this room are not reachable right now.</p>' :
     !listening.length ? '<p class="note">None of the lamps in this room can react to music. WLED needs its AudioReactive add-on for that.</p>' :
     `<div class="box" style="margin:8px 16px"><div class="lampHead"><span class="dot">${ICON.music}</span>
        <div><b>React to music</b><small>${esc(listening.map(l => l.cfg.name).join(', '))}</small></div>
        <label class="sw"><input type="checkbox" role="switch" id="musicSwitch" aria-label="React to music" ${listening.some(l => l.state.AudioReactive.on) ? 'checked' : ''}><i></i></label></div></div>
      <h3 class="sub">Music effects</h3>${lists ? `<div class="grid small" style="padding:8px 16px 24px">${effectTiles(lists.fx.filter(f => f.music && (matrix || !f.only2d)))}</div>` :
        '<p class="note">Loading effects from the lamp…</p>'}`);
  paint();
}

const DAYS = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'];
function timerText(l, t) {
  const time = t.hour === 255 || t.hour === 254
    ? (t.hour === 255 ? 'Sunrise' : 'Sunset') + (t.min ? ` ${t.min > 0 ? '+' : '−'}${Math.abs(t.min)} min` : '')
    : t.hour === 24 ? `Every hour at :${String(t.min).padStart(2, '0')}` : `${String(t.hour).padStart(2, '0')}:${String(t.min).padStart(2, '0')}`;
  const days = t.dow === 127 ? 'every day' : DAYS.filter((_, d) => t.dow >> d & 1).join(', ');
  const preset = l.presets?.find(p => p.id === t.macro)?.name || 'preset ' + t.macro;
  return [time, `${preset}, ${days}${t.en ? '' : ' (paused)'}`];
}
async function loadTimers(l) {
  if (!l.presets) await loadPresets(l);
  try { l.timers = ((await request(l.base + '/json/cfg', {}, 10000)).timers?.ins || []).filter(t => t.macro); }
  catch (e) { l.timers = null; }
  if (document.body.dataset.tab === 'automation') renderAuto();
}
function renderAuto() {
  $('#autoBody').innerHTML = `<div class="box"><h3>Sleep timer</h3><p>Fades a room out slowly, then turns it off.</p>${rooms.map(r => {
    const t = reachable(r.lamps).find(l => l.state.nl?.on);
    return `<div class="lampHead" style="min-height:52px"><div><b>${esc(r.name)}</b><small>${t ? `Off in about ${Math.max(1, Math.round((t.state.nl.rem ?? 0) / 60))} min` : 'No timer'}</small></div>
      <button class="btn" data-sleep="${esc(r.name)}" aria-label="${t ? 'Change' : 'Set'} sleep timer for ${esc(r.name)}">${t ? 'Change' : 'Set'}</button></div>`;
  }).join('') || '<p>Add a light first.</p>'}</div>` +
    lamps.map(l => `<div class="box"><h3>${esc(l.cfg.name)} schedule</h3>${l.ok === false ? '<p>Not reachable right now.</p>' :
      l.timers === undefined ? '<p>Loading…</p>' : l.timers === null ? '<p>The lamp does not share its schedule. Its settings may be locked with a PIN.</p>' :
      l.timers.map(t => { const [a, b] = timerText(l, t); return `<div class="lampHead" style="min-height:48px"><div><b>${esc(a)}</b><small>${esc(b)}</small></div></div>`; }).join('') ||
        '<p>Nothing planned. In WLED you can start a scene at a set time, at sunrise or at sunset.</p>'}
      <a class="btn" style="margin-top:8px" href="${esc(l.url)}/settings/time" target="_blank" rel="noopener">Edit in WLED</a></div>`).join('');
}

// ── Adding and editing lights ───────────────────────────────────────────────
let editing = -1, editingMac = '';
function editLight(i) {
  const c = config.lights[i];
  if (i < 0 && config.lights.length >= 16) return toast('The bridge can handle 16 lights.');
  editing = i;
  editingMac = c?.mac || '';
  $('#lightTitle').textContent = c ? 'Edit light' : 'Add light';
  $('#lightName').value = c?.name || '';
  $('#lightRoom').value = c?.room || '';
  $('#wledHost').value = c?.wledHost || '';
  $('#wledPort').value = c?.wledPort || 80;
  $('#lightType').value = c?.type || 'RGB';
  $('#roomNames').innerHTML = rooms.map(r => `<option value="${esc(r.name)}">`).join('');
  $('#discoveryResults').innerHTML = '';
  $('#lightDialog').showModal();
}
$('#discoverBtn').onclick = async e => {
  const btn = e.target, box = $('#discoveryResults');
  btn.disabled = true;
  box.innerHTML = '<p style="margin:12px 0 0">Searching. This takes about 10 seconds…</p>';
  try {
    const found = (await request('/api/wled/discover', {}, 60000)).devices || [];
    box.innerHTML = found.length ? '' : '<p style="margin:12px 0 0">No lamps found. Make sure they have power and are on the same network.</p>';
    for (const d of found) {
      const b = document.createElement('button'), type = d.isCCT ? 'RGBCCT' : d.isRGBW ? 'RGBW' : 'RGB', host = d.hostname || d.host;
      b.type = 'button';
      b.className = 'found';
      b.innerHTML = `<b>${esc(d.name)}</b>${esc(host)} · ${d.ledCount} LEDs · ${type} · WLED ${esc(d.version)}`;
      b.onclick = () => {
        $$('.found', box).forEach(x => x.setAttribute('aria-pressed', String(x === b)));
        $('#wledHost').value = host;
        $('#wledPort').value = d.port;
        $('#lightType').value = type;
        $('#lightName').value ||= d.name.slice(0, 31);
        editingMac = d.mac || '';
      };
      box.append(b);
    }
  } catch (err) { box.innerHTML = '<p style="margin:12px 0 0">The search failed. Try again.</p>'; }
  btn.disabled = false;
};
$('#wledHost').oninput = () => { editingMac = ''; };  // a different lamp, so not that MAC address
$('#lightForm').onsubmit = async e => {
  e.preventDefault();
  const light = { name: $('#lightName').value.trim() || 'Light', type: $('#lightType').value, mac: editingMac, room: $('#lightRoom').value.trim(),
                  wledHost: $('#wledHost').value.trim().replace(/^https?:\/\//i, '').replace(/\/.*$/, ''), wledPort: +$('#wledPort').value || 80 };
  const list = [...config.lights];
  if (editing < 0) list.push(light); else list[editing] = light;
  if (await saveConfig(list)) $('#lightDialog').close();
};
async function saveConfig(lights) {
  try { await post('/api/config', { lights }); }
  catch (e) { toast('Not saved. The bridge did not answer.'); return false; }
  await loadConfig();
  return true;
}
async function loadConfig() {
  config = await request('/api/config');
  buildLamps();
  $('#lightCountStatus').textContent = config.lights.length;
  if (!room()) current = '';
  route();
}

// ── Bridge status ───────────────────────────────────────────────────────────
function applyStatus(s) {
  const wasAp = apMode;
  apMode = !!s.apMode;
  $('#wifiStatus').textContent = apMode ? 'Setup mode' : s.wifi || 'Unknown';
  $('#ipStatus').textContent = s.ip || '–';
  $('#matterStatus').textContent = s.matter || 'Unknown';
  $('#wifiSetup').hidden = !apMode;
  $$('.restartNotice').forEach(n => { n.hidden = !s.restartNeeded; });
  if (apMode && !wasAp) go('settings');
  $('#pairingCard').hidden = !s.pairingCode;
  if (s.pairingCode) {
    $('#pairingOpen').hidden = s.pairing !== 'open';
    $('#pairingClosed').hidden = s.pairing !== 'closed';
    $('#pairingDone').hidden = s.pairing !== 'paired';
    $('#pairingCode').textContent = s.pairingCode;
    $('#qrLink').innerHTML = s.qrPayload ? `<a href="https://api.qrserver.com/v1/create-qr-code/?size=300x300&data=${encodeURIComponent(s.qrPayload)}" target="_blank" rel="noopener">Show as QR code</a>` : '';
  }
}
// What the bridge knows about the lamps. Used while a lamp cannot be reached.
function applyLightStates(d) {
  (d.lights || []).forEach((s, i) => { if (lamps[i]) lamps[i].bridge = s; });
  paint();
}
async function pollBridge() {
  try { applyStatus(await request('/api/status')); applyLightStates(await request('/api/lights/state')); } catch (e) { /* next time */ }
  setTimeout(pollBridge, 5000);
}
function startEvents() {
  const events = new EventSource('/api/events');
  events.addEventListener('status', e => applyStatus(JSON.parse(e.data)));
  events.addEventListener('lightstate', e => applyLightStates(JSON.parse(e.data)));
  events.onerror = () => {
    if (events.readyState === EventSource.CLOSED) pollBridge();  // it does not reconnect by itself any more
  };
}

// ── Settings ────────────────────────────────────────────────────────────────
$('#wifiForm').onsubmit = async e => {
  e.preventDefault();
  try {
    await post('/api/wifi', { ssid: $('#wifiSSID').value, password: $('#wifiPass').value });
    toast('Saved. The bridge restarts and joins your network.');
  } catch (err) { toast('The WiFi settings were not saved.'); }
};
async function bridgeCommand(title, text, ok, path, done, bad) {
  if (!await ask(title, text, ok, { bad })) return;
  try { await post(path); toast(done); } catch (e) { toast('The bridge did not answer.'); }
}
function uploadFirmware() {
  const file = $('#otaFile').files[0];
  if (!file) return toast('Choose a firmware file first.');
  ask('Install firmware?', `${file.name} is installed and the bridge restarts. Keep it powered until it is back.`, 'Install').then(yes => {
    if (!yes) return;
    const xhr = new XMLHttpRequest(), form = new FormData(), status = $('#otaStatus'), bar = $('#otaBar');
    form.append('firmware', file);
    $('#otaProgress').hidden = false;
    bar.style.width = '0';
    status.textContent = 'Uploading…';
    xhr.upload.onprogress = e => {
      const p = Math.round(100 * e.loaded / e.total);
      bar.style.width = p + '%';
      status.textContent = 'Uploading: ' + p + '%';
    };
    xhr.onload = () => { status.textContent = xhr.status === 200 ? 'Installed. The bridge is restarting.' : 'Failed: ' + xhr.responseText; };
    xhr.onerror = () => { status.textContent = 'Failed: the connection was lost.'; };
    xhr.open('POST', '/api/ota');
    xhr.send(form);
  });
}
async function showLogs() {
  const box = $('#logOutput');
  box.hidden = false;
  try { box.textContent = await (await fetch('/api/logs')).text(); box.scrollTop = box.scrollHeight; }
  catch (e) { box.textContent = 'The bridge did not answer.'; }
}
let logTimer;
$('#logAuto').onchange = e => {
  clearInterval(logTimer);
  if (e.target.checked) { showLogs(); logTimer = setInterval(showLogs, 3000); }
};

const actions = {
  addLight: () => editLight(-1),
  newScene,
  sleep: () => openSleep(room()),
  restart: () => bridgeCommand('Restart the bridge?', 'Your lamps stay as they are.', 'Restart', '/api/restart', 'The bridge is restarting.'),
  matterReset: () => bridgeCommand('Reset Matter?', 'This removes the bridge from Apple Home, Google Home and Alexa. You have to pair it again. WiFi and lights are kept.',
    'Reset Matter', '/api/matter-reset', 'Matter is reset. The bridge is restarting.', true),
  factoryReset: () => bridgeCommand('Erase everything?', 'This erases WiFi, Matter pairing and your list of lights. It cannot be undone.',
    'Erase everything', '/api/factory-reset', 'Everything is erased. The bridge is restarting.', true),
  ota: uploadFirmware,
  logs: showLogs,
  clearLogs: async () => { try { await post('/api/logs/clear'); $('#logOutput').textContent = ''; toast('Logs cleared.'); } catch (e) { toast('The bridge did not answer.'); } }
};

// ── Usage reporting ─────────────────────────────────────────────────────────
let usageInfo = null;
async function checkUsageReport() {
  if (apMode) return;  // no internet access in AP mode
  try {
    usageInfo = await request('/api/usage-info');
    if (usageInfo.alwaysReport) {
      await sendUsageReport(usageInfo);
      await post('/api/usage-consent', { consent: true, remember: true });
    } else if (usageInfo.shouldPrompt) {
      const first = !usageInfo.previousVersion || usageInfo.previousVersion === '0.0.0';
      $('#usageTitle').textContent = first ? 'Thank you for installing Matter WiFi WLED Bridge!' : 'Matter WiFi WLED Bridge updated!';
      $('#usageDesc').textContent = first ? `You are running version ${usageInfo.version}.` : `Updated from ${usageInfo.previousVersion} to ${usageInfo.version}.`;
      $('#usageModal').showModal();
    }
  } catch (e) { console.log('Usage check failed:', e); }
}
async function usageRespond(consent) {
  $('#usageModal').close();
  try {
    if (consent) await sendUsageReport(usageInfo);
  } catch (e) { console.log('Usage report failed:', e); }
  post('/api/usage-consent', { consent, remember: $('#usageSaveChoice').checked }).catch(e => console.log('Consent not saved:', e));
}
function sendUsageReport(i) {
  const { deviceId, version, previousVersion, releaseName, chip, ledCount, isMatrix, bootloaderSHA256, brand, flashSize, repo, integrations } = i;
  return post('https://usage.wled.me/api/usage/upgrade',
    { deviceId, version, previousVersion, releaseName, chip, ledCount, isMatrix, bootloaderSHA256, brand, flashSize, repo, integrations });
}

// ── Navigation ──────────────────────────────────────────────────────────────
const PAGES = [['home', 'Home'], ['devices', 'Devices'], ['entertainment', 'Entertainment'], ['automation', 'Automation'], ['settings', 'Settings']];
$('#nav').innerHTML = PAGES.map(([id, text]) => `<a href="#${id}"><i>${ICON[id]}</i>${text}</a>`).join('');
const wide = matchMedia('(min-width:640px)');

function go(page, name, replace) {
  const hash = '#' + page + (name ? '/' + encodeURIComponent(name) : '');
  if (location.hash === hash) route();
  else if (replace) { history.replaceState(null, '', hash); route(); }
  else location.hash = hash;
}
function route() {
  let [page, name] = location.hash.slice(1).split('/');
  try { name = decodeURIComponent(name || ''); } catch (e) { name = ''; }
  if (!PAGES.some(p => p[0] === page)) page = 'home';
  document.body.dataset.tab = page;
  $$('#nav a').forEach(a => a.getAttribute('href') === '#' + page ? a.setAttribute('aria-current', 'page') : a.removeAttribute('aria-current'));
  if (page === 'home') {
    const known = rooms.some(r => r.name === name);
    document.body.classList.toggle('detail', known);
    current = known ? name : rooms.some(r => r.name === current) ? current : rooms[0]?.name || '';
    renderRooms();
    renderRoom();
  }
  if (page === 'automation') lamps.forEach(l => { if (l.ok !== false) loadTimers(l); });
  renderOtherPages();
  paint();
}
window.addEventListener('hashchange', route);

// ── Events ──────────────────────────────────────────────────────────────────
const roomOf = el => rooms.find(r => r.name === el.closest('.room')?.dataset.room);
document.addEventListener('click', e => {
  if (!$('#menu').hidden && !e.target.closest('#menu')) closeMenu();
  const b = e.target.closest('button');
  if (!b || b.closest('#menu')) return;
  const d = b.dataset, r = room();
  if (d.do) actions[d.do]();
  else if ('close' in d) b.closest('dialog').close();
  else if (d.usage) usageRespond(d.usage === '1');
  else if (d.fav) { favOnly = d.fav === '1'; renderRooms(); }
  else if (b.matches('.room .name')) go('home', roomOf(b).name, wide.matches);
  else if (b.id === 'backBtn') go('home', '', true);
  else if (b.id === 'roomMenu') roomMenu(b);
  else if (d.tab) { tab = d.tab; renderRoom(); paint(); }
  else if (d.scene) applyScene(r.lamps, SCENES[d.scene]);
  else if (d.scenemenu) {
    const s = SCENES[d.scenemenu];
    openMenu(b, [{ text: 'Turn on', run: () => applyScene(r.lamps, s) },
      { text: 'Turn on and save on the lamps', async run() { applyScene(r.lamps, s); savePreset(r, s.name); } }]);
  }
  else if (d.preset) roomPresets(r).find(p => p.name === d.preset)?.on.forEach(p => {
    const seg = Array.isArray(p.p.seg) ? p.p.seg.filter(s => s.stop > s.start) : null;
    send(p.l, { ps: p.id }).then(ok => { if (ok) p.l.nextPoll = Date.now() + 300; });
    if (seg?.length) { p.l.state = { ...p.l.state, on: p.p.on ?? true, bri: p.p.bri ?? p.l.state.bri, seg: structuredClone(seg) }; paint(); }
  });
  else if (d.presetmenu) {
    const p = roomPresets(r).find(x => x.name === d.presetmenu);
    if (p) openMenu(b, [
      { text: 'Replace with how it looks now', async run() {
        if (await ask('Replace scene?', `"${p.name}" is overwritten on the lamps with how the room looks now.`, 'Replace')) savePreset(r, p.name, p);
      } },
      { text: 'Delete', bad: true, async run() {
        if (!await ask('Delete scene?', `"${p.name}" is deleted from ${p.on.length === 1 ? p.on[0].l.cfg.name : p.on.length + ' lamps'}, also in the WLED app. It cannot be undone.`, 'Delete', { bad: true })) return;
        await Promise.all(p.on.map(x => send(x.l, { pdel: x.id })));
        setTimeout(() => p.on.forEach(x => loadPresets(x.l)), 800);
      } }]);
  }
  else if (d.fx) applyEffect(b.closest('#funBody') ? rooms.find(x => x.name === funRoom).lamps.filter(l => l.state?.AudioReactive) : r.lamps, { name: d.fx });
  else if (d.pal) applyPalette(r.lamps, d.pal);
  else if (d.part) { const l = lamps[b.closest('.lamp').dataset.lamp]; l.part = d.part === 'all' ? 'all' : +d.part; paint(); }
  else if (d.fun) { funRoom = d.fun; renderFun(); }
  else if (d.sleep) openSleep(rooms.find(x => x.name === d.sleep));
  else if (d.devicemenu) deviceMenu(b, +d.devicemenu);
});
document.addEventListener('change', e => {
  const t = e.target;
  if (t.id === 'allSwitch') setPower(lamps, t.checked);
  else if (t.id === 'roomSwitch') setPower(room().lamps, t.checked);
  else if (t.matches('.room .sw input')) setPower(roomOf(t).lamps, t.checked);
  else if (t.matches('[data-lampswitch]')) setPower([lamps[t.closest('.lamp').dataset.lamp]], t.checked);
  else if (t.id === 'musicSwitch') {
    rooms.find(r => r.name === funRoom).lamps.filter(l => l.ok && l.state.AudioReactive).forEach(l => {
      l.state.AudioReactive.on = t.checked;
      send(l, { AudioReactive: { enabled: t.checked } });
    });
  }
});
document.addEventListener('input', e => {
  const t = e.target;
  if (t.id === 'fxFind') {
    const find = t.value.trim().toLowerCase();
    $$('#tabBody [data-fxname]').forEach(x => { x.hidden = !x.dataset.fxname.toLowerCase().includes(find); });
  }
  if (t.type !== 'range') return;
  t.style.setProperty('--v', pct(t.value, t.min, t.max));
  const l = lamps[t.closest('.lamp')?.dataset.lamp];
  if (t.matches('.room .sl')) setBrightness(roomOf(t).lamps, t.value);
  else if (t.id === 'roomSlider') setBrightness(room().lamps, t.value);
  else if (t.id === 'fxSpeed' || t.id === 'fxIntensity') {
    const key = t.id === 'fxSpeed' ? 'sx' : 'ix';
    reachable(room().lamps).forEach(x => send(x, { seg: lampSegments(x).map(s => ({ id: s.id, [key]: +t.value })) }, key));
  }
  else if ('lampbri' in t.dataset) setBrightness([l], t.value);
  else if ('white' in t.dataset) setColor(l, whiteFor(l, +t.value));
  else if ('hue' in t.dataset || 'sat' in t.dataset) {
    const box = t.closest('.lamp'), sat = $('[data-sat]', box);
    if ('hue' in t.dataset && +sat.value < 5) sat.value = 100;  // a white lamp would not show the new color
    setColor(l, { col: [...hsvToRgb(+$('[data-hue]', box).value, sat.value / 100), 0] });
  }
});

// ── Start ───────────────────────────────────────────────────────────────────
(async () => {
  try { applyStatus(await request('/api/status')); } catch (e) { toast('The bridge did not answer.'); }
  try { await loadConfig(); } catch (e) { $('#roomList').innerHTML = '<p class="note">The bridge did not answer. Reload the page to try again.</p>'; }
  checkUsageReport();
  startEvents();
})();
</script>
</body>
</html>
)rawliteral";
