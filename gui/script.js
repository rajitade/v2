// AeroGlide browser GUI. Physics calculations run in C++, not JavaScript.
const $ = (id) => document.getElementById(id);

// Each slider has a matching number input for exact values.
const controls = [
  {key:'x', label:'X position', unit:'m', min:-10000, max:10000, step:100},
  {key:'y', label:'Y position', unit:'m', min:-10000, max:10000, step:100},
  {key:'altitude', label:'Altitude', unit:'m', min:0, max:5000, step:25},
  {key:'airspeed', label:'Airspeed', unit:'m/s', min:10, max:140, step:1},
  {key:'glideRatio', label:'Glide ratio', unit:':1', min:3, max:30, step:0.5},
  {key:'landingSpeed', label:'Landing speed', unit:'m/s', min:10, max:70, step:1},
  {key:'braking', label:'Braking deceleration', unit:'m/s²', min:0.5, max:10, step:0.5},
  {key:'windSpeed', label:'Wind speed', unit:'m/s', min:0, max:70, step:1},
  {key:'windFrom', label:'Wind FROM direction', unit:'°', min:0, max:360, step:5},
  {key:'clearance', label:'Safety clearance', unit:'m', min:0, max:300, step:5}
];

for (const control of controls) {
  const box = document.createElement('div');
  box.className = 'control';
  box.innerHTML = `<div class="control-head"><label for="${control.key}Slider">${control.label} (${control.unit})</label><input type="number" id="${control.key}" step="any"></div><input type="range" id="${control.key}Slider" min="${control.min}" max="${control.max}" step="${control.step}"><div class="bounds"><span>${control.min}</span><span>${control.max}</span></div>`;
  $('fields').append(box);
  const slider = $(control.key + 'Slider');
  const number = $(control.key);
  slider.addEventListener('input', () => { number.value = slider.value; });
  number.addEventListener('input', () => {
    if (number.value !== '') slider.value = number.value;
  });
}

let mapData = null;
let flight = [];
let allResults = [];
let currentTime = 0;
let playing = false;
let lastFrame = null;
let frameHandle = null;
let view = null;

function setControl(key, value) {
  $(key).value = value;
  $(key + 'Slider').value = value;
}

async function loadPreset() {
  stopPlayback();
  const name = $('preset').value;
  if (!name) return;
  const response = await fetch('/api/scenario?name=' + encodeURIComponent(name));
  if (!response.ok) throw new Error('Could not load preset scenario');
  const lines = (await response.text()).trim().split(/\r?\n/);
  const values = lines[1].split(',');
  controls.forEach((control, index) => setControl(control.key, values[index + 1]));
}

function readInputs() {
  const payload = {};
  for (const control of controls) {
    const input = $(control.key);
    if (input.value.trim() === '' || !Number.isFinite(Number(input.value))) {
      throw new Error('Please enter a valid number for ' + control.label);
    }
    payload[control.key] = Number(input.value);
  }
  return payload;
}

function makeView() {
  if (!mapData) return;
  const aircraft = readInputs();
  const points = [{x:aircraft.x,y:aircraft.y}];
  for (const r of mapData.runways) points.push({x:Number(r[2]),y:Number(r[3])});
  for (const o of mapData.obstacles) {
    const x=Number(o[0]), y=Number(o[1]), radius=Number(o[2]);
    points.push({x:x-radius,y:y-radius},{x:x+radius,y:y+radius});
  }
  for (const t of mapData.terrain) {
    const x=Number(t[0]), y=Number(t[1]), radius=Number(t[2]);
    points.push({x:x-radius,y:y-radius},{x:x+radius,y:y+radius});
  }
  for (const p of flight) points.push(p);
  const xs=points.map(p=>p.x), ys=points.map(p=>p.y);
  const minX=Math.min(...xs), maxX=Math.max(...xs);
  const minY=Math.min(...ys), maxY=Math.max(...ys);
  const width=Math.max(maxX-minX,1000), height=Math.max(maxY-minY,1000);
  const pad=Math.max(width,height)*0.1;
  const c=$('map'), scale=Math.min((c.width-110)/(width+2*pad),(c.height-100)/(height+2*pad));
  view={scale,centerX:(minX+maxX)/2,centerY:(minY+maxY)/2};
}

function xy(x,y) {
  const c=$('map');
  return {x:c.width/2+(x-view.centerX)*view.scale,
          y:c.height/2-(y-view.centerY)*view.scale};
}

function interpolate(time) {
  if (!flight.length) return null;
  if (time<=flight[0].time) return flight[0];
  if (time>=flight[flight.length-1].time) return flight[flight.length-1];
  let lo=0, hi=flight.length-1;
  while (hi-lo>1) {
    const mid=Math.floor((lo+hi)/2);
    if (flight[mid].time<time) lo=mid; else hi=mid;
  }
  const a=flight[lo],b=flight[hi];
  const f=(time-a.time)/(b.time-a.time);
  return {time,x:a.x+(b.x-a.x)*f,y:a.y+(b.y-a.y)*f,
          altitude:a.altitude+(b.altitude-a.altitude)*f};
}

function drawGrid(ctx,w,h) {
  ctx.fillStyle='#0b1528';ctx.fillRect(0,0,w,h);
  ctx.strokeStyle='#1d3049';ctx.lineWidth=1;
  for(let x=0;x<w;x+=55) {ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,h);ctx.stroke();}
  for(let y=0;y<h;y+=55) {ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(w,y);ctx.stroke();}
  const gradient=ctx.createRadialGradient(w/2,h/2,40,w/2,h/2,w/1.4);
  gradient.addColorStop(0,'#1b31512b');gradient.addColorStop(1,'#07101d00');
  ctx.fillStyle=gradient;ctx.fillRect(0,0,w,h);
}

function drawZone(ctx, row, fill, stroke, label) {
  const center=xy(Number(row[0]),Number(row[1]));
  const radius=Math.max(3,Number(row[2])*view.scale);
  ctx.beginPath();ctx.arc(center.x,center.y,radius,0,Math.PI*2);
  ctx.fillStyle=fill;ctx.fill();ctx.strokeStyle=stroke;
  ctx.lineWidth=1.5;ctx.setLineDash([5,5]);ctx.stroke();ctx.setLineDash([]);
  ctx.fillStyle=stroke;ctx.font='12px system-ui';
  ctx.fillText(label,center.x-radius+7,center.y-8);
}

function drawRunways(ctx) {
  for (const r of mapData.runways) {
    const center=xy(Number(r[2]),Number(r[3]));
    const heading=Number(r[6])*Math.PI/180;
    const length=Math.max(22,Math.min(75,Number(r[5])*view.scale));
    ctx.save();ctx.translate(center.x,center.y);ctx.rotate(heading - Math.PI / 2);  // heading 90 deg (east) = horizontal bar
    ctx.fillStyle=r[9]==='1'?'#50dba5':'#ff818e';
    ctx.fillRect(-length/2,-4,length,8);
    ctx.fillStyle='#101b2a';
    for(let i=-length/2+6;i<length/2-4;i+=12)ctx.fillRect(i,-1,6,2);
    ctx.restore();
    ctx.font='bold 13px system-ui';ctx.fillStyle='#f1f7ff';
    ctx.fillText(r[0]+' / '+r[1],center.x+12,center.y-13);
  }
}

function drawRoute(ctx) {
  if (!flight.length) return;
  ctx.beginPath();
  for(let i=0;i<flight.length;i++) {
    const p=xy(flight[i].x,flight[i].y);
    if(i===0)ctx.moveTo(p.x,p.y);else ctx.lineTo(p.x,p.y);
  }
  ctx.strokeStyle='#67d4f455';ctx.lineWidth=4;ctx.setLineDash([8,8]);ctx.stroke();ctx.setLineDash([]);
  ctx.beginPath();
  let started=false;
  for(const point of flight) {
    if(point.time>currentTime)break;
    const p=xy(point.x,point.y);
    if(!started){ctx.moveTo(p.x,p.y);started=true;}else ctx.lineTo(p.x,p.y);
  }
  const now=interpolate(currentTime);
  if(now){const p=xy(now.x,now.y);ctx.lineTo(p.x,p.y);}
  ctx.strokeStyle='#5dd9f7';ctx.lineWidth=4;ctx.shadowColor='#42c8ff';ctx.shadowBlur=10;ctx.stroke();ctx.shadowBlur=0;
}

function drawPlane(ctx) {
  const now=interpolate(currentTime);
  if(!now)return;
  const p=xy(now.x,now.y);
  const first=flight[0],last=flight[flight.length-1];
  const angle=Math.atan2(-(last.y-first.y),last.x-first.x);
  ctx.save();ctx.translate(p.x,p.y);ctx.rotate(angle);
  ctx.shadowColor='#bd9cff';ctx.shadowBlur=18;
  ctx.fillStyle='#d6c7ff';ctx.strokeStyle='#ffffff';ctx.lineWidth=1;
  ctx.beginPath();ctx.moveTo(17,0);ctx.lineTo(-7,-5);ctx.lineTo(-13,-15);
  ctx.lineTo(-17,-15);ctx.lineTo(-14,-2);ctx.lineTo(-20,0);
  ctx.lineTo(-14,2);ctx.lineTo(-17,15);ctx.lineTo(-13,15);
  ctx.lineTo(-7,5);ctx.closePath();ctx.fill();ctx.stroke();ctx.restore();
  ctx.fillStyle='#e6dfff';ctx.font='bold 12px system-ui';
  ctx.fillText('AIRCRAFT',p.x+20,p.y-18);
}

function drawMap() {
  const canvas=$('map'),ctx=canvas.getContext('2d');
  drawGrid(ctx,canvas.width,canvas.height);
  if(!mapData||!view)return;
  for(const t of mapData.terrain)drawZone(ctx,t,'#e7bc3720','#d4b75c','TERRAIN');
  for(const o of mapData.obstacles)drawZone(ctx,o,'#ff8e6d25','#fa9d72','OBSTACLE');
  drawRunways(ctx);
  drawRoute(ctx);
  drawPlane(ctx);
  ctx.fillStyle='#9db4ce';ctx.font='12px system-ui';
  ctx.fillText('N ↑',canvas.width-52,26);
  const scaleMeters=1000, length=scaleMeters*view.scale;
  ctx.strokeStyle='#a9c5dd';ctx.lineWidth=2;
  ctx.beginPath();ctx.moveTo(30,canvas.height-26);ctx.lineTo(30+length,canvas.height-26);ctx.stroke();
  ctx.fillText('1 km',30,canvas.height-34);
}

function drawAltitude() {
  const c=$('altitudeChart'),ctx=c.getContext('2d');
  ctx.clearRect(0,0,c.width,c.height);ctx.fillStyle='#0b1528';ctx.fillRect(0,0,c.width,c.height);
  if(!flight.length)return;
  const padL=60,padR=25,padT=20,padB=32;
  const maxT=Math.max(1,flight[flight.length-1].time);
  const minH=Math.min(0,...flight.map(p=>p.altitude));
  const maxH=Math.max(100,...flight.map(p=>p.altitude));
  const x=t=>padL+t/maxT*(c.width-padL-padR);
  const y=h=>c.height-padB-(h-minH)/(maxH-minH)*(c.height-padT-padB);
  ctx.strokeStyle='#30435c';ctx.fillStyle='#9ab1cb';ctx.font='11px system-ui';
  for(let i=0;i<=4;i++){
    const alt=minH+(maxH-minH)*i/4,yy=y(alt);
    ctx.beginPath();ctx.moveTo(padL,yy);ctx.lineTo(c.width-padR,yy);ctx.stroke();
    ctx.fillText(Math.round(alt)+' m',8,yy+4);
  }
  ctx.beginPath();flight.forEach((p,i)=>{if(i===0)ctx.moveTo(x(p.time),y(p.altitude));else ctx.lineTo(x(p.time),y(p.altitude));});
  ctx.strokeStyle='#6edcf8';ctx.lineWidth=3;ctx.stroke();
  const now=interpolate(currentTime);
  if(now){ctx.beginPath();ctx.arc(x(now.time),y(now.altitude),6,0,Math.PI*2);ctx.fillStyle='#c9adff';ctx.fill();}
  ctx.fillStyle='#9ab1cb';ctx.fillText('0 s',padL,c.height-8);
  ctx.fillText(maxT.toFixed(0)+' s',c.width-65,c.height-8);
}

function updateTelemetry() {
  const maxT=flight.length?flight[flight.length-1].time:0;
  $('timeline').max=maxT;
  $('timeline').value=currentTime;
  $('clock').textContent=currentTime.toFixed(1)+' / '+maxT.toFixed(1)+' s';
  const now=interpolate(currentTime);
  $('teleTime').textContent=currentTime.toFixed(1)+' s';
  $('teleAltitude').textContent=now?now.altitude.toFixed(1)+' m':'—';
  $('teleX').textContent=now?now.x.toFixed(1)+' m':'—';
  $('teleY').textContent=now?now.y.toFixed(1)+' m':'—';
}

function showDetails(row) {
  const set = (id, index, unit, digits) => {
    $(id).textContent = row ? Number(row[index]).toFixed(digits) + ' ' + unit : '—';
  };
  set('detDistance', 4, 'm', 0);
  set('detTime', 5, 's', 1);
  set('detSpeed', 11, 'm/s', 2);
  set('detAltitude', 6, 'm', 1);
  set('detCross', 9, 'm/s', 1);
  set('detTail', 10, 'm/s', 1);
}

function render() { drawMap();drawAltitude();updateTelemetry(); }

function stopPlayback() {
  playing=false;lastFrame=null;
  $('play').textContent='▶ Play';
  if(frameHandle!==null)cancelAnimationFrame(frameHandle);
  frameHandle=null;
}

function animate(timestamp) {
  if(!playing)return;
  if(lastFrame!==null){
    const elapsed=Math.min((timestamp-lastFrame)/1000,0.1);
    currentTime+=elapsed*Number($('playSpeed').value);
  }
  lastFrame=timestamp;
  const maxT=flight[flight.length-1].time;
  if(currentTime>=maxT){currentTime=maxT;stopPlayback();render();return;}
  render();frameHandle=requestAnimationFrame(animate);
}

function togglePlayback() {
  if(!flight.length)return;
  if(playing){stopPlayback();return;}
  if(currentTime>=flight[flight.length-1].time)currentTime=0;
  playing=true;lastFrame=null;$('play').textContent='Ⅱ Pause';
  frameHandle=requestAnimationFrame(animate);
}

async function runSimulation() {
  stopPlayback();
  $('run').disabled=true;$('error').textContent='';
  try {
    const payload=readInputs();
    const response=await fetch('/api/run',{
      method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)
    });
    const data=await response.json();
    if(!response.ok)throw new Error(data.error||'Simulation failed');
    allResults=data.results;
    flight=data.trajectory.map(row=>({time:Number(row[0]),x:Number(row[1]),y:Number(row[2]),altitude:Number(row[3])}));
    $('total').textContent=allResults.length;
    const eligible = allResults.filter(row => row[2] !== 'NOT FEASIBLE');
    $('feasible').textContent = eligible.length;
    const best = allResults.find(row => row[22] === '1');   // chosen by C++ AirportSelector
    $('best').textContent = best ? best[0] + ' / ' + best[1] : 'None';
    $('margin').textContent = best ? Number(best[21]).toFixed(3) : '—';
    showDetails(best);

    $('rows').replaceChildren();
    for (const row of allResults) {
      const tr = document.createElement('tr');
      const values = [
        row[0] + ' / ' + row[1], row[2],
        Number(row[21]).toFixed(3),
        Number(row[13]).toFixed(2),
        Number(row[14]).toFixed(2),
        Number(row[15]).toFixed(2),
        Number(row[16]).toFixed(2),
        Number(row[17]).toFixed(2),
        Number(row[18]).toFixed(2),
        Number(row[19]).toFixed(2), row[3]
      ];
      values.forEach((value, index) => {
        const td = document.createElement('td');
        td.textContent = value;
        if (index === 1) {
          td.className = row[2] === 'FEASIBLE' ? 'ok'
            : row[2] === 'MARGINAL' ? 'marginal' : 'no';
        }
        tr.append(td);
      });
      $('rows').append(tr);
    }
    currentTime=0;makeView();render();
    if(flight.length)togglePlayback();
  } catch(error) { $('error').textContent=error.message; }
  finally { $('run').disabled=false; }
}

$('preset').addEventListener('change',async()=>{
  try {await loadPreset();await runSimulation();}
  catch(error){$('error').textContent=error.message;}
});
$('run').addEventListener('click',runSimulation);
$('play').addEventListener('click',togglePlayback);
$('reset').addEventListener('click',()=>{stopPlayback();currentTime=0;render();});
$('timeline').addEventListener('input',()=>{
  stopPlayback();currentTime=Number($('timeline').value);render();
});

(async()=>{
  try {
    const response=await fetch('/api/map');
    if(!response.ok)throw new Error('Cannot load map data');
    mapData=await response.json();
    const names=await (await fetch('/api/scenarios')).json();
    for (const name of names) {
      const option=document.createElement('option');
      option.value=name;
      option.textContent=name.replace(/_/g,' ').replace(/^./,c=>c.toUpperCase());
      $('preset').append(option);
    }
    if (names.includes('normal_glide')) $('preset').value='normal_glide';
    await loadPreset();
    await runSimulation();
  }catch(error){$('error').textContent=error.message;}
})();
