const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(require('node:path').join(__dirname,'../mobile/app/src/main/assets/index.html'),'utf8');
const code=html.match(/<script>([\s\S]+)<\/script>/)[1];
const els=new Map();
class El {
 constructor(){this.value='';this.checked=false;this.style={};this.textContent='';this.innerHTML='';this.classList={toggle(){},add(){},remove(){}};this.disabled=false;this.dataset={};this.attrs={};}
 setAttribute(k,v){this.attrs[k]=v}
 getAttribute(k){return this.attrs[k]}
 addEventListener(n,f){this[n]=f}
 replaceChildren(){}
 append(){}
 showModal(){this.open=true}
 close(){this.open=false}
}
for(const match of html.matchAll(/<[^>]+\bid="([^"]+)"[^>]*>/g)){const el=new El();const value=match[0].match(/\bvalue="([^"]*)"/);if(value)el.value=value[1];el.checked=/\bchecked\b/.test(match[0]);els.set(match[1],el);}
let data={},clock=1000;
const mockDocument={getElementById(id){assert.ok(els.has(id),'Unknown element '+id);return els.get(id)},querySelectorAll(){return[]},createElement(){return new El()}};
const ctx=vm.createContext({document:mockDocument,structuredClone,localStorage:{getItem:k=>data[k],setItem:(k,v)=>data[k]=v},location:{protocol:'file:',hostname:''},setInterval:()=>0,setTimeout:()=>0,performance:{now:()=>clock},confirm:()=>true,console,URLSearchParams,Math});
vm.runInContext(code,ctx);
const run=x=>vm.runInContext(x,ctx);
assert.equal(run('validMap([{mm:24,steps:0},{mm:50,steps:1000},{mm:105,steps:2700}])'),true);
assert.equal(run('interpolate(37,[{mm:24,steps:0},{mm:50,steps:1000},{mm:105,steps:2700}])'),500);
assert.equal(run('interpolate(37,[{mm:24,steps:0},{mm:50,steps:-1000},{mm:105,steps:-2700}])'),-500);
assert.equal(run('interpolate(106,[{mm:24,steps:0},{mm:105,steps:1000}])'),null);
assert.equal(run('validMap([{mm:24,steps:0},{mm:50,steps:1000},{mm:105,steps:500}])'),false);
assert.equal(run('capture().distance'),1000);
assert.equal(run('effectiveMaxSpeed()'),200);
run('$("velocity").value="200";syncInputs()');
assert.equal(run('capture().profile.v'),200);
assert.equal(run('capture().profile.total'),7.5);
run('remoteContext=true;remoteStatus={mode:"hardware"};config.sledPulseLimit=20000');
assert.equal(run('effectiveMaxSpeed()'),200);
run('config.sled.calSteps=6400');
assert.equal(run('effectiveMaxSpeed()'),125);
run('config.sled.calSteps=3200;config.sledPulseLimit=0');
assert.equal(run('effectiveMaxSpeed()'),43.75);
run('remoteContext=false;remoteStatus=null;$("velocity").value="50";syncInputs()');
console.log('PASS: 200 mm/s, pulse-budget limit, older firmware fallback');

run('progress=.5;demoPosition=500;demoFocal=64.5;view()');assert.match(els.get('pos').innerHTML,/500.0/);assert.match(els.get('focal').innerHTML,/64.5/);
run('direction="ba";progress=.25;demoPosition=750;view()');assert.match(els.get('pos').innerHTML,/750.0/);
els.get('zoomStart').value='90';els.get('zoomEnd').value='50';assert.throws(()=>run('capture()'));
assert.ok(Math.abs(run('makeProfile(1000,"speed",50,{maxSpeed:60,accel:80,decel:40}).total')-20.9375)<1e-8);
assert.ok(Math.abs(run('makeProfile(1000,"time",25,{maxSpeed:60,accel:80,decel:40}).total')-25)<1e-8);
assert.throws(()=>run('makeProfile(1000,"time",2,{maxSpeed:60,accel:80,decel:40})'));
assert.throws(()=>run('makeProfile(1000,"speed",61,{maxSpeed:60,accel:80,decel:40})'));
assert.ok(run('makeProfile(10,"speed",60,{maxSpeed:60,accel:80,decel:40}).tc')<1e-8);
assert.ok(Math.abs(run('(()=>{let q=makeProfile(1000,"speed",50,{maxSpeed:60,accel:80,decel:40});return atTime(q,timeAt(q,800)).s;})()')-800)<1e-8);
console.log('PASS: JS execution with test DOM, parameter validation, forward/reverse position, focal interpolation, monotonic mapping, no extrapolation, speed/time profiles, position/time inverse.');

(async()=>{
  run('remoteContext=true;location.hostname="192.168.4.1";setConnection("connecting")');
  assert.equal(els.get('connection').dataset.state,'connecting');
  run('api=async(path)=>path==="/api/config"?structuredClone(config):({device:"ESP32",mode:"simulation",running:false,progress:0,elapsed:0,sledSteps:0,lensSteps:0,plan:null})');
  await run('refresh()');
  assert.equal(els.get('connection').dataset.state,'connected');
  assert.equal(run('online'),true);
  assert.match(els.get('logLines').textContent,/WLAN verbunden/);
  run('direction="ab";$("zoomStart").value=20;$("zoomEnd").value=80;activePlan=capture();progress=.5;elapsed=activePlan.profile.total/2;running=true;view()');
  assert.match(els.get('commandLine').textContent,/Zoom aktiv/);
  assert.match(els.get('logLines').textContent,/Zoom aktiv/);
  const old=run('progress');
  run('api=async()=>{throw Error("offline")}');
  await run('refresh()');
  assert.equal(els.get('connection').dataset.state,'disconnected');
  assert.equal(run('online'),false);
  assert.equal(run('progress'),old);
  assert.equal(els.get('start').disabled,true);
  assert.equal(els.get('stop').disabled,true);
  assert.match(els.get('commandLine').textContent,/Zustand unbekannt/);
  run('api=async(path)=>path==="/api/config"?structuredClone(config):({device:"ESP32",mode:"simulation",running:false,progress:1,elapsed:20,sledSteps:80000,lensSteps:0,plan:activePlan})');
  await run('refresh()');
  assert.equal(els.get('connection').dataset.state,'connected');
  assert.equal(run('running'),false);
  assert.equal(els.get('start').disabled,false);
  assert.match(els.get('logLines').textContent,/VERBINDUNG VERLOREN/);
  assert.equal(run('validStatus({device:"wrong",mode:"simulation",running:false,progress:0,sledSteps:0,lensSteps:0})'),false);
  run('remoteContext=false;setConnection("demo");running=false;lock(false);direction="ab";demoPosition=0;demoFocal=24;$("zoomStart").value=0;$("zoomEnd").value=100;demoStart(capture());demoTick(started+4000)');
  clock+=4000;run('demoPause();demoTick(started+3000)');clock+=3000;
  assert.equal(run('demoPaused'),true); const held=run('demoPosition'),heldZoom=run('demoFocal');
  assert.equal(els.get('start').disabled,false);assert.equal(els.get('autoHome').disabled,true);
  run('demoResume()');assert.equal(run('demoPosition'),held);assert.equal(run('demoFocal'),heldZoom);
  run('demoTick(started+60000)');assert.equal(run('demoPosition'),1000);assert.equal(run('demoPaused'),false);
  // Return to local demo and exercise actual profile-button callbacks.
  run('remoteContext=false;setConnection("demo");running=false;lock(false)');
  run('sledSteps=123;progress=.5;demoPosition=500;demoFocal=64.5;view()');await els.get('autoHome').click();assert.equal(run('sledSteps'),0);assert.equal(run('progress'),0);
  await els.get('modeUSB').click();assert.match(els.get('netInfo').textContent,/native Android-App/);
  await els.get('closeNet').click();
  assert.equal(run('privateIp("192.168.1.55")'),true);assert.equal(run('privateIp("8.8.8.8")'),false);
  await els.get('newLens').click();
  assert.equal(run('config.lenses.length'),2);
  assert.equal(run('lens().points.length'),0);
  els.get('lensName').value='Sigma 70-200';await els.get('renameLens').click();
  assert.equal(run('lens().name'),'Sigma 70-200');
  els.get('lensF').value='70';els.get('pointSteps').value='100';await els.get('savePoint').click();
  els.get('lensF').value='200';els.get('pointSteps').value='1100';await els.get('savePoint').click();
  assert.equal(run('validMap(lens().points)'),true);
  run('editPoint(70)');els.get('lensF').value='75';els.get('pointSteps').value='120';await els.get('savePoint').click();
  assert.equal(run('lens().points[0].mm'),75);assert.equal(run('lens().points[0].steps'),120);
  await els.get('copyLens').click();assert.equal(run('config.lenses.length'),3);
  assert.match(run('lens().name'),/Kopie/);
  run('editPoint(75)');els.get('pointSteps').value='150';await els.get('savePoint').click();
  assert.equal(run('lens().points[0].steps'),150);
  assert.equal(run('config.lenses[1].points[0].steps'),120);
  await run('selectLens(config.lenses[1].id)');
  assert.equal(run('lens().name'),'Sigma 70-200');
  await els.get('zeroLens').click();assert.equal(run('lens().points.length'),2);
  assert.equal(run('normalizeConfig({sled:{},lens:{name:"Legacy",points:[{mm:24,steps:0}]}}).lenses[0].name'),'Legacy');
  assert.equal(JSON.parse(data['motion-control-v1']).lenses.length,3);
  console.log('PASS: create, rename, calibrate, edit, clone, select, reference preservation, storage and migration');
  console.log('PASS: connecting/connected/disconnected LED, stale state, command log, reconnect, validation');
  // Real-device state and owner heartbeat: jog/home may run without a trajectory.
  run('remoteContext=true;setConnection("connecting");hasRemoteConfig=true;var hwMock={device:"ESP32",mode:"hardware",running:false,motion:"idle",armed:false,homed:false,refA:false,refB:false,spanSteps:0,zoomRef:false,limitA:false,limitB:false,estop:false,fault:"",progress:0,elapsed:0,sledSteps:200,lensSteps:0,plan:null};var beats=0;var commands=[];api=async(path,body)=>{commands.push([path,body]);return hwAPI(path,body)};var hwAPI=async(path,body)=>{if(path==="/api/heartbeat"){beats++;return {alive:true}}if(path==="/api/arm")hwMock.armed=true;if(path==="/api/disarm")hwMock.armed=false;if(path==="/api/home"){hwMock.running=true;hwMock.motion="home";hwMock.homePhase=body.side==="b"?"B suchen":"A suchen";hwMock.homed=false;}return structuredClone(hwMock)}');
  await run('refresh()');assert.equal(els.get('start').disabled,true);assert.equal(els.get('armMotors').disabled,false);assert.equal(els.get('autoHome').disabled,true);
  await els.get('armMotors').click();assert.equal(run('ownArm'),true);assert.equal(els.get('start').disabled,true);
  assert.equal(els.get('autoHome').disabled,false);assert.equal(els.get('modeUSB').disabled,true);
  await els.get('autoHome').click();assert.equal(run('running'),true);assert.match(els.get('homeStatus').textContent,/A suchen/);assert.equal(els.get('autoHome').disabled,true);
  run('hwMock.running=false;hwMock.motion="idle";hwMock.homed=true;hwMock.refA=true;hwMock.sledSteps=0');await run('refresh()');assert.match(els.get('homeStatus').textContent,/A referenziert/);assert.equal(els.get('autoHome').disabled,true);assert.equal(els.get('autoHomeB').disabled,false);
  assert.equal(els.get('start').disabled,true);
  await els.get('autoHomeB').click();assert.match(els.get('homeStatus').textContent,/B suchen/);assert.equal(run('commands.at(-1)[1].side'),"b");
  run('hwMock.running=false;hwMock.motion="idle";hwMock.homed=true;hwMock.refB=true;hwMock.spanSteps=80000;hwMock.sledSteps=80000;$("enableZoom").checked=false');await run('refresh()');
  assert.equal(els.get('start').disabled,true);assert.equal(els.get('gotoStart').disabled,false);assert.equal(els.get('autoHomeB').disabled,true);
  await els.get('gotoStart').click();assert.equal(run('commands.at(-1)[0]'),"/api/rapid");assert.equal(run('commands.at(-1)[1].side'),"a");
  run('hwMock.sledSteps=0');await run('refresh()');assert.ok(run('beats')>0);assert.equal(els.get('start').disabled,false);
  run('hwMock.running=true;hwMock.motion="home";hwMock.limitA=true');await run('refresh()');assert.equal(run('running'),true);assert.match(els.get('limitA').textContent,/OFFEN/);assert.equal(els.get('stop').disabled,false);
  run('hwMock.running=false;hwMock.motion="idle";hwMock.armed=false;hwMock.homed=false;hwMock.fault="Verbindungs-Watchdog"');await run('refresh()');assert.equal(run('ownArm'),false);assert.equal(els.get('start').disabled,true);assert.match(els.get('hwStatus').textContent,/Watchdog/);
  console.log('PASS: hardware mode, motor release, homing gate, watchdog heartbeat, limit feedback, stop and fault state');
  // Mode switch with identical profile revision in both independent libraries.
  run('hwMock.encoderEnabled=false;hwMock.encoderOK=false;hwMock.encoderReady=false;hwMock.armed=false;hwMock.fault="";var selectedMode=false;var modeCalls=0;var modeConfig=()=>({sled:{},encoderSupported:true,encoder:selectedMode,pulseScale:6400,lensRevision:5,activeLensId:"1",lenses:[{id:"1",name:selectedMode?"Sensor":"Schritte",points:selectedMode?[{mm:24,steps:3800},{mm:50,steps:100},{mm:105,steps:1100}]:[{mm:24,steps:0},{mm:105,steps:1000}]}]});hwMock.lensRevision=5;api=async(path,body)=>{if(path==="/api/config")return modeConfig();if(path==="/api/encoder/mode"){modeCalls++;selectedMode=!!body.enabled;hwMock.encoderEnabled=selectedMode;return {config:modeConfig(),sledSteps:0,lensSteps:0}}return structuredClone(hwMock)};hasRemoteConfig=false');
  await run('refresh()');assert.equal(run('config.encoder'),false);assert.equal(els.get('encoderOn').disabled,false);
  await els.get('encoderOn').click();assert.equal(run('config.encoder'),true);assert.equal(run('lens().name'),"Sensor");assert.equal(run('validMap(lens().points)'),true);assert.equal(run('interpolate(50,lens().points)'),619);
  await els.get('encoderOff').click();assert.equal(run('config.encoder'),false);assert.equal(run('lens().name'),"Schritte");assert.equal(run('modeCalls'),2);
  run('hwMock.armed=true');await run('refresh()');assert.equal(els.get('encoderOn').disabled,true);
  console.log('PASS: AS5600 mode switch, distinct calibration, wrapped angles, lock while armed');
  const usbCalls=[];let usbContext;
  const usbMock={
    document:mockDocument,structuredClone,localStorage:{getItem:()=>null,setItem(){}},
    location:{protocol:"file:",hostname:"",search:"?transport=usb"},
    setInterval:()=>0,setTimeout:()=>0,clearTimeout:()=>{},performance:{now:()=>2000},
    confirm:()=>true,console,URLSearchParams,Math,window:{},
    MotionUSB:{send(id,path,body,post){
      usbCalls.push({id,path,body,post});
      const result=path==="/api/config"?{sled:{},lenses:[{id:"1",name:"USB Lens",points:[]}],activeLensId:"1",lensRevision:1}:{device:"ESP32",mode:"simulation",running:false,progress:0,elapsed:0,sledSteps:0,lensSteps:0,plan:null,lensRevision:1};
      queueMicrotask(()=>usbContext.window.motionUsbReply(id,200,JSON.stringify(result)));
    }}
  };
  usbContext=vm.createContext(usbMock);vm.runInContext(code,usbContext);
  await new Promise(resolve=>setTimeout(resolve,30));
  assert.equal(els.get('connection').dataset.state,'connected');
  assert.match(els.get('connectionText').textContent,/USB/);
  assert.ok(usbCalls.some(c=>c.path==="/api/status"&&!c.post));
  assert.ok(usbCalls.some(c=>c.path==="/api/config"&&!c.post));
  await vm.runInContext('usbRequest("/api/lens/rename",{id:"1",name:"New & Zoom"})',usbContext);
  assert.match(usbCalls.at(-1).body,/name=New\+%26\+Zoom/);
  console.log('PASS: simulated USB bridge requests, URL encoding, valid response, USB LED');

})().catch(e=>{console.error(e);process.exit(1)});
