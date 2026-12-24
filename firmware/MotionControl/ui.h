#pragma once
#include <Arduino.h>
const char UI_HTML[] PROGMEM = R"MOTIONUI(
<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover"><meta name="theme-color" content="#101416"><title>Motion Control</title>
<style>
:root{color-scheme:dark;--bg:#101416;--surface:#191f22;--line:#30393e;--text:#edf1f0;--muted:#9ba9ad;--green:#57e2ab;--orange:#ffd082;--red:#ff7373;font-family:system-ui,-apple-system,Roboto,Arial,sans-serif}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);min-height:100vh}button,input,select{font:inherit}button{border:1px solid var(--line);border-radius:8px;color:var(--text);background:#252e32;padding:12px 16px;font-weight:650;cursor:pointer;min-height:46px}button:hover{border-color:var(--green)}button:disabled{opacity:.4;cursor:not-allowed}button.primary{color:#0a2017;background:var(--green);border-color:transparent}button.stop{background:#522829;border-color:#a44c50;color:#ffe8e8}button.small{font-size:13px;padding:8px 12px}.app{max-width:1280px;margin:auto;padding:20px 24px 40px}.header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;margin-bottom:16px}.brand{font-size:24px;font-weight:800;letter-spacing:-.7px}.sub{color:var(--muted);font-size:13px}.status{border:1px solid var(--line);padding:8px 12px;border-radius:20px;color:var(--orange);font-size:13px;font-weight:650}.status.online{color:var(--green)}.tabs{display:flex;gap:6px;border-bottom:1px solid var(--line);margin-bottom:20px;overflow:auto}.tabs button{white-space:nowrap;border:0;border-bottom:3px solid transparent;border-radius:0;background:transparent;color:var(--muted);padding:12px 20px}.tabs button.active{border-color:var(--green);color:var(--text)}.view{display:none}.view.active{display:block}.grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}.card{background:var(--surface);border:1px solid var(--line);border-radius:12px;padding:20px;min-width:0}.hero{grid-column:1/-1}.section-head{display:flex;justify-content:space-between;align-items:baseline;gap:10px;margin-bottom:16px}.section-head h2, h2{margin:0;font-size:17px;font-weight:730}.section-head span{font-size:12px;color:var(--muted)}.numbers{display:grid;grid-template-columns:repeat(4,1fr);gap:10px}.metric{border-left:1px solid var(--line);padding-left:14px}.metric:first-child{border:0;padding:0}.metric small{display:block;color:var(--muted);font-size:12px}.metric strong{display:block;font-size:clamp(22px,4vw,36px);font-variant-numeric:tabular-nums;letter-spacing:-1px}.metric strong span{font-size:13px;color:var(--muted);letter-spacing:0;font-weight:600}.track{position:relative;margin:24px 12px 8px;padding:14px 0 0}.rail{height:5px;border-radius:3px;background:#718087;position:relative;margin-bottom:14px}.camera{width:26px;height:20px;position:absolute;top:-10px;left:0;transform:translateX(-50%);background:var(--text);border-radius:3px;box-shadow:0 2px 6px #000}.camera:after{content:'';position:absolute;width:7px;height:12px;right:-7px;top:4px;background:var(--muted);border-radius:0 2px 2px 0}.window{position:relative;height:28px;border-radius:5px;background:#30393e;overflow:hidden}.zoomrange{position:absolute;height:100%;display:flex;align-items:center;justify-content:center;overflow:hidden;white-space:nowrap;background:#17684d;color:#dcfff0;font-size:12px;font-weight:650;min-width:0}.cursor{position:absolute;top:0;bottom:0;width:2px;background:#fff;pointer-events:none;opacity:.85}.axislabels{display:flex;justify-content:space-between;font-size:12px;color:var(--muted);margin-top:5px}.formrow{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-top:12px}.formrow label{font-size:14px;color:var(--muted)}.formrow output{font-variant-numeric:tabular-nums;color:var(--green);font-weight:600}.formrow input[type=number],.formrow input[type=text],select{width:128px;border:1px solid var(--line);border-radius:6px;padding:10px 12px;background:#111719;color:var(--text);text-align:right}.formrow input[type=text]{width:min(230px,60%)}input[type=range]{width:100%;height:28px;accent-color:var(--green);margin:8px 0 0}.seg{display:flex;gap:6px}.seg button{flex:1;background:#13191b}.seg button.selected{border-color:var(--green);color:var(--green);background:#1b332a}.actions{display:grid;grid-template-columns:2fr 1.4fr 1fr;gap:10px;margin-top:16px}.notice{font-size:13px;color:var(--muted);line-height:1.55;border-left:3px solid var(--orange);padding-left:10px;margin:12px 0}.notice.ok{border-color:var(--green)}.jog{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin:16px 0}.jog button{font-variant-numeric:tabular-nums;padding:12px 5px}table{width:100%;text-align:left;border-collapse:collapse;font-size:14px}td,th{padding:10px 8px;border-bottom:1px solid var(--line)}th{color:var(--muted);font-size:12px;text-transform:uppercase;letter-spacing:.5px}td:last-child,th:last-child{text-align:right}td button{min-height:30px;font-size:12px;padding:4px 8px}.pill{background:#293337;color:var(--muted);padding:4px 8px;border-radius:20px;font-size:12px}.footer{margin-top:16px;font-size:12px;color:var(--muted);display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap}.check{margin:14px 0;display:block;color:var(--muted)}.check input{accent-color:var(--green);margin-right:8px}.warning{color:var(--orange)}.hidden{display:none!important}dialog{border:1px solid var(--line);border-radius:12px;background:var(--surface);color:var(--text);padding:22px;width:min(94vw,480px)}dialog::backdrop{background:#000a}dialog input{width:100%;margin:7px 0 14px;padding:12px;background:#111719;color:var(--text);border:1px solid var(--line);border-radius:7px}dialog .section-head{margin-bottom:10px}.formrow input:invalid{outline:2px solid var(--red)}
@media(max-width:680px){.app{padding:14px}.grid{grid-template-columns:1fr}.brand{font-size:20px}.card{padding:15px}.numbers{grid-template-columns:repeat(2,1fr)}.metric:nth-child(3){border:0;padding:0}.tabs button{font-size:13px;padding:11px 12px}.actions{grid-template-columns:1fr 1fr 1fr}.formrow input[type=number]{width:105px}}

/* Split-screen layout: fixed header and control dock, independent content scrolling. */
html,body{height:100%;overflow:hidden}body{min-height:0}
.app{height:100%;height:100dvh;max-width:1280px;display:grid;grid-template-rows:auto minmax(0,1fr) auto;gap:0;padding:0 12px}
.topbar{padding:10px 0 2px;background:var(--bg);z-index:5}
.header{margin:0 0 8px;gap:8px;flex-wrap:nowrap}
.brand{font-size:19px;white-space:nowrap;letter-spacing:-.4px}.header .sub{display:none}
.status{display:flex;align-items:center;gap:7px;min-height:32px;padding:6px 9px;border-radius:7px;white-space:nowrap;color:var(--muted);font-size:12px}
.led{display:inline-block;width:10px;height:10px;flex:0 0 10px;border-radius:50%;background:#7d8a8e;border:1px solid #8e9b9f}
.status[data-state="connected"]{color:var(--green)}.status[data-state="connected"] .led{background:#57e2ab;border-color:#8effcb;box-shadow:0 0 8px #57e2ab80}
.status[data-state="connecting"]{color:var(--orange)}.status[data-state="connecting"] .led{background:#ffd082;border-color:#ffd082}
.status[data-state="disconnected"]{color:var(--red)}.status[data-state="disconnected"] .led{background:#ff7373;border-color:#ff8a8a}
.status[data-state="demo"]{color:var(--muted)}
.tabs{margin:0;gap:4px;overflow-x:auto}.tabs button{flex:1;min-height:40px;padding:8px 10px;font-size:13px}
.viewport{min-height:0;overflow:auto;overscroll-behavior:contain;padding:8px 0 12px;scrollbar-width:thin}
.grid{gap:8px;grid-template-columns:repeat(2,minmax(0,1fr))}
.card{padding:13px;border-radius:8px}
.section-head{margin-bottom:10px}.section-head h2,h2{font-size:15px}.section-head span{font-size:11px}
.numbers{gap:6px;grid-template-columns:repeat(4,minmax(0,1fr))}.metric{padding-left:8px}.metric small{font-size:11px}.metric strong{font-size:clamp(18px,3vw,30px);letter-spacing:-.6px;white-space:nowrap}.metric strong span{font-size:10px}
.track{margin:12px 10px 2px;padding:11px 0 0}.rail{margin-bottom:9px}.window{height:20px}.zoomrange{font-size:10px}.axislabels{font-size:11px;margin-top:3px}
.formrow{margin-top:7px;gap:6px}.formrow label{font-size:12px;line-height:1.28}.formrow output{font-size:12px;white-space:nowrap}
.formrow input[type=number]{width:92px;padding:7px 8px;min-height:34px}.formrow input[type=text]{min-width:0}
input[type=range]{height:24px;margin-top:2px}.seg{gap:4px}.seg button{min-height:38px;padding:7px 8px;font-size:12px}
.notice{font-size:11px;margin:9px 0;line-height:1.4}.check{margin:7px 0;font-size:13px}
.dock{background:var(--bg);border-top:1px solid var(--line);padding:6px 0 max(6px,env(safe-area-inset-bottom));z-index:8;min-height:0}
.actions{margin:0 0 6px;gap:6px;grid-template-columns:1.4fr 1.4fr 1fr}.actions button{min-height:43px;padding:7px 12px;font-size:14px}
.console{border:1px solid var(--line);background:#0b0f11;border-radius:7px;overflow:hidden}
.console-row{display:flex;align-items:center;gap:6px;padding:6px 8px;min-height:32px;font:12px ui-monospace,SFMono-Regular,Consolas,monospace}
.prompt{color:var(--green);font-weight:bold;flex:none}.console-current{flex:1;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;color:#e4e9e9}
.console-row button{font-family:system-ui,sans-serif;font-size:11px;min-height:27px;padding:3px 7px;flex-shrink:0}
.log-body{max-height:min(28vh,180px);overflow:auto;border-top:1px solid var(--line);padding:6px 8px}
.log-body pre{margin:0;white-space:pre-wrap;overflow-wrap:anywhere;line-height:1.5;font:11px/1.5 ui-monospace,SFMono-Regular,Consolas,monospace;color:#b9c9c7}
.log-title{display:flex;justify-content:space-between;align-items:center;margin-bottom:5px;font:11px system-ui;color:var(--muted)}
.log-title button{min-height:26px;padding:3px 7px;font-size:11px}
.footer{margin:4px 0 0;font-size:10px;line-height:1.25;gap:4px;flex-wrap:nowrap}.footer span:first-child{min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.footer span:last-child{white-space:nowrap}
.stale .metric strong,.stale .track{opacity:.55}
@media(min-width:900px){.app{padding:0 20px}.card{padding:16px}.viewport{padding-top:12px}.grid{gap:12px}.formrow label,.formrow output{font-size:14px}.formrow input[type=number]{width:116px}.brand{font-size:23px}.header .sub{display:block}.console-row{font-size:13px}}
@media(min-width:510px) and (max-width:899px){.app{padding:0 8px}.card{padding:10px}.grid{gap:7px}.section-head{gap:4px}.section-head span{font-size:10px}.formrow{flex-wrap:wrap}.formrow input[type=number]{width:82px}.section-head h2{font-size:14px}.seg button{font-size:11px;padding:6px 3px}.formrow output{font-size:11px}.metric strong{font-size:21px}}
@media(max-width:509px){.app{padding:0 7px}.topbar{padding-top:7px}.header{margin-bottom:5px}.brand{font-size:16px}.status{font-size:11px;padding:5px 6px;gap:5px}.tabs button{padding:6px 5px;font-size:12px;min-height:36px}.grid{grid-template-columns:1fr}.card{padding:11px}.numbers{grid-template-columns:repeat(4,minmax(0,1fr))}.metric:nth-child(3){border-left:1px solid var(--line);padding-left:8px}.metric small{font-size:10px}.metric strong{font-size:17px}.metric strong span{font-size:9px}.formrow label,.formrow output{font-size:13px}.console-row{font-size:11px;align-items:flex-start}.console-current{white-space:normal;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;line-height:1.35}.footer span:last-child{display:none}}
@media(max-width:350px){.brand{font-size:14px}.status{font-size:10px}.numbers{grid-template-columns:repeat(2,minmax(0,1fr))}.metric strong{font-size:19px}.metric:nth-child(3){border-left:0;padding-left:0}}
@media(max-height:460px){.topbar{padding-top:3px}.header{margin:0 0 3px}.tabs button{min-height:32px;padding:5px 8px}.actions button{min-height:34px}.footer{display:none}.viewport{padding-top:5px}.log-body{max-height:80px}}

.transport{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;margin:5px 0}
.transport button{padding:7px 3px;font-size:12px;min-height:34px;background:#191f22}
.transport button.selected{border-color:var(--green);color:var(--green)}
.reference-strip{display:flex;align-items:center;gap:8px;margin:6px 0}
.reference-strip button{min-height:38px;background:#21483b;color:#bdffe1;border-color:#487e68}
.reference-strip span{flex:1}
@media(max-width:509px){.transport button{font-size:10px}.reference-strip span{font-size:11px}}
</style></head>
<body><main class="app">
<div class="topbar"><header class="header"><div><div class="brand">MOTION CONTROL</div><div class="sub">Dolly · Schlitten & Zoom</div></div><button id="connection" class="status" data-state="demo" aria-label="Verbindung: Offline-Demo"><span class="led" aria-hidden="true"></span><span id="connectionText">Demo</span></button></header>
<div class="transport" aria-label="Verbindungsart"><button id="modeDirect">WLAN direkt</button><button id="modeRouter">WLAN Router</button><button id="modeUSB">USB</button><button id="modeDemo">Demo</button></div>
<div class="reference-strip"><button id="autoHome" class="small">Auto-Referenz A</button><button id="autoHomeB" class="small">Auto-Referenz B</button><span class="sub" id="homeStatus" role="status">Demo · virtuell</span></div>
<div id="hwPanel" class="hidden" style="padding:8px 0;display:flex;align-items:center;gap:8px;flex-wrap:wrap"><button id="armMotors" class="small primary">Motorfreigabe</button><button id="disarmMotors" class="small stop">Sofortstopp · Motoren aus</button><span id="hwStatus" class="sub" role="status">Gesperrt</span></div><nav class="tabs" aria-label="Ansicht"><button class="active" data-page="drive">Fahrt</button><button data-page="sled">Schlitten</button><button data-page="lens">Objektiv</button></nav></div>
<div class="viewport" id="viewport">
<section id="drive" class="view active"><div class="grid">
<div class="card hero" id="telemetry"><div class="section-head"><h2>Fahrposition</h2><span id="driveStatus">Bereit</span></div>
<div class="numbers"><div class="metric"><small>Schlittenposition</small><strong id="pos">0 <span>mm</span></strong></div><div class="metric"><small>Brennweite</small><strong id="focal">24.0 <span>mm</span></strong></div><div class="metric"><small>Zeit</small><strong id="time">0.0 <span>s</span></strong></div><div class="metric"><small>Fortschritt</small><strong id="percent">0 <span>%</span></strong></div></div>
<div class="track"><div class="rail"><div class="camera" id="camera"></div></div><div class="window"><div class="zoomrange" id="zone">ZOOM</div><div class="cursor" id="cursor"></div></div><div class="axislabels"><span>A · 0 mm</span><span id="railEnd">B · 1000 mm</span></div></div></div>
<div class="card"><div class="section-head"><h2>Schlitten</h2><span>DM542 / DM542T</span></div>
<div class="seg"><button id="ab" class="selected">A → B</button><button id="ba">B → A</button></div>
<button id="gotoStart" class="primary" style="width:100%;margin-top:8px">Eilgang zu A</button><p class="sub" id="startStatus">Startpunkt A</p>
<div class="formrow"><label for="distance">Fahrstrecke (mm)</label><input id="distance" type="number" min="1" max="1000" value="1000"></div><input id="distanceR" aria-label="Fahrstrecke" type="range" min="1" max="1000" step="1" value="1000">
<div class="seg" style="margin-top:16px"><button id="modeSpeed" class="selected">Geschwindigkeit</button><button id="modeTime">Fahrtdauer</button></div>
<div id="speedFields"><div class="formrow"><label for="velocity">Wunschgeschwindigkeit (mm/s)</label><input id="velocity" type="number" min=".1" max="200" step=".1" value="50"></div><input id="velocityR" type="range" aria-label="Wunschgeschwindigkeit" min=".1" max="200" step=".1" value="50"></div>
<div id="durationFields" class="hidden"><div class="formrow"><label for="duration">Fahrtdauer (s)</label><input id="duration" type="number" min=".1" max="3600" step=".1" value="20"></div><input id="durationR" type="range" aria-label="Fahrtdauer" min="1" max="120" step=".5" value="20">
</div><div class="formrow"><label>Geplante Spitzengeschwindigkeit</label><output id="speed">50.0 mm/s</output></div>
<div class="formrow"><label>Gesamtdauer inkl. Rampen</label><output id="totalTime">20.0 s</output></div>
<div class="formrow"><label>Sollgeschwindigkeit</label><output id="liveSpeed">0.0 mm/s</output></div>
<p id="profileWarning" class="warning" style="font-size:13px" role="status"></p><div class="notice">Fahrt beginnt an der aktuellen Schlittenposition. A→B fährt positiv, B→A negativ; Referenz und nutzbare Länge begrenzen den Weg.</div></div>
<div class="card"><div class="section-head"><h2>Zoom</h2><span>TMC2209 / NEMA 17</span></div>
<div class="formrow"><label for="driveLens">Objektiv</label><select id="driveLens" style="width:min(190px,65%);text-align:left"></select></div><div class="sub" id="driveLensStatus">Nicht kalibriert</div>
<label class="check"><input id="enableZoom" type="checkbox" checked>Zoom während der Fahrt aktiv</label>
<div id="zoomFields"><button id="gotoZoomStart" style="width:100%;margin-top:8px">Zoom-Referenz / Startbrennweite anfahren</button><div class="formrow"><label for="zoomStart">Zoombeginn</label><output id="zsOut"></output></div><input id="zoomStart" aria-label="Zoombeginn in Prozent der Fahrt" type="range" min="0" max="99" value="20">
<div class="formrow"><label for="zoomEnd">Zoomende</label><output id="zeOut"></output></div><input id="zoomEnd" aria-label="Zoomende in Prozent der Fahrt" type="range" min="1" max="100" value="80">
<div class="formrow"><label for="fromF">Startbrennweite (mm)</label><input id="fromF" type="number" min="1" max="2000" step=".1" value="24"></div><div class="formrow"><label for="toF">Endbrennweite (mm)</label><input id="toF" type="number" min="1" max="2000" step=".1" value="105"></div></div>
</div></div>
<div id="driveNote" class="notice">Demo: Es werden keine Motoren angesteuert. Vor einem realen Start A und B referenzieren, Eilgang zum Startpunkt und bei aktivem Zoom die Startbrennweite anfahren.</div></section>
<section id="sled" class="view"><div class="grid"><div class="card"><div class="section-head"><h2>Schlitten kalibrieren</h2><span>DM542 / DM542T</span></div>
<div class="formrow"><label for="sledLen">Nutzbare Länge (mm)</label><input id="sledLen" type="number" min="1" max="20000" value="1000"></div>
<div class="section-head" style="margin-top:22px"><h2>Zahnriemen / Übersetzung</h2><span>Beispielwerte</span></div>
<div class="formrow"><label for="pitch">Riementeilung (mm)</label><input id="pitch" type="number" min=".1" max="25" step=".1" value="2"></div>
<div class="formrow"><label for="teeth">Zähne am Antriebsrad</label><input id="teeth" type="number" min="1" max="300" step="1" value="20"></div>
<div class="formrow"><label for="fullSteps">Vollschritte pro Motorumdrehung</label><input id="fullSteps" type="number" min="1" max="1000" step="1" value="200"></div>
<div class="formrow"><label for="microsteps">Mikroschritte pro Vollschritt</label><input id="microsteps" type="number" min="1" max="256" step="1" value="16"></div>
<div class="formrow"><label for="gear">Motorumdrehungen pro Riemenrad-Umdrehung</label><input id="gear" type="number" min=".01" max="1000" step=".01" value="1"></div>
<button id="calcBelt" style="width:100%;margin-top:12px">Schritte/mm berechnen und übernehmen</button>
<div class="section-head" style="margin-top:22px"><h2>Manuelle Kalibrierung</h2><span>Messfahrt</span></div>
<div class="formrow"><label for="calMm">Gemessene Strecke (mm)</label><input id="calMm" type="number" min="1" max="20000" value="100"></div>
<div class="formrow"><label for="calSteps">Motorschritte dieser Strecke</label><input id="calSteps" type="number" min="1" max="10000000" value="20000"></div>
<div class="formrow"><label>Auflösung</label><output id="stepsPerMm">80.000 Schritte/mm</output></div>
<div class="formrow"><label for="homeSpeed">Referenzgeschwindigkeit (mm/s)</label><input id="homeSpeed" type="number" min=".1" max="30" step=".1" value="2.5"></div>
<div class="formrow"><label>Effektiv Referenz</label><output id="effectiveHome"></output></div>
<div class="formrow"><label for="rapidSpeed">Eilgang (mm/s)</label><input id="rapidSpeed" type="number" min=".1" max="1000" step=".1" value="100"></div>
<div class="formrow"><label>Effektiv Eilgang</label><output id="effectiveRapid"></output></div>
<div class="formrow"><label for="maxSpeed">Max. Geschwindigkeit (mm/s)</label><input id="maxSpeed" type="number" min="1" max="1000" value="200"></div>
<div class="formrow"><label>Nutzbares Geschwindigkeitslimit</label><output id="effectiveSpeed">200.0 mm/s</output></div>
<div class="formrow"><label for="accel">Anfahrrampe (mm/s²)</label><input id="accel" type="number" min=".1" max="10000" step=".1" value="80"></div>
<div class="formrow"><label for="decel">Bremsrampe (mm/s²)</label><input id="decel" type="number" min=".1" max="10000" step=".1" value="80"></div>
<button id="saveSled" class="primary" style="width:100%;margin-top:18px">Schlittenprofil speichern</button><p class="notice">Die Ausgangswerte sind reine Beispiele. Die tatsächliche Auflösung hängt von der Übersetzung, Spindel oder dem Riemenantrieb und der Treibereinstellung ab.</p></div>
<div class="card"><div class="section-head"><h2>Referenz & Endschalter</h2><span class="pill" id="referenceMode">Demo</span></div>
<div class="numbers" style="grid-template-columns:1fr 1fr"><div class="metric"><small>Motorschritte</small><strong id="sledSteps">0</strong></div><div class="metric"><small>Position</small><strong id="sledCalPos">0.0 <span>mm</span></strong></div></div>
<div class="jog"><button data-sj="-1000">−1000</button><button data-sj="-100">−100</button><button data-sj="100">+100</button><button data-sj="1000">+1000</button></div>
<div class="seg"><button id="homeSled">Auto-Referenz A</button><button id="setSledB">Auto-Referenz B</button></div>
<div class="formrow"><span>Endschalter A</span><output id="limitA">—</output></div><div class="formrow"><span>Endschalter B</span><output id="limitB">—</output></div><p class="notice">A-Referenzfahrt erfolgt langsam in negativer Richtung. Vorher mit kurzen Jog-Schritten Richtung und Endschalter prüfen. B mit Abstand zum mechanischen Anschlag erfassen.</p></div></div></section>
<section id="lens" class="view"><div class="grid"><div class="card hero"><div class="section-head"><h2>Objektivbibliothek</h2><span id="profileCount">1 / 12</span></div>
<div class="formrow"><label for="lensProfile">Gespeichertes Objektiv</label><select id="lensProfile" style="width:min(260px,65%);text-align:left"></select></div>
<div class="seg" style="margin-top:8px"><button id="newLens">+ Neu</button><button id="copyLens">Kopieren</button><button id="deleteLens" class="stop">Löschen</button></div>
<div class="formrow"><label for="lensName">Objektivname</label><input id="lensName" type="text" maxlength="64" value="Lumix S 24–105"></div>
<button id="renameLens" style="width:100%;margin-top:8px">Namen speichern</button>
<p class="notice">Beim Objektivwechsel wird keine Achse bewegt. Nach Objektivwechsel muss die gespeicherte Sensorhalterung exakt wieder sitzen; sonst neu einlernen. Es erfolgt keine Fahrt gegen einen Anschlag.</p></div><div class="card"><div class="section-head"><h2>Objektiv einlernen</h2><span>TMC2209 / NEMA 17</span></div>
<div class="seg"><button id="encoderOn">AS5600 EIN</button><button id="encoderOff">AS5600 AUS</button></div><p class="notice" id="encoderModeNote">Zwei getrennte Objektivkalibrierungen. Wechsel nur bei gesperrten Motoren.</p><div id="encoderPanel"><div class="formrow"><label>AS5600 · Ist-Winkel</label><output id="encoderAngle">—</output></div>
<div class="formrow"><label>Ist-Brennweite</label><output id="encoderFocal" style="font-size:24px">—</output></div>
<div class="formrow"><label>Sensorstatus</label><output id="encoderStatus">Demo</output></div>

<div class="formrow"><label for="encoderScale">Pulse / Sensorumdrehung (±)</label><input id="encoderScale" type="number" step="1" min="-100000" max="100000" value="0"></div>
<button id="saveEncoderScale" style="width:100%">Übersetzung speichern</button>
<p class="notice">Motor-Vollschritte × Mikroschritte × Zähne Messzahnrad / Zähne Motorritzel. Vorzeichen entsprechend Drehrichtung. Erst ohne Objektivlast prüfen; ohne gültigen Wert bleibt der Sensor-Zoom gesperrt.</p></div><div class="formrow"><label>Motorposition (Pulse)</label><output id="lensSteps">0</output></div>
<div class="jog"><button data-zj="-100">−100</button><button data-zj="-1">−1</button><button data-zj="-10">−10</button><button data-zj="10">+10</button><button data-zj="100">+100</button><button data-zj="1">+1</button></div>
<div class="seg"><button id="zeroLens">Sensorreferenz übernehmen</button><button id="takePosition">Winkel anzeigen</button></div>
<button id="zoomAutoRef" style="width:100%;margin-top:8px">Zoom-Referenzfahrt zur Startbrennweite</button>
<div class="formrow"><label for="lensF">Brennweite am Objektiv (mm)</label><input id="lensF" type="number" min="1" max="2000" step=".1" value="24"></div>
<div class="formrow"><label for="pointSteps" id="pointValueLabel">Sensorwert (0–4095)</label><input id="pointSteps" type="number" min="0" max="4095" step="1" value="0"></div>
<div class="seg" style="margin-top:12px"><button id="savePoint" class="primary">Punkt speichern</button><button id="cancelPoint" class="hidden">Abbrechen</button></div><div id="pointMode" class="sub">Neuer Kalibrierungspunkt</div><p class="notice" id="encoderCalNote">Motoren sperren, Zoomring von Hand einstellen und die markierte Brennweite eingeben. Punkt speichern liest den aktuellen Sensorwert direkt. Mindestens drei Punkte, empfohlen 24/35/50/70/85/105 mm (nach Objektiv). Nicht gegen Anschläge drücken.</p></div>
<div class="card"><div class="section-head"><h2>Objektivkennlinie</h2><span id="mapcount">0 Punkte</span></div><table><thead><tr><th>Brennweite</th><th>Messwert</th><th>Aktion</th></tr></thead><tbody id="pointRows"></tbody></table>
<div class="formrow"><label>Zwischenwerte</label><output id="mappingStatus">Nicht kalibriert</output></div>
<p class="notice">Keine Extrapolation. Bei Sensorbetrieb wird die Brennweite aus dem Winkel interpoliert; bei Schrittbetrieb ist sie nur geschätzt. Kalibrierung nach mechanischen Änderungen wiederholen.</p></div></div></section>
</div><div class="dock" id="dock">
<div class="actions" id="driveActions"><button id="start" class="primary">▶ Start</button><button id="stop" class="stop" disabled>■ Stopp</button><button id="reset">Reset</button></div>
<div class="console"><div class="console-row"><span class="prompt">›</span><div class="console-current" id="commandLine">DEMO · Bereit</div><button id="toggleLog" aria-expanded="false" aria-controls="logBody">Log ▾</button></div><div id="logBody" class="log-body hidden"><div class="log-title"><span>VERLAUF</span><button id="clearLog">Leeren</button></div><pre id="logLines"></pre></div></div>
<footer class="footer"><span id="message" aria-live="polite">Lokale Demo · keine Motorfreigabe</span><span>v0.10 · Motion Control</span></footer></div>
</main>
<dialog id="networkDialog"><div class="section-head"><h2>Verbindungseinstellungen</h2><button class="small" id="closeNet">Schließen</button></div><p class="notice" id="netInfo">Direkt und über Router erreichbar, sobald ein ESP32 verbunden ist.</p><button id="wifiSettings" style="width:100%">Tablet-WLAN-Einstellungen</button>
<label class="sub" for="routerIp">Controller-IP im Router-WLAN</label><input id="routerIp" inputmode="decimal" placeholder="192.168.1.100" autocomplete="off"><button id="connectRouter" class="primary" style="width:100%">Router-IP öffnen</button>
<div id="routerFields"><h2 style="margin-top:16px">ESP32 mit Router verbinden</h2><label for="ssid" class="sub">Router-WLAN (2,4 GHz)</label><input id="ssid" autocomplete="off" maxlength="32" placeholder="WLAN-Name"><label for="password" class="sub">WLAN-Passwort</label><input id="password" type="password" autocomplete="new-password" maxlength="63"><button id="joinRouter" class="primary" style="width:100%">Mit Router verbinden</button><button id="leaveRouter" style="width:100%;margin-top:8px">Router trennen</button></div><p class="notice">Das direkte Controller-WLAN bleibt verfügbar. Im Router-WLAN öffnest du die hier angezeigte Router-IP. Router mit deaktivierter Geräteisolation verwenden.</p></dialog>
<script>
"use strict";
const $=id=>document.getElementById(id);
const n=(id)=>Number($(id).value);
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
const finite=(...v)=>v.every(Number.isFinite);
const storageKey="motion-control-v1";
const defaults={sled:{length:1000,calMm:40,calSteps:3200,maxSpeed:200,homeSpeed:2.5,rapidSpeed:100,accel:80,decel:80,pitch:2,teeth:20,fullSteps:200,microsteps:16,gear:1},lenses:[{id:"1",name:"Lumix S 24–105",points:[]}],activeLensId:"1",lensRevision:0};
function normalizeConfig(c){
  let list=Array.isArray(c?.lenses)&&c.lenses.length?c.lenses:c?.lens?[{...c.lens,id:"1"}]:structuredClone(defaults.lenses);
  list=list.map(p=>({...p,id:String(p.id),points:Array.isArray(p.points)?p.points:[]}));
  let id=String(c?.activeLensId||list[0].id);if(!list.some(p=>p.id===id))id=list[0].id;
  return {sled:{...defaults.sled,...c?.sled},lenses:list,activeLensId:id,lensRevision:Number(c?.lensRevision||0),sledRevision:Number(c?.sledRevision||0),encoder:!!c?.encoder,encoderSupported:!!c?.encoderSupported,pulseScale:Number(c?.pulseScale||0),sledPulseLimit:Number(c?.sledPulseLimit||0)};
}
let config=normalizeConfig(defaults);
try{const saved=JSON.parse(localStorage.getItem(storageKey)||"null");if(saved&&saved.sled)config=normalizeConfig(saved)}catch(e){}
const lens=()=>config.lenses.find(p=>p.id===config.activeLensId);
let editingOriginal=null,displayedLensId=null;
const nativeApp=typeof MotionApp!=="undefined";
const demoOverride=new URLSearchParams(location.search||"").get("demo")==="1";
const usbTransport=location.protocol==="file:"&&new URLSearchParams(location.search||"").get("transport")==="usb";
let usbCounter=0;const usbPending=new Map();
if(usbTransport&&typeof window!=="undefined")window.motionUsbReply=(id,status,body)=>{const entry=usbPending.get(String(id));if(!entry)return;usbPending.delete(String(id));clearTimeout(entry.timer);if(status>=200&&status<300){try{entry.resolve(JSON.parse(body))}catch(e){entry.reject(Error("Ungültige USB-Antwort"))}}else entry.reject(Error(body||"USB-Fehler"));};
function usbRequest(path,body){return new Promise((resolve,reject)=>{if(typeof MotionUSB==="undefined"){reject(Error("USB-Adapter fehlt"));return;}const id=String(++usbCounter),timer=setTimeout(()=>{usbPending.delete(id);reject(Error("USB-Antwort fehlt"))},path==="/api/status"?1800:5200);usbPending.set(id,{resolve,reject,timer});MotionUSB.send(id,path,body?new URLSearchParams(body).toString():"",!!body);});}
const clientToken=Date.now().toString(36)+Math.random().toString(36).slice(2);
let ownArm=false;
let online=false,remoteContext=false,connectionState="demo",refreshing=false,lastSeen=-10000,hasRemoteConfig=false,currentPage="drive",direction="ab",driveMode="speed",progress=0,elapsed=0,running=false,started=0,activePlan=null,sledSteps=0,lensSteps=0,locked=false,remoteStatus=null,busy=false;
let demoPaused=false,demoBraking=false,demoPosition=0,demoFocal=24,demoSpeed=0,demoSegment=null,demoOffset=0,demoElapsedBase=0,demoBrakeV=0,demoBrakeDuration=0,demoBrakeEnd=0,demoRefA=false,demoRefB=false,demoZoomRef=false;
const historyLines=[];
function pausedNow(){return remoteContext?!!remoteStatus?.paused:demoPaused;}
function brakingNow(){return remoteContext?!!remoteStatus?.braking:demoBraking;}
function demoAtStart(){return Math.abs(demoPosition-(direction==="ab"?0:config.sled.length))<.001;}
function currentSpeed(){return remoteContext?(Number.isFinite(remoteStatus?.speed)?remoteStatus.speed:running&&activePlan?atTime(activePlan.profile,elapsed).v:0):demoSpeed;}
function demoStart(p){activePlan={...p,startMm:demoPosition};demoSegment=p.profile;demoOffset=demoElapsedBase=progress=elapsed=0;demoPaused=demoBraking=false;demoSpeed=0;running=true;started=performance.now();if(p.zoom)demoFocal=p.f1;lock(true);}
function demoTick(now=performance.now()){
  if(!running||!activePlan||!demoSegment)return;
  const p=activePlan,B=p.profile.B,total=demoBraking?demoBrakeDuration:demoSegment.total,t=clamp((now-started)/1000,0,total);
  const a=demoBraking?{s:t>=total?demoBrakeEnd-demoOffset:demoBrakeV*t-.5*B*t*t,v:Math.max(0,demoBrakeV-B*t)}:atTime(demoSegment,t);
  const d=clamp(demoOffset+a.s,0,p.distance);
  progress=d/p.distance;elapsed=demoElapsedBase+t;demoSpeed=a.v;demoPosition=p.startMm+(p.direction==="ab"?d:-d);
  if(p.zoom)demoFocal=p.f1+(p.f2-p.f1)*clamp((progress*100-p.zs)/(p.ze-p.zs),0,1);
  if(t>=total){demoPaused=demoBraking&&d+1e-8<p.distance;demoBraking=false;running=false;demoSpeed=0;lock(demoPaused);}
  view();
}
function demoPause(){if(!running||demoBraking)return;const now=performance.now();demoTick(now);if(!running)return;demoOffset=progress*activePlan.distance;demoElapsedBase=elapsed;demoBrakeV=demoSpeed;demoBrakeDuration=demoSpeed/activePlan.profile.B;demoBrakeEnd=Math.min(activePlan.distance,demoOffset+.5*demoSpeed*demoBrakeDuration);demoBraking=true;started=now;demoTick(now);}
function demoResume(){const p=activePlan,q=p.profile;demoOffset=progress*p.distance;demoElapsedBase=elapsed;demoSegment=makeProfile(p.distance-demoOffset,"speed",q.v,{maxSpeed:q.v,accel:q.A,decel:q.B});demoPaused=demoBraking=false;running=true;demoSpeed=0;started=performance.now();lock(true);}

let lastPhase="",lastZoomPhase="",lastLive="";
function logEvent(message){const line=String(message);const stamp=new Date().toLocaleTimeString("de-AT",{hour12:false});historyLines.push(stamp+"  "+line);if(historyLines.length>80)historyLines.shift();$("logLines").textContent=historyLines.join("\n");$("logBody").scrollTop=$("logBody").scrollHeight;}
function msg(message){$("message").textContent=message;logEvent(message);if(!running){lastLive=String(message);renderConsole();}}
function hardwareMode(){return remoteContext&&remoteStatus?.mode==="hardware";}
function bothRefs(r=remoteStatus){return !!(r?.homed&&r.refA&&r.refB&&r.spanSteps>0);}
function atStart(r=remoteStatus){return bothRefs(r)&&r.sledSteps===(direction==="ab"?0:r.spanSteps);}
function referenceText(r){return (r.refA?"A referenziert":"A fehlt")+" · "+(r.refB?"B referenziert":"B fehlt");}
function updateHardware(){
  const h=hardwareMode(),r=remoteStatus;$("hwPanel").classList.toggle("hidden",!h);
  $("referenceMode").textContent=h?"Hardware":"Demo";
  const refDisabled=locked||remoteContext&&!online||h&&(!ownArm||!r.armed||r.estop||r.limitA&&r.limitB||r.running);
  $("autoHome").disabled=$("homeSled").disabled=refDisabled||(h?r.refA:demoRefA);
  $("autoHomeB").disabled=$("setSledB").disabled=refDisabled||(h?(typeof r.refB!=="boolean"||r.refB):demoRefB);
  $("gotoStart").disabled=refDisabled||(h?(!bothRefs(r)||r.limitA||r.limitB||atStart(r)):!remoteContext&&demoAtStart());
  $("gotoStart").textContent="Eilgang zu "+(direction==="ab"?"A":"B");
  $("autoHome").textContent=(h?r.refA:demoRefA)?"A ✓ referenziert":"Auto-Referenz A";$("autoHomeB").textContent=(h?r.refB:demoRefB)?"B ✓ referenziert":"Auto-Referenz B";
  $("startStatus").textContent=pausedNow()?"Pause · Weiter ab aktueller Position":brakingNow()?"Bremsrampe läuft":h?(typeof r.refA!=="boolean"?"Firmware v0.9 erforderlich":!bothRefs(r)?"Zuerst A und B referenzieren":atStart(r)?"Startpunkt erreicht":("Vor Aufnahme: Eilgang zu "+(direction==="ab"?"A":"B"))):"Startpunkt "+(direction==="ab"?"A":"B")+(demoAtStart()?" erreicht":" · Eilgang erforderlich");
  $("homeSled").textContent=$("autoHome").textContent;$("setSledB").textContent=$("autoHomeB").textContent;
  $("homeStatus").textContent=h?(r.motion==="home"&&r.running?(r.homePhase||"Referenzfahrt läuft"):r.fault||((typeof r.refA==="boolean")?referenceText(r):"Firmware v0.9 erforderlich")):remoteContext?"Controller-Verbindung prüfen":"Demo · virtuelle Referenz";
  const switchDisabled=(!remoteContext||online)&&(running||pausedNow()||h&&r.armed);
  for(const id of ["modeDirect","modeRouter","modeUSB","modeDemo","wifiSettings","connectRouter","joinRouter","leaveRouter"])$(id).disabled=switchDisabled;
  const mode=usbTransport?"modeUSB":remoteContext?(location.hostname==="192.168.4.1"?"modeDirect":"modeRouter"):"modeDemo";
  for(const id of ["modeDirect","modeRouter","modeUSB","modeDemo"]){$(id).classList.toggle("selected",id===mode);$(id).setAttribute("aria-pressed",String(id===mode));}
  const enc=config.encoder,canMode=h&&online&&config.encoderSupported&&!r.armed&&!r.running;
  $("encoderOn").disabled=!canMode;$("encoderOff").disabled=!canMode;
  $("encoderOn").classList.toggle("selected",enc);$("encoderOff").classList.toggle("selected",!enc);
  $("encoderPanel").classList.toggle("hidden",!enc);
  $("encoderModeNote").textContent=enc?"AS5600 eingeschaltet · echte Winkelmessung. Wechsel nur bei gesperrten Motoren.":"AS5600 ausgeschaltet · Schrittzählung, keine automatische Ist-Position.";
  $("pointValueLabel").textContent=enc?"Sensorwert (0–4095)":"Motorschritte";
  $("pointSteps").min=enc?0:-20000;$("pointSteps").max=enc?4095:20000;
  $("zeroLens").textContent=enc?"Sensorreferenz übernehmen":"Manuellen Nullpunkt setzen";
  $("takePosition").textContent=enc?"Winkel anzeigen":"Position übernehmen";
  $("encoderCalNote").textContent=enc?"Motoren sperren. Zoomring von Hand einstellen, Brennweite eingeben und Punkt speichern. Mindestens drei Punkte, z.B. 24/35/50/70/85/105 mm.":"Motoren freigeben, Zoomring auf immer gleiche Startmarke stellen, Nullpunkt setzen. Mit kurzen Jog-Schritten die markierten Brennweiten erreichen, jeweils die Position übernehmen und Punkt speichern. Anschläge meiden.";
  $("encoderStatus").textContent=h?(r.encoderOK===undefined?"Firmware v0.7 erforderlich":!online?"Verbindung fehlt":!r.encoderOK?"Sensor / Magnet fehlt":!r.encoderMapped?"Winkel nicht eingelernt oder außerhalb":!r.encoderReady?"Übersetzung prüfen":"AS5600 OK"):"Demo · kein Sensor";
  $("encoderAngle").textContent=h&&online&&r.encoderOK?((r.encoderRaw*360/4096).toFixed(2)+"° · "+r.encoderRaw):"—";
  $("encoderFocal").textContent=h&&online&&r.encoderMapped&&Number.isFinite(r.focalActual)?r.focalActual.toFixed(1)+" mm":"—";
  $("saveEncoderScale").disabled=locked||!enc||remoteContext&&(!online||!h||r.armed||r.encoderOK===undefined);
  if(!h){$("zoomAutoRef").disabled=locked||demoZoomRef||remoteContext&&!online;$("zeroLens").disabled=locked||demoZoomRef||remoteContext&&!online;$("gotoZoomStart").disabled=locked||remoteContext&&!online||Math.abs(demoFocal-n("fromF"))<.001;$("pointSteps").disabled=locked;$("savePoint").disabled=locked;$("takePosition").disabled=locked;return;}
  $("pointSteps").disabled=true;
  $("savePoint").disabled=locked||!online||(enc?r.armed||!r.encoderOK:!ownArm||!r.armed||!r.zoomRef);
  $("takePosition").disabled=locked||!online||(enc?!r.encoderOK:!r.zoomRef);
  $("zeroLens").disabled=locked||!online||!ownArm||!r.armed||r.zoomRef||(enc&&!r.encoderReady);
  for(let e of document.querySelectorAll("[data-zj]"))e.disabled=locked||!online||!ownArm||!r.armed||!r.zoomRef||(enc&&!r.encoderReady);
  if(!r.armed)ownArm=false;
  $("armMotors").disabled=!online||r.armed||r.estop||r.limitA&&r.limitB;
  $("disarmMotors").disabled=!online||!r.armed;
  $("hwStatus").textContent=!online?"Verbindung fehlt":(r.armed?(ownArm?"Freigegeben":"Anderer Client"):"Gesperrt")+" · "+referenceText(r)+" · Zoom "+(r.zoomRef?"referenziert":"nicht referenziert")+(r.estop?" · NOT-AUS OFFEN":"")+(r.fault?" · "+r.fault:"")+(!r.homed&&Number.isFinite(r.lastStopMm)?" · Letzter Stopp: "+r.lastStopMm.toFixed(1)+" mm (nicht verifiziert)":"");
  $("gotoZoomStart").textContent="Zoom-Startbrennweite anfahren";$("zoomAutoRef").textContent=r.zoomRef?"Zoom ✓ referenziert":"Zoom automatisch referenzieren";
  const zBlocked=locked||!online||!ownArm||!r.armed||(config.encoder?!r.encoderReady:!r.zoomRef)||r.running;
  $("zoomAutoRef").disabled=zBlocked||r.zoomRef;
  const wanted=!config.encoder?interpolate(n("fromF"),lens().points):null;
  $("gotoZoomStart").disabled=zBlocked||(r.zoomRef&&wanted!==null&&Math.round(wanted)===r.lensSteps);
  $("driveNote").textContent="Hardware · reale Fahrt erst nach Freigabe, A- und B-Referenz und Eilgang zum gewählten Startpunkt. Zoom: gewählten Modus kalibrieren, referenzieren und Startbrennweite anfahren; Not-Aus separat.";
}
function updateDock(){
  $("driveActions").classList.toggle("hidden",currentPage!=="drive"&&!running&&!pausedNow());
  const p=pausedNow(),h=hardwareMode(),r=remoteStatus;
  $("start").textContent=p?"▶ Weiter":"▶ Start";
  $("stop").textContent=brakingNow()?"Bremst …":"■ Stopp";
  $("reset").textContent=p?"Fahrt verwerfen":"Reset";
  $("start").disabled=running||remoteContext&&!online||h&&(!ownArm||!r.armed||!bothRefs(r)||(!p&&!atStart(r))||r.limitA||r.limitB||(!p&&$("enableZoom").checked||p&&activePlan?.zoom)&&(!r.zoomRef||(config.encoder&&!r.encoderReady)))||!remoteContext&&!p&&!demoAtStart();
  $("reset").disabled=running||remoteContext&&!online;
  $("stop").disabled=!running||brakingNow()||remoteContext&&!online;
  updateHardware();
}
function setConnection(next){
  const before=connectionState;connectionState=next;online=next==="connected";
  const name=next==="connected"?(usbTransport?"ESP32 USB":location.hostname==="192.168.4.1"?"ESP32 direkt":"ESP32 Router"):next==="connecting"?"Verbinde …":next==="disconnected"?"Keine Verbindung":"Demo";
  $("connection").dataset.state=next;$("connectionText").textContent=name;
  $("connection").setAttribute("aria-label","Verbindung: "+name);
  $("telemetry").classList.toggle("stale",remoteContext&&!online);
  if(before!==next){logEvent(next==="connected"?"ESP32 antwortet · "+(usbTransport?"USB":"WLAN")+" verbunden":next==="disconnected"?"VERBINDUNG VERLOREN · letzter Zustand unbekannt":next==="connecting"?"ESP32-Verbindung wird geprüft":"Offline-Demo");}
  if(next==="disconnected"){ownArm=false;hasRemoteConfig=false;$("message").textContent="Verbindung unterbrochen · Werte nicht aktuell";}
  else if(next==="connected"&&before!==next)$("message").textContent="ESP32 verbunden";
  updateDock();renderConsole();
}
function renderConsole(){
  let text;
  if(remoteContext&&!online)text=connectionState==="connecting"?(usbTransport?"USB":"WLAN")+" · warte auf ESP32 …":(usbTransport?"USB":"WLAN")+" FEHLER · Zustand unbekannt";
  else if(pausedNow())text="PAUSE · Position gespeichert · Weiter setzt Fahrt fort";
  else if(running&&activePlan){
    const q=activePlan.profile,t=elapsed,p=activePlan;
    let phase=brakingNow()?"Bremsen":t<q.ta?"Anfahren":currentSpeed()===0?"Bremsen":"Fahren";
    let zp=!p.zoom?"Zoom aus":progress*100<p.zs?"Zoom wartet":progress*100<p.ze?"Zoom aktiv":"Zoom beendet";
    if(phase!==lastPhase){logEvent(phase==="Anfahren"?"Schlitten · Anfahrtrampe":phase==="Fahren"?"Schlitten · konstante Geschwindigkeit":"Schlitten · Bremsrampe");lastPhase=phase;}
    if(zp!==lastZoomPhase){logEvent(zp);lastZoomPhase=zp;}
    const z=p.zoom?clamp((progress*100-p.zs)/(p.ze-p.zs),0,1):0;
    const pos=hardwareMode()?sledSteps/(config.sled.calSteps/config.sled.calMm):remoteContext?(p.direction==="ab"?progress*p.distance:config.sled.length-progress*p.distance):demoPosition;
    text=(hardwareMode()&&remoteStatus.motion==="rapid"?"Eilgang · ":"")+phase+" · "+zp+" | "+pos.toFixed(1)+" mm · "+currentSpeed().toFixed(1)+" mm/s Soll · "+(hardwareMode()?actualFocal():(p.f1+(p.f2-p.f1)*z).toFixed(1))+" mm";
  }else if(hardwareMode()&&running){text=remoteStatus.motion==="home"?"Auto-Referenz · "+(remoteStatus.homePhase||"Schalter suchen"):remoteStatus.motion==="zoomRef"?"Zoom-Referenzfahrt":"Achse verfährt";}
  else if(lastPhase){text=progress>=.9999?"Fahrt beendet":"Fahrt gestoppt";logEvent(text);lastPhase=lastZoomPhase="";lastLive=text;}
  else text=lastLive||(remoteContext?"ESP32 · Bereit":"DEMO · Bereit");
  $("commandLine").textContent=text;$("commandLine").title=text;
}
const store=()=>{try{localStorage.setItem(storageKey,JSON.stringify(config))}catch(e){}};
function encoderUnwrap(points){
 if(points.length<3||points.length>32)return null;let u=[0],dir=0;
 for(let i=0;i<points.length;i++){let p=points[i];if(!Number.isFinite(p.mm)||!Number.isInteger(p.steps)||p.steps<0||p.steps>=4096)return null;if(!i)continue;if(p.mm<=points[i-1].mm)return null;let d=((p.steps-points[i-1].steps+6144)%4096)-2048;if(Math.abs(d)<2||Math.abs(d)===2048)return null;dir=dir||Math.sign(d);if(Math.sign(d)!==dir)return null;u.push(u.at(-1)+d);if(Math.abs(u.at(-1))>3800)return null;}
 return Math.abs(u.at(-1))>=16?u:null;
}
function validMap(points){if(config.encoder)return !!encoderUnwrap(points);if(points.length<2)return false;const dir=Math.sign(points[1].steps-points[0].steps);return dir!==0&&points.every((p,i)=>Number.isFinite(p.mm)&&Number.isFinite(p.steps)&&(!i||p.mm>points[i-1].mm&&Math.sign(p.steps-points[i-1].steps)===dir))}
function interpolate(f,points){if(!validMap(points)||f<points[0].mm||f>points.at(-1).mm)return null;const u=config.encoder?encoderUnwrap(points):null;if(u&&(!Number.isFinite(config.pulseScale)||Math.abs(config.pulseScale)<1024||Math.abs(config.pulseScale)>100000))return null;for(let i=1;i<points.length;i++){let a=points[i-1],b=points[i];if(f<=b.mm){let m=(f-a.mm)/(b.mm-a.mm);return Math.round(u?(u[i-1]+m*(u[i]-u[i-1]))*config.pulseScale/4096:a.steps+m*(b.steps-a.steps))}}return null}
async function api(path,body){if(!remoteContext)throw Error("Keine Verbindung");if(body)body={...body,client:clientToken};if(usbTransport)return usbRequest(path,body);const opts=body?{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded"},body:new URLSearchParams(body)}:{cache:"no-store"};let r=await fetch(path,{...opts,signal:AbortSignal.timeout(1100)});if(!r.ok)throw Error((await r.text()).slice(0,200)||"Controllerfehler");return r.json()}
function makeProfile(d,mode,request,limits){
  const A=limits.accel,B=limits.decel,V=limits.maxSpeed,k=1/A+1/B;
  if(!finite(d,request,A,B,V)||d<=0||request<=0||A<=0||B<=0||V<=0)throw Error("Fahrtparameter prüfen.");
  const vmax=Math.min(V,Math.sqrt(2*d/k)), tmin=d/vmax+.5*vmax*k;
  let v;
  if(mode==="speed"){if(request>V+1e-6)throw Error("Geschwindigkeit liegt über dem Schlittenlimit.");v=Math.min(request,vmax);}
  else{if(request<tmin-1e-6)throw Error("Fahrtdauer zu kurz. Mindestens "+tmin.toFixed(2)+" s.");const disc=Math.max(0,request*request-2*d*k);v=2*d/(request+Math.sqrt(disc));}
  const ta=v/A,td=v/B,da=.5*v*ta,dd=.5*v*td,dc=Math.max(0,d-da-dd),tc=dc/v,total=ta+tc+td;
  if(!finite(total,v)||total>3600.001)throw Error("Fahrt länger als 3600 Sekunden.");
  return {d,A,B,v,ta,td,da,dd,dc,tc,total};
}
function atTime(q,t){t=clamp(t,0,q.total);if(t<=q.ta)return {s:.5*q.A*t*t,v:q.A*t};if(t<=q.ta+q.tc){let x=t-q.ta;return {s:q.da+q.v*x,v:q.v};}let r=q.total-t;return {s:q.d-.5*q.B*r*r,v:q.B*r};}
function timeAt(q,d){d=clamp(d,0,q.d);if(d<=q.da)return Math.sqrt(2*d/q.A);if(d<=q.da+q.dc)return q.ta+(d-q.da)/q.v;return q.total-Math.sqrt(2*(q.d-d)/q.B);}
function pulseLimit(){return hardwareMode()?(config.sledPulseLimit>0?config.sledPulseLimit:3500):20000;}
function effectiveMaxSpeed(s=config.sled){return Math.min(s.maxSpeed,pulseLimit()*s.calMm/s.calSteps);}
function capture(){let distance=n("distance"),request=driveMode==="speed"?n("velocity"):n("duration"),zs=n("zoomStart"),ze=n("zoomEnd"),f1=n("fromF"),f2=n("toF");
if(!finite(distance,request,zs,ze,f1,f2)||distance<=0||distance>config.sled.length||request<=0||request>3600||zs<0||ze>100||zs>=ze||f1<1||f2<1||f1>2000||f2>2000)throw Error("Bitte gültige Fahrtparameter eingeben.");
const limits={...config.sled,maxSpeed:effectiveMaxSpeed()};
const profile=makeProfile(distance,driveMode,request,limits);
const points=lens().points;
if($("enableZoom").checked&&validMap(points)&&(f1<points[0].mm||f1>points.at(-1).mm||f2<points[0].mm||f2>points.at(-1).mm))throw Error("Brennweite außerhalb der gespeicherten Kennlinie.");
return {lensId:config.activeLensId,distance,duration:profile.total,request,mode:driveMode,zs,ze,f1,f2,zoom:$("enableZoom").checked?1:0,direction,profile};}
function syncInputs(){let len=config.sled.length;for(let id of ["distance","distanceR"])$(id).max=len;
let d=clamp(n("distance")||len,1,len);$("distance").value=d;$("distanceR").value=d;
const vmax=effectiveMaxSpeed();
$("velocity").max=$("velocityR").max=vmax;
if(n("velocity")>vmax)$("velocity").value=$("velocityR").value=vmax;
$("railEnd").textContent="B · "+len+" mm";
$("modeSpeed").classList.toggle("selected",driveMode==="speed");$("modeTime").classList.toggle("selected",driveMode==="time");
$("speedFields").classList.toggle("hidden",driveMode!=="speed");$("durationFields").classList.toggle("hidden",driveMode!=="time");
try{let q=capture().profile;$("speed").textContent=q.v.toFixed(2)+" mm/s";$("totalTime").textContent=q.total.toFixed(2)+" s";$("profileWarning").textContent="";
for(const [id,f] of [["zoomStart","zsOut"],["zoomEnd","zeOut"]]){let k=n(id)/100;$(f).textContent=Math.round(d*k)+" mm · "+timeAt(q,d*k).toFixed(2)+" s";}}catch(e){$("speed").textContent=$("totalTime").textContent="—";$("profileWarning").textContent=e.message;for(const [id,f] of [["zoomStart","zsOut"],["zoomEnd","zeOut"]])$(f).textContent=Math.round(d*n(id)/100)+" mm";}
$("zoomFields").style.opacity=$("enableZoom").checked?1:.45;
for(let id of ["zoomStart","zoomEnd","fromF","toF"])$(id).disabled=locked||!$("enableZoom").checked;
view();
}
function actualFocal(){if(remoteContext&&!online)return "—";if(config.encoder)return online&&remoteStatus?.encoderMapped&&Number.isFinite(remoteStatus.focalActual)?remoteStatus.focalActual.toFixed(1):"—";const a=lens().points;if(!remoteStatus?.zoomRef||!validMap(a))return "—";for(let i=1;i<a.length;i++){let p=a[i-1],q=a[i];if(lensSteps>=Math.min(p.steps,q.steps)&&lensSteps<=Math.max(p.steps,q.steps))return (config.encoderSupported?"~":"")+(p.mm+(q.mm-p.mm)*(lensSteps-p.steps)/(q.steps-p.steps)).toFixed(1);}return "—";}
function view(){updateDock();if(hardwareMode())$("focal").innerHTML=actualFocal()+" <span>mm</span>";let plan=activePlan;try{if(!plan)plan=capture()}catch(e){return}
let offset=hardwareMode()?sledSteps/(config.sled.calSteps/config.sled.calMm):remoteContext?(plan.direction==="ab"?progress*plan.distance:config.sled.length-progress*plan.distance):demoPosition;
let z=plan.zoom?clamp((progress*100-plan.zs)/(plan.ze-plan.zs),0,1):0;
let fraction=clamp(offset/config.sled.length,0,1);
$("pos").innerHTML=(hardwareMode()&&!remoteStatus.homed?"~":"")+offset.toFixed(1)+" <span>mm</span>";$("focal").innerHTML=(hardwareMode()?actualFocal(): (remoteContext?plan.f1+(plan.f2-plan.f1)*z:demoFocal).toFixed(1))+" <span>mm</span>";$("time").innerHTML=elapsed.toFixed(1)+" <span>s</span>";$("percent").innerHTML=Math.round(progress*100)+" <span>%</span>";
$("liveSpeed").textContent=(running?currentSpeed():0).toFixed(2)+" mm/s";
$("camera").style.left=$("cursor").style.left=(fraction*100)+"%";
let origin=hardwareMode()?(Number.isFinite(plan.startMm)?plan.startMm:offset):(Number.isFinite(plan.startMm)?plan.startMm:plan.direction==="ab"?0:config.sled.length);
let left=(plan.direction==="ab"?origin+plan.distance*plan.zs/100:origin-plan.distance*plan.ze/100)/config.sled.length*100;
$("zone").style.left=left+"%";$("zone").style.width=(plan.distance*(plan.ze-plan.zs)/config.sled.length)+"%";$("zone").style.display=plan.zoom?"flex":"none";
$("driveStatus").textContent=hardwareMode()&&online&&!remoteStatus.homed&&!running?(remoteStatus.estop?"NOT-AUS · letzte Position (nicht verifiziert)":"Nicht referenziert"):remoteContext&&!online?"Werte nicht aktuell":pausedNow()?"Pause · Weiter ab Istposition":brakingNow()?"Bremst":running?(hardwareMode()&&remoteStatus.motion==="home"?(remoteStatus.homePhase||"Referenzfahrt"):hardwareMode()&&remoteStatus.motion==="zoomRef"?"Zoom-Referenzfahrt":hardwareMode()&&remoteStatus.motion==="jog"?"Achse verfährt":hardwareMode()&&remoteStatus.motion==="rapid"?"Eilgang":"Fahrt läuft"):hardwareMode()&&remoteStatus.homed&&!activePlan?referenceText(remoteStatus):progress>=1?"Fahrt abgeschlossen":progress>0?"Gestoppt":"Bereit";renderConsole();updateDock();
}
function lock(on){locked=on;for(let id of ["ab","ba","distance","distanceR","duration","durationR","velocity","velocityR","modeSpeed","modeTime","enableZoom","start","reset","sledLen","calMm","calSteps","maxSpeed","homeSpeed","rapidSpeed","accel","decel","pitch","teeth","fullSteps","microsteps","gear","calcBelt","saveSled","homeSled","setSledB","lensName","lensF","pointSteps","encoderScale","saveEncoderScale","savePoint","zeroLens","takePosition","cancelPoint","newLens","copyLens","deleteLens","renameLens","lensProfile","driveLens"])$(id).disabled=on;for(let e of document.querySelectorAll("[data-sj],[data-zj],[data-delete],[data-edit]"))e.disabled=on;$("newLens").disabled=$("copyLens").disabled=on||config.lenses.length>=12;$("deleteLens").disabled=on||config.lenses.length<=1;syncInputs()}
function setPointMode(old=null){editingOriginal=old;const isEdit=old!==null;$("pointMode").textContent=isEdit?"Punkt bearbeiten · "+old+" mm":"Neuer Kalibrierungspunkt";$("savePoint").textContent=isEdit?"Änderung speichern":"Punkt speichern";$("cancelPoint").classList.toggle("hidden",!isEdit);if(!isEdit)$("pointSteps").value=hardwareMode()&&config.encoder?(remoteStatus?.encoderRaw??0):lensSteps;}
function editPoint(mm){if(locked)return;let p=lens().points.find(x=>x.mm===mm);if(!p)return;setPointMode(mm);$("lensF").value=p.mm;$("pointSteps").value=p.steps;msg("Kalibrierungspunkt bearbeiten · "+p.mm+" mm");}
function renderProfiles(){
  let current=lens(),changed=displayedLensId!==current.id;
  for(let id of ["driveLens","lensProfile"]){let sel=$(id);sel.replaceChildren();for(let p of config.lenses){let opt=document.createElement("option");opt.value=p.id;opt.textContent=p.name;sel.append(opt)}sel.value=current.id;}
  $("profileCount").textContent=config.lenses.length+" / 12";
  $("lensName").value=current.name;
  $("newLens").disabled=$("copyLens").disabled=locked||config.lenses.length>=12;
  $("deleteLens").disabled=locked||config.lenses.length<=1;
  let points=current.points,ok=validMap(points),lo=ok?points[0].mm:1,hi=ok?points.at(-1).mm:2000;
  for(let id of ["fromF","toF"]){$(id).min=lo;$(id).max=hi;if(ok){$(id).value=changed?(id==="fromF"?lo:hi):clamp(n(id),lo,hi);}}
  $("driveLensStatus").textContent=ok?lo+"–"+hi+" mm · "+points.length+" Punkte":"Nicht kalibriert";
  if(changed){displayedLensId=current.id;setPointMode(null);if(ok)$("lensF").value=lo;}
}
function drawMap(){let arr=lens().points;$("mapcount").textContent=arr.length+" Punkte";let table=$("pointRows");table.replaceChildren();if(!arr.length){let tr=document.createElement("tr"),td=document.createElement("td");td.colSpan=3;td.textContent="Noch keine Punkte gespeichert";tr.append(td);table.append(tr)}
for(let p of arr){let tr=document.createElement("tr"),td1=document.createElement("td"),td2=document.createElement("td"),td3=document.createElement("td"),edit=document.createElement("button"),del=document.createElement("button");td1.textContent=p.mm+" mm";td2.textContent=p.steps;edit.textContent="Bearbeiten";edit.dataset.edit=p.mm;edit.disabled=locked;edit.onclick=()=>editPoint(p.mm);del.textContent="Löschen";del.dataset.delete=p.mm;del.disabled=locked;del.onclick=()=>deletePoint(p.mm).catch(e=>msg(e.message));td3.append(edit,del);tr.append(td1,td2,td3);table.append(tr)}
$("mappingStatus").textContent=validMap(arr)?"Interpolation bereit":"Nicht kalibriert";$("lensSteps").textContent=lensSteps;
let ok=validMap(arr);$("driveLensStatus").textContent=ok?arr[0].mm+"–"+arr.at(-1).mm+" mm · "+arr.length+" Punkte":"Nicht kalibriert";
}
function renderConfig(){$("encoderScale").value=config.pulseScale||0;let s=config.sled;$("sledLen").value=s.length;$("calMm").value=s.calMm;$("calSteps").value=s.calSteps;$("maxSpeed").value=s.maxSpeed;$("homeSpeed").value=s.homeSpeed;$("rapidSpeed").value=s.rapidSpeed;$("accel").value=s.accel;for(let k of ["decel","pitch","teeth","fullSteps","microsteps","gear"])$(k).value=s[k]??defaults.sled[k];updateScale();renderProfiles();drawMap();syncInputs()}
function updateScale(){let ratio=n("calSteps")/n("calMm");const cap=effectiveMaxSpeed({maxSpeed:n("maxSpeed"),calMm:n("calMm"),calSteps:n("calSteps")});$("effectiveHome").textContent=Number.isFinite(ratio)&&ratio>0?Math.min(n("homeSpeed"),n("maxSpeed"),2000/ratio).toFixed(2)+" mm/s":"—";$("effectiveRapid").textContent=Number.isFinite(cap)&&cap>0?Math.min(n("rapidSpeed"),cap).toFixed(1)+" mm/s":"—";$("effectiveSpeed").textContent=Number.isFinite(cap)&&cap>0?cap.toFixed(1)+" mm/s":"—";$("stepsPerMm").textContent=Number.isFinite(ratio)?ratio.toFixed(3)+" Schritte/mm":"—";$("sledSteps").textContent=sledSteps;$("sledCalPos").innerHTML=(sledSteps/(config.sled.calSteps/config.sled.calMm)).toFixed(1)+" <span>mm</span>";$("limitA").textContent=hardwareMode()?(remoteStatus.limitA?"OFFEN / aktiv":"Geschlossen"):sledSteps===0?"Aktiv (Demo)":"Frei";$("limitB").textContent=hardwareMode()?(remoteStatus.limitB?"OFFEN / aktiv":"Geschlossen"):sledSteps>=Math.round(config.sled.length*config.sled.calSteps/config.sled.calMm)?"Aktiv (Demo)":"Frei";}
function validStatus(r){return r&&r.device==="ESP32"&&(r.mode!=="hardware"||["armed","homed","zoomRef","limitA","limitB","estop"].every(k=>typeof r[k]==="boolean"))&&(r.mode==="simulation"||r.mode==="hardware")&&typeof r.running==="boolean"&&finite(r.progress,r.sledSteps,r.lensSteps)&&r.progress>=0&&r.progress<=1&&(!r.running||(r.mode==="hardware"&&["home","jog","zoomRef"].includes(r.motion))||(r.plan&&r.plan.profile&&Number.isFinite(r.elapsed)));}
async function refresh(){
  if(!remoteContext||busy||refreshing)return;refreshing=true;
  try{
    const r=await api("/api/status");if(!validStatus(r))throw Error("Keine gültige ESP32-Statusantwort");
    if(r.mode==="hardware"&&r.armed&&ownArm){await api("/api/heartbeat",{});}
    if(!hasRemoteConfig||(r.encoderEnabled!==undefined&&r.encoderEnabled!==config.encoder)||(r.lensRevision!==undefined&&Number(r.lensRevision)!==config.lensRevision)||(r.sledRevision!==undefined&&Number(r.sledRevision)!==config.sledRevision)){let full=Math.abs(n("distance")-config.sled.length)<.001;let c=await api("/api/config");config=normalizeConfig(c);if(full)$("distance").value=config.sled.length;hasRemoteConfig=true;renderConfig();}
    const wasHardware=hardwareMode();remoteStatus=r;if(!wasHardware&&hardwareMode())syncInputs();lastSeen=performance.now();progress=r.progress;elapsed=r.elapsed||0;running=r.running;
    if(r.plan&&r.plan.profile)activePlan=r.plan;else activePlan=null;
    if(r.mode==="hardware"&&r.motion==="home"&&r.running){lastLive="Auto-Referenz läuft";}
    if(r.mode==="hardware"&&!r.running&&lastLive==="Auto-Referenz läuft"){lastLive=r.homed?"Auto-Referenz abgeschlossen · "+referenceText(r):(r.fault||"Referenz abgebrochen");logEvent(lastLive);}
    sledSteps=r.sledSteps;lensSteps=r.lensSteps;
    setConnection("connected");if((running||pausedNow())!==locked)lock(running||pausedNow());
    $("lensSteps").textContent=lensSteps;updateScale();view();
  }catch(e){setConnection("disconnected");view();}
  finally{refreshing=false;}
}
const actionLabels={"/api/start":"Fahrt starten","/api/stop":"Motoren stromlos","/api/pause":"Fahrt pausieren","/api/reset":"Fahrt zurücksetzen","/api/sled/config":"Schlittenprofil speichern","/api/lens/point":"Objektivpunkt speichern","/api/lens/delete":"Objektivpunkt löschen","/api/lens/new":"Objektiv anlegen","/api/lens/copy":"Objektiv kopieren","/api/lens/select":"Objektiv auswählen","/api/lens/rename":"Objektiv umbenennen","/api/lens/remove":"Objektiv entfernen","/api/home":"Referenz setzen","/api/jog":"Achse verfahren","/api/rapid":"Eilgang zum Startpunkt","/api/network/connect":"Router verbinden","/api/network/disconnect":"Router trennen"};
async function op(path,body,onLocal){
  if(busy)throw Error("Controller beschäftigt");
  if(remoteContext&&!online)throw Error("Controller nicht erreichbar");
  busy=true;
  const label=actionLabels[path]||path;
  const detail=path==="/api/jog"?" · "+(body.axis==="sled"?"Schlitten":"Zoom")+" "+body.steps+" Schritte":"";
  logEvent((remoteContext?"CMD":"DEMO")+" › "+label+detail);
  try{
    let r;
    if(online){r=await api(path,body);
      if(validStatus(r)){remoteStatus=r;running=r.running;progress=r.progress;elapsed=r.elapsed||0;activePlan=r.plan||null;sledSteps=r.sledSteps;lensSteps=r.lensSteps;if((running||pausedNow())!==locked)lock(running||pausedNow());}
      if(r.sledSteps!==undefined){sledSteps=r.sledSteps;lensSteps=r.lensSteps;}
      if(r.config){config=normalizeConfig(r.config);store();renderConfig();}
      else if(r.sledSteps!==undefined){updateScale();drawMap();}
    }else onLocal?.();
    logEvent((remoteContext?"ACK":"DEMO")+" · "+label);
    if(!running){lastLive=label+" · OK";renderConsole();}view();
    return r;
  }catch(e){msg("FEHLER · "+e.message);throw e;}finally{busy=false;}
}

let paramFeedbackTimer=null,paramFeedbackBusy=false,paramFeedbackPending=false;
function scheduleDriveFeedback(){
  if(!online||locked)return;
  clearTimeout(paramFeedbackTimer);
  paramFeedbackTimer=setTimeout(sendDriveFeedback,180);
}
async function sendDriveFeedback(){
  if(!remoteContext||!online||locked||running)return;
  if(paramFeedbackBusy){paramFeedbackPending=true;return;}
  if(busy){scheduleDriveFeedback();return;}
  let params;
  try{const {profile,...values}=capture();params=values;}catch(e){return;}
  paramFeedbackBusy=true;
  try{
    const reply=await api("/api/params",params);
    if(reply.accepted===true)logEvent("ACK · Fahrtparameter geprüft");
  }catch(e){logEvent("Fahrtparameter nicht bestätigt · "+e.message);}
  finally{
    paramFeedbackBusy=false;
    if(paramFeedbackPending){paramFeedbackPending=false;scheduleDriveFeedback();}
  }
}

function bind(id,fn){$(id).addEventListener("click",()=>Promise.resolve().then(fn).catch(e=>msg(e.message)))}
for(let b of document.querySelectorAll("[data-page]"))b.onclick=()=>{document.querySelectorAll("[data-page]").forEach(x=>x.classList.toggle("active",x===b));document.querySelectorAll(".view").forEach(x=>x.classList.toggle("active",x.id===b.dataset.page));currentPage=b.dataset.page;$("viewport").scrollTop=0;updateDock()};
for(let id of ["distance","duration","velocity"]){$(id).oninput=()=>{if($(id).value!==""){$(id+"R").value=$(id).value;syncInputs()}};$(id+"R").oninput=()=>{$(id).value=$(id+"R").value;syncInputs()}}
for(let id of ["zoomStart","zoomEnd"]){$(id).oninput=()=>{if(n("zoomStart")>=n("zoomEnd")){if(id==="zoomStart")$("zoomStart").value=n("zoomEnd")-1;else $("zoomEnd").value=n("zoomStart")+1}syncInputs()}}
for(let id of ["distance","duration","velocity","distanceR","durationR","velocityR","zoomStart","zoomEnd"])$(id).onchange=scheduleDriveFeedback;
for(let id of ["enableZoom","fromF","toF"])$(id).onchange=()=>{syncInputs();scheduleDriveFeedback()};
bind("modeSpeed",()=>{driveMode="speed";activePlan=null;progress=elapsed=0;syncInputs();scheduleDriveFeedback()});bind("modeTime",()=>{driveMode="time";activePlan=null;progress=elapsed=0;syncInputs();scheduleDriveFeedback()});
for(let v of ["ab","ba"])bind(v,()=>{direction=v;progress=elapsed=0;activePlan=null;$("ab").classList.toggle("selected",v==="ab");$("ba").classList.toggle("selected",v==="ba");syncInputs();scheduleDriveFeedback()});
bind("armMotors",async()=>{if(!hardwareMode()||!online)return;if(!confirm("Nur nach mechanischer Prüfung, Endschaltertest und funktionsfähigem unabhängigem Not-Aus freigeben. Abstand halten. Motoren können Haltemoment aufbauen."))return;const r=await op("/api/arm",{confirm:"yes"});ownArm=!!r?.armed;updateDock();msg(ownArm?"Motorfreigabe aktiv":"Nicht freigegeben");});
bind("disarmMotors",async()=>{await op("/api/disarm",{});ownArm=false;running=false;lock(false);view();msg("Motoren deaktiviert · letzte Position gespeichert · neu referenzieren");});
async function referenceZoom(){const f=n("fromF");if(hardwareMode()&&!confirm("Zoommotor referenziert sich (AS5600) oder nutzt die manuelle Referenz und fährt langsam zur kalibrierten Startbrennweite. Objektivanschläge frei?"))return;await op("/api/lens/position",{mm:f,confirm:"yes"},()=>{const target=interpolate(f,lens().points);if(target===null)throw Error("Objektiv zuerst kalibrieren");lensSteps=target;demoFocal=f;demoZoomRef=true;drawMap()});}
bind("gotoZoomStart",referenceZoom);bind("zoomAutoRef",async()=>{if(hardwareMode()&&config.encoder){await op("/api/home",{axis:"lens",confirm:"yes"});msg("Zoom referenziert");}else if(!remoteContext){demoZoomRef=true;view();}else await referenceZoom();});
bind("start",async()=>{clearTimeout(paramFeedbackTimer);paramFeedbackPending=false;
  if(pausedNow()){await op("/api/start",{},demoResume);msg("Fahrt wird ab aktueller Position fortgesetzt");return;}
  if(!remoteContext&&!demoAtStart())throw Error("Zuerst Eilgang zum gewählten Startpunkt");
  let p=capture(),{profile,...params}=p;lastPhase=lastZoomPhase="";
  await op("/api/start",params,()=>demoStart(p));msg("Fahrt gestartet");
});
bind("stop",async()=>{const hard=hardwareMode()&&typeof remoteStatus.paused!=="boolean";await op(hard?"/api/stop":"/api/pause",{},demoPause);msg(hard?"Firmware aktualisieren · keine Pausenfunktion":brakingNow()?"Bremst kontrolliert":"Fahrt gestoppt");});
bind("reset",async()=>{await op("/api/reset",{},()=>{demoPaused=demoBraking=false;demoSpeed=0;});running=false;activePlan=null;progress=elapsed=0;lock(false);view();msg("Fahrt verworfen · Position unverändert");});
for(let id of ["calMm","calSteps","maxSpeed","homeSpeed","rapidSpeed"])$(id).oninput=updateScale;
bind("calcBelt",()=>{let pitch=n("pitch"),teeth=n("teeth"),full=n("fullSteps"),micro=n("microsteps"),gear=n("gear");if(!finite(pitch,teeth,full,micro,gear)||[pitch,teeth,full,micro,gear].some(v=>v<=0))throw Error("Zahnriemenparameter prüfen.");$("calMm").value=(pitch*teeth).toFixed(3);$("calSteps").value=(full*micro*gear).toFixed(3);updateScale();msg("Theoretische Auflösung übernommen. Nachmessen und Profil speichern.")});
bind("saveSled",async()=>{let s={length:n("sledLen"),calMm:n("calMm"),calSteps:n("calSteps"),maxSpeed:n("maxSpeed"),homeSpeed:n("homeSpeed"),rapidSpeed:n("rapidSpeed"),accel:n("accel"),decel:n("decel"),pitch:n("pitch"),teeth:n("teeth"),fullSteps:n("fullSteps"),microsteps:n("microsteps"),gear:n("gear")};if(!finite(...Object.values(s))||Object.values(s).some(v=>v<=0)||s.length>20000||s.calMm>20000||s.calSteps>10000000||s.maxSpeed>1000||s.homeSpeed<.1||s.homeSpeed>30||s.rapidSpeed<.1||s.rapidSpeed>1000||s.accel>10000||s.decel>10000||s.pitch>25||s.teeth>300||s.fullSteps>1000||s.microsteps>256||s.gear>1000||s.length*s.calSteps/s.calMm>1e9)throw Error("Ungültige Schlittenparameter.");await op("/api/sled/config",s,()=>{config.sled=s;store();renderConfig()});msg("Schlittenprofil gespeichert")});
for(let b of document.querySelectorAll("[data-sj]"))b.onclick=()=>op("/api/jog",{axis:"sled",steps:b.dataset.sj},()=>{sledSteps=clamp(sledSteps+Number(b.dataset.sj),0,Math.round(config.sled.length*config.sled.calSteps/config.sled.calMm));demoPosition=sledSteps*config.sled.calMm/config.sled.calSteps;updateScale()}).catch(()=>{});
for(let b of document.querySelectorAll("[data-zj]"))b.onclick=async()=>{try{await op("/api/jog",{axis:"lens",steps:b.dataset.zj},()=>{lensSteps+=Number(b.dataset.zj);drawMap()});if(editingOriginal===null)$("pointSteps").value=hardwareMode()&&config.encoder?remoteStatus?.encoderRaw??0:lensSteps;}catch(e){msg(e.message)}};
async function referenceSled(side="a"){
  if(hardwareMode()&&(side==="a"?remoteStatus.refA:remoteStatus.refB)||!remoteContext&&(side==="a"?demoRefA:demoRefB))return;
  if(locked||remoteContext&&!online||hardwareMode()&&(!ownArm||!remoteStatus.armed||remoteStatus.estop||remoteStatus.limitA&&remoteStatus.limitB))throw Error("Referenz nicht möglich. Verbindung, Freigabe und Endschalter prüfen.");
  if(hardwareMode()&&!confirm("Auto-Referenz "+side.toUpperCase()+": Endschalter suchen, freifahren, langsam erneut anfahren und freifahren. Schiene frei und Not-Aus bereit?"))return;
  activePlan=null;
  await op("/api/home",{axis:"sled",side,confirm:"yes"},()=>{sledSteps=side==="a"?0:Math.round(config.sled.length*config.sled.calSteps/config.sled.calMm);demoPosition=side==="a"?0:config.sled.length;if(side==="a")demoRefA=true;else demoRefB=true;progress=0;elapsed=0;direction=side==="a"?"ab":"ba";$("ab").classList.toggle("selected",direction==="ab");$("ba").classList.toggle("selected",direction==="ba");updateScale();syncInputs()});
  if(running)lastLive="Auto-Referenz läuft";else if(!remoteContext)msg("Demo · "+side.toUpperCase()+" referenziert");
  view();
}
bind("homeSled",()=>referenceSled("a"));bind("autoHome",()=>referenceSled("a"));
bind("setSledB",()=>referenceSled("b"));bind("autoHomeB",()=>referenceSled("b"));
bind("gotoStart",async()=>{
  if(locked)throw Error("Fahrt läuft");
  const side=direction==="ab"?"a":"b";
  if(hardwareMode()&&!confirm("Eilgang zu "+side.toUpperCase()+" ohne Zoom. Schiene frei und Not-Aus bereit?"))return;
  await op("/api/rapid",{side,confirm:"yes"},()=>{let target=side==="a"?0:config.sled.length,d=Math.abs(target-demoPosition);if(d<.001)return;let vmax=Math.min(config.sled.rapidSpeed,effectiveMaxSpeed());demoStart({distance:d,direction:target>demoPosition?"ab":"ba",zoom:0,zs:0,ze:100,f1:demoFocal,f2:demoFocal,profile:makeProfile(d,"speed",vmax,{...config.sled,maxSpeed:effectiveMaxSpeed()})});});
  view();
});
function persistLenses(){config.lensRevision++;store();renderConfig();}
function nextId(){return String(Math.max(0,...config.lenses.map(p=>Number(p.id)||0))+1)}
async function selectLens(id){if(id===config.activeLensId)return;if(locked)throw Error("Fahrt zuerst stoppen");await op("/api/lens/select",{id},()=>{if(!config.lenses.some(p=>p.id===id))throw Error("Objektiv nicht gefunden");config.activeLensId=id;persistLenses()});setPointMode(null);msg("Objektiv ausgewählt · "+lens().name);}
for(let id of ["lensProfile","driveLens"])$(id).onchange=()=>selectLens($(id).value).catch(e=>{renderProfiles();msg(e.message)});
bind("newLens",async()=>{if(config.lenses.length>=12)throw Error("Maximal 12 Objektive");await op("/api/lens/new",{name:"Neues Objektiv"},()=>{const id=nextId();config.lenses.push({id,name:"Neues Objektiv",points:[]});config.activeLensId=id;persistLenses()});setPointMode(null);msg("Neues Objektiv angelegt");});
bind("copyLens",async()=>{if(config.lenses.length>=12)throw Error("Maximal 12 Objektive");let stem=lens().name;while(encodeURIComponent(stem+" (Kopie)").replace(/%[0-9A-F]{2}/g,"x").length>64)stem=Array.from(stem).slice(0,-1).join("");let name=stem+" (Kopie)";await op("/api/lens/copy",{id:config.activeLensId,name},()=>{const id=nextId();config.lenses.push({id,name,points:structuredClone(lens().points)});config.activeLensId=id;persistLenses()});setPointMode(null);msg("Objektiv kopiert");});
bind("renameLens",async()=>{let name=$("lensName").value.trim();if(!name||name.length>64)throw Error("Objektivname prüfen");await op("/api/lens/rename",{id:config.activeLensId,name},()=>{lens().name=name;persistLenses()});msg("Objektivname gespeichert");});
bind("deleteLens",async()=>{if(config.lenses.length<=1)throw Error("Mindestens ein Objektiv muss erhalten bleiben");if(!confirm("Objektiv „"+lens().name+"“ inklusive Kalibrierung löschen?"))return;await op("/api/lens/remove",{id:config.activeLensId},()=>{config.lenses=config.lenses.filter(p=>p.id!==config.activeLensId);config.activeLensId=config.lenses[0].id;persistLenses()});setPointMode(null);msg("Objektiv gelöscht");});
bind("zeroLens",async()=>{if(!confirm(hardwareMode()?(config.encoder?"Aktuelle AS5600-Position als Motorreferenz übernehmen? Keine Bewegung.":"Zoomring steht exakt an der eingelernten Nullmarke? Motorposition auf Null setzen, keine Bewegung."):"Virtuelle Motorposition auf Null setzen? Die Kalibrierung bleibt gespeichert."))return;await op("/api/home",{axis:"lens",confirm:"yes"},()=>{lensSteps=0;demoZoomRef=true;drawMap()});if(editingOriginal===null)$("pointSteps").value=hardwareMode()&&config.encoder?remoteStatus?.encoderRaw??0:lensSteps;msg("Referenz gesetzt · Kennlinie erhalten");});
bind("takePosition",()=>{$("pointSteps").value=hardwareMode()&&config.encoder?remoteStatus.encoderRaw:lensSteps;msg(hardwareMode()&&config.encoder?"Aktueller Sensorwert angezeigt. Speichern liest erneut direkt vom Sensor.":"Motorposition übernommen");});
async function switchEncoder(enabled){
  if(!online||!hardwareMode()||!config.encoderSupported)throw Error("Mit Firmware v0.7 verbinden");
  if(remoteStatus.armed||remoteStatus.running)throw Error("Motoren zuerst sperren");
  if(config.encoder===enabled)return;
  if(!confirm(enabled?"AS5600 einschalten? Die Sensor-Kalibrierung wird geladen.":"AS5600 ausschalten? Schritt-Kalibrierung wird geladen; keine Ist-Positionsüberwachung. Nach jedem Neustart manuell referenzieren."))return;
  await op("/api/encoder/mode",{enabled:enabled?1:0});setPointMode(null);displayedLensId=null;await refresh();msg(enabled?"AS5600 EIN":"AS5600 AUS · Schrittzählung");
}
bind("encoderOn",()=>switchEncoder(true));bind("encoderOff",()=>switchEncoder(false));
bind("saveEncoderScale",async()=>{let scale=n("encoderScale");if(!Number.isFinite(scale)||Math.abs(scale)<1024||Math.abs(scale)>100000)throw Error("1024–100000 Pulse pro Sensorumdrehung mit richtigem Vorzeichen angeben");await op("/api/encoder/scale",{scale},()=>{config.pulseScale=scale;store();});msg("Übersetzung gespeichert");});
bind("cancelPoint",()=>setPointMode(null));
bind("savePoint",async()=>{
  let mm=n("lensF"),steps=hardwareMode()?(config.encoder?0:lensSteps):n("pointSteps"),old=editingOriginal,points=lens().points;
  if(hardwareMode()&&config.encoder&&(!remoteStatus.encoderOK||remoteStatus.armed))throw Error("Motoren sperren und Sensor prüfen");
  if(!finite(mm,steps)||mm<1||mm>2000||!Number.isInteger(steps)||Math.abs(steps)>10000000)throw Error("Brennweite und ganzzahlige Motorschritte prüfen");
  mm=Math.round(mm*1000)/1000;
  if(points.some(p=>Math.abs(p.mm-mm)<.0005&&(old===null||Math.abs(p.mm-old)>=.0005)))throw Error("Brennweite bereits vorhanden. Bestehenden Punkt bearbeiten.");
  if(old===null&&points.length>=32)throw Error("Maximal 32 Kalibrierungspunkte");
  const body=hardwareMode()&&config.encoder?{id:config.activeLensId,mm,capture:"yes"}:{id:config.activeLensId,mm,steps};if(old!==null)body.oldMm=old;
  await op("/api/lens/point",body,()=>{if(old!==null)lens().points=lens().points.filter(p=>Math.abs(p.mm-old)>=.0005);lens().points.push({mm,steps});lens().points.sort((a,b)=>a.mm-b.mm);persistLenses()});
  setPointMode(null);msg(old===null?"Kalibrierungspunkt gespeichert":"Kalibrierungspunkt angepasst");
});
async function deletePoint(mm){if(locked)throw Error("Fahrt zuerst stoppen");await op("/api/lens/delete",{id:config.activeLensId,mm},()=>{lens().points=lens().points.filter(p=>p.mm!==mm);persistLenses()});if(editingOriginal===mm)setPointMode(null);msg("Kalibrierungspunkt gelöscht");}
function canSwitch(){if((!remoteContext||online)&&(running||pausedNow()||hardwareMode()&&remoteStatus.armed))throw Error("Motoren zuerst sperren / stoppen.");}
function privateIp(ip){const p=ip.split(".");if(p.length!==4||!p.every(x=>/^([0-9]|[1-9][0-9]{1,2})$/.test(x)&&Number(x)<=255))return false;const a=p.map(Number);return a[0]===10||a[0]===172&&a[1]>=16&&a[1]<=31||a[0]===192&&a[1]===168;}
function selectTransport(mode,ip=""){
  canSwitch();
  if(nativeApp){MotionApp.selectTransport(mode,ip);return}
  if(mode==="usb"){$("netInfo").textContent="USB benötigt die native Android-App (APK). Browser: WLAN direkt / Router.";if(!$("networkDialog").open)$("networkDialog").showModal();return}
  if(mode==="demo"){if(remoteContext)location.assign("/?demo=1");return}
  if(mode==="direct")location.assign("http://192.168.4.1/");
  if(mode==="router"){if(!privateIp(ip))throw Error("Lokale IPv4-Adresse eingeben.");location.assign("http://"+ip+"/");}
}
async function showNetwork(){
  $("routerFields").classList.toggle("hidden",!online);
  $("wifiSettings").classList.toggle("hidden",!nativeApp);
  if(!online){$("netInfo").textContent="WLAN direkt: Tablet mit Hanny-Motion verbinden (192.168.4.1). Für Router die lokale Controller-IP eingeben.";return;}
  try{let net=await api("/api/network");$("netInfo").textContent="Direkt: "+net.apIp+" · Router: "+(net.connected?net.routerSsid+" / "+net.routerIp:net.routerSsid?"Verbindung ausstehend":"Nicht verbunden");if(net.routerSsid)$("ssid").value=net.routerSsid;if(net.connected&&privateIp(net.routerIp))$("routerIp").value=net.routerIp;}catch(e){$("netInfo").textContent=e.message}
}
async function openNetwork(){if(!$("networkDialog").open)$("networkDialog").showModal();await showNetwork();}
bind("connection",openNetwork);bind("modeRouter",openNetwork);
bind("modeDirect",()=>selectTransport("direct"));bind("modeDemo",()=>selectTransport("demo"));
bind("modeUSB",()=>{if(!nativeApp){$("routerFields").classList.toggle("hidden",!online);$("wifiSettings").classList.toggle("hidden",true);}selectTransport("usb");});
bind("connectRouter",()=>{const ip=$("routerIp").value.trim();if(!privateIp(ip))throw Error("Lokale IPv4-Adresse eingeben.");try{localStorage.setItem("motion-router-ip",ip)}catch(e){}selectTransport("router",ip);});
bind("wifiSettings",()=>{canSwitch();if(nativeApp)MotionApp.wifiSettings();});
bind("closeNet",()=>$("networkDialog").close());
try{$("routerIp").value=localStorage.getItem("motion-router-ip")||""}catch(e){}
bind("joinRouter",async()=>{canSwitch();const ssid=$("ssid").value.trim(),password=$("password").value;if(!ssid)throw Error("WLAN-Namen eingeben");try{await op("/api/network/connect",{ssid,password});$("netInfo").textContent="Verbinde mit "+ssid+" …";setTimeout(showNetwork,4000)}finally{$("password").value=""}});
bind("leaveRouter",async()=>{canSwitch();await op("/api/network/disconnect",{});$("netInfo").textContent="Router getrennt. Direktverbindung aktiv.";});
bind("toggleLog",()=>{const was=$("toggleLog").getAttribute("aria-expanded")==="true";$("toggleLog").setAttribute("aria-expanded",String(!was));$("toggleLog").textContent=was?"Log ▾":"Log ▴";$("logBody").classList.toggle("hidden",was);if(!was)$("logBody").scrollTop=$("logBody").scrollHeight;});
bind("clearLog",()=>{historyLines.length=0;$("logLines").textContent="";});
function backgroundStop(){if(hardwareMode()&&ownArm){ownArm=false;api("/api/stop",{}).catch(()=>{});updateDock();}}
if(typeof document.addEventListener==="function")document.addEventListener("visibilitychange",()=>{if(document.visibilityState==="hidden")backgroundStop()});
if(typeof window!=="undefined")window.motionBackgroundStop=backgroundStop;
renderConfig();logEvent("Motion Control v0.10 · lokale Demo bereit");renderConsole();updateDock();
setInterval(()=>{if(!remoteContext&&running)demoTick()},50);
if(!demoOverride&&(usbTransport||(location.protocol==="http:"&&location.hostname!=="localhost"&&location.hostname!=="127.0.0.1"))){
  remoteContext=true;setConnection("connecting");refresh();
  setInterval(refresh,usbTransport?500:300);
  setInterval(()=>{if(online&&!busy&&!refreshing&&performance.now()-lastSeen>(usbTransport?3000:1800)){setConnection("disconnected");view()}},250);
}
</script></body></html>
)MOTIONUI";
