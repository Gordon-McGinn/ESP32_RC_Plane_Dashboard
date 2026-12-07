// dashboard.h - the dashboard page the plane serves at http://192.168.4.1
// This is a copy of rc_dashboard.html. If you change the page, paste the new HTML between
// the R"html( and )html" markers below (everything in between is sent as-is).
#pragma once

const char DASHBOARD_HTML[] PROGMEM = R"html(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>RC Plane Flight Log</title>
<!-- Served by the plane itself (dashboard.h). Its WiFi has no internet, so no web fonts or libraries.
     The satellite map tiles (Esri World Imagery) load only when this device has internet; without it the
     track is drawn on a plain grid. Opened straight from disk on a laptop, "Open CSV" loads a saved flight. -->
<style>
:root{--bg:#dbe9fb;--panel:#f2f7ff;--ink:#0a1f44;--mute:#4a638c;--line:#b3c9ea;--sky:#8ec5e0;--gnd:#9a7b52;
--c1:#0b4fc4;--c2:#2f8cff;--c3:#0a2a6b;--c4:#1b8a4b;--c5:#c4308a;--c6:#3a7ca5;
--ok:#1b9a4b;--warn:#d9a400;--bad:#d7372f;--idle:#9fb2cf;
--font:Barlow,system-ui,sans-serif;--num:'Barlow Condensed','Roboto Condensed','Arial Narrow',sans-serif-condensed,system-ui,sans-serif}
@media(prefers-color-scheme:dark){:root{--bg:#08162e;--panel:#0e2347;--ink:#e6f0ff;--mute:#8fa9d1;--line:#1f3d6e;--sky:#2f6f93;--gnd:#6d5334;
--c1:#5aa9ff;--c2:#8cc8ff;--c3:#3d7dff;--c4:#5fd48b;--c5:#f06cbc;--c6:#6fb0d8;--ok:#4fd27f;--warn:#f2c94c;--bad:#ff6b5e;--idle:#3a5682}}
*{box-sizing:border-box}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.4 var(--font)}
header{display:flex;flex-wrap:wrap;gap:10px 14px;align-items:center;padding:12px 20px;border-bottom:1px solid var(--line)}
h1{font:700 26px var(--num);margin:0 4px 0 0;letter-spacing:.02em}
input,button,select{font:inherit;color:var(--ink);background:var(--panel);border:1px solid var(--line);border-radius:6px;padding:7px 11px}
button{cursor:pointer}button:hover,select:hover{border-color:var(--ink)}
button.go{background:var(--ink);color:var(--bg);border-color:var(--ink)}
button.arm{background:var(--warn);color:#1a1300;border-color:var(--warn)}
button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--c1);outline-offset:2px}
.tabs{display:inline-flex;border:1px solid var(--line);border-radius:8px;overflow:hidden}
.tabs button{border:0;border-radius:0;padding:7px 16px}
.tabs button[aria-selected=true]{background:var(--ink);color:var(--bg)}
.pills{display:flex;flex-wrap:wrap;gap:6px 16px;margin-left:auto}
.pill{display:inline-flex;align-items:center;gap:7px;color:var(--mute);font-size:14px;white-space:nowrap;cursor:default}
.pill i{width:11px;height:11px;border-radius:50%;background:var(--idle);flex:none}
.pill.ok i{background:var(--ok)}.pill.warn i{background:var(--warn)}.pill.busy i{animation:pulse 1.4s ease-in-out infinite}
.pill.bad i{background:var(--bad)}.pill.log i{background:var(--c5)}.pill.off i{background:#b86b00}
@keyframes pulse{50%{opacity:.35}}
@media(prefers-reduced-motion:reduce){.pill.busy i{animation:none}}
.bar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:10px 20px;border-bottom:1px solid var(--line)}
#status{color:var(--mute);font-size:14px;padding:8px 20px;border-bottom:1px solid var(--line);min-height:37px}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:1px;background:var(--line);border-bottom:1px solid var(--line)}
.stats div{background:var(--bg);padding:12px 20px}
.stats b{display:block;font:700 34px/1 var(--num)}.stats span{color:var(--mute);font-size:13px}
main{display:grid;grid-template-columns:minmax(0,1fr) 340px;gap:16px;padding:16px 20px}
@media(max-width:900px){main{grid-template-columns:1fr}}
.card{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:10px 12px;margin-bottom:12px}
.card h2{font:600 14px var(--font);margin:0 0 4px;color:var(--mute)}
.card h2 i{font-style:normal;margin-left:10px}
canvas.ch{width:100%;height:150px;display:block;cursor:crosshair;touch-action:none}
aside .card canvas{width:100%;display:block}
#c-hor{height:200px}
#scrub{width:100%;margin:6px 0}
.rd{display:grid;grid-template-columns:1fr 1fr;gap:4px 12px;margin-top:6px}
.rd div{display:flex;justify-content:space-between;border-bottom:1px solid var(--line);padding:2px 0}
.rd span{color:var(--mute)}.rd b{font-family:var(--num);font-size:18px}
aside{position:sticky;top:8px;align-self:start}
.mapbox{position:relative;height:430px;border-radius:6px;overflow:hidden;background:#1d2c44}
@media(max-width:900px){.mapbox{height:340px}}
#c-map{width:100%;height:100%;display:block;touch-action:none;cursor:grab}
#c-map:active{cursor:grabbing}
.mapctl{position:absolute;top:8px;right:8px;display:flex;flex-direction:column;gap:5px}
.mapctl button{padding:4px 10px;min-width:36px;background:rgba(8,22,46,.78);color:#fff;border-color:rgba(255,255,255,.3);font-size:14px}
.mapctl button[aria-pressed=false]{opacity:.7}
#m-hint{position:absolute;left:8px;bottom:34px;max-width:min(330px,70%);background:rgba(8,22,46,.8);color:#e6f0ff;font-size:13px;padding:6px 9px;border-radius:6px}
</style></head><body>
<header>
<h1>RC plane flight log</h1>
<nav class="tabs" role="tablist" aria-label="Mode">
<button role="tab" id="tab-flight" aria-selected="true">Flight data</button><button role="tab" id="tab-live" aria-selected="false" title="The plane's readings as they happen, for checking it on the ground">Live</button>
</nav>
<div class="pills">
<span class="pill" id="p-plane"><i></i><span>Plane: …</span></span>
<span class="pill" id="p-gps"><i></i><span>GPS: …</span></span>
<span class="pill" id="p-sd"><i></i><span>Log: …</span></span>
</div>
</header>
<div class="bar" id="bar-flight">
<select id="flights" aria-label="Flight to download" title="Older flights stay on the SD card"><option value="">Newest flight</option></select>
<button class="go" id="btn-req">Get flight data</button>
<button class="go" id="btn-col" title="Tells the plane to stop logging and downloads its flight. No need to press BOOT">Collect now</button>
<button class="newlog" title="Starts a fresh recording without power-cycling. Re-zeroes altitude and gyro first: keep the plane still">New log</button>
<button id="btn-open" title="Load a flight CSV saved on this device">Open CSV</button>
<button id="btn-demo">Demo flight</button>
<button id="btn-csv">Export CSV</button>
<input type="file" id="file" accept=".csv,text/csv,text/plain" hidden>
</div>
<div class="bar" id="bar-live" hidden>
<button class="newlog" title="Starts a fresh recording without power-cycling. Re-zeroes altitude and gyro first: keep the plane still">New log</button>
<button id="btn-clear" title="Clears the live readings on this page (not the plane's log)">Clear</button>
<button id="btn-lcsv" title="Saves the live readings shown on this page as a CSV">Export CSV</button>
</div>
<div id="status" role="status">Looking for the plane…</div>
<section class="stats" id="stats"></section>
<main>
<div>
<div class="card"><h2>Flight tracker<i id="ext"></i></h2>
<div class="mapbox"><canvas id="c-map" aria-label="Flight track map"></canvas>
<div class="mapctl"><button id="m-in" aria-label="Zoom in">+</button><button id="m-out" aria-label="Zoom out">&minus;</button>
<button id="m-fit" title="Fit the whole track">Fit</button><button id="m-sat" aria-pressed="true" title="Satellite imagery (needs internet)">Sat</button></div>
<div id="m-hint" hidden></div></div></div>
<div class="card"><h2>Altitude above launch<i>m</i></h2><canvas class="ch" id="c-alt"></canvas></div>
<div class="card"><h2>GPS speed<i>km/h</i></h2><canvas class="ch" id="c-spd"></canvas></div>
<div class="card"><h2>G-force<i>g</i></h2><canvas class="ch" id="c-g"></canvas></div>
<div class="card"><h2>Pitch <i style="color:var(--c4);margin:0">&#9632;</i> and roll <i style="color:var(--c5);margin:0">&#9632;</i><i>degrees</i></h2><canvas class="ch" id="c-att"></canvas></div>
<div class="card"><h2>Temperature<i>°C</i></h2><canvas class="ch" id="c-tmp"></canvas></div>
</div>
<aside>
<div class="card"><h2 id="pb-title">Playback</h2>
<input type="range" id="scrub" min="0" max="0" value="0" aria-label="Flight time">
<canvas id="c-hor"></canvas>
<div class="rd" id="rd"></div></div>
</aside>
</main>
<script>
const $=id=>document.getElementById(id);
const F=['t','alt','pres','temp','ax','ay','az','pitch','roll','lat','lon','spd','hdg','sats'];
const HEAD='time_ms,alt_m,pressure_hPa,temp_C,ax_g,ay_g,az_g,pitch_deg,roll_deg,lat,lon,speed_kmh,heading_deg,sats';
// Opened from disk on a laptop: talk to the plane at its fixed address (works while this computer is on its WiFi)
const LOCAL=location.protocol==='file:',API=LOCAL?'http://192.168.4.1':'';
let FLIGHT=[],LIVE=[],D=FLIGHT,mode='flight',cur=0,flightCur=0,raf=0,ver=0;
const css=n=>getComputedStyle(document.documentElement).getPropertyValue(n).trim();
const CH=[['c-alt',[['alt','--c1']]],['c-spd',[['spd','--c2']]],['c-g',[['g','--c3']]],['c-att',[['pitch','--c4'],['roll','--c5']]],['c-tmp',[['temp','--c6']]]];
const RAD=Math.PI/180,wx=lon=>(lon+180)/360*256,wy=lat=>{const s=Math.sin(lat*RAD);return(.5-Math.log((1+s)/(1-s))/(4*Math.PI))*256};
function addPt(o,arr){o.g=Math.hypot(o.ax,o.ay,o.az);if(o.lat&&o.lon){o.x=wx(o.lon);o.y=wy(o.lat)}arr.push(o)}
function parse(txt,arr){for(const l of txt.split('\n')){const p=l.trim().split(',').map(Number);if(p.length!==F.length||!p.every(isFinite))continue;const o={};F.forEach((k,i)=>o[k]=p[i]);addPt(o,arr)}ver++}
function prep(c){const r=c.getBoundingClientRect(),d=devicePixelRatio||1;c.width=r.width*d;c.height=r.height*d;const x=c.getContext('2d');x.setTransform(d,0,0,d,0,0);x.clearRect(0,0,r.width,r.height);x.font='12px '+css('--font');return[x,r.width,r.height]}
// What the charts show: the whole flight, or the last 60 s in Live
function view(){if(mode!=='live'||D.length<2)return D;const t1=D[D.length-1].t-60000;let i=D.length-1;while(i>0&&D[i-1].t>=t1)i--;return D.slice(i)}
function chart(id,ser,V){
 const[x,W,H]=prep($(id)),L=42,R=8,T=8,B=18;x.fillStyle=css('--mute');
 if(V.length<2){x.fillText(mode==='live'?'Waiting for live readings from the plane…':'No data yet. Press Collect now or Get flight data, open a CSV, or run the demo.',L,H/2);return}
 let lo=1e9,hi=-1e9;ser.forEach(([k])=>V.forEach(d=>{lo=Math.min(lo,d[k]);hi=Math.max(hi,d[k])}));
 if(hi-lo<1e-6){hi+=1;lo-=1}const p=(hi-lo)*.08;lo-=p;hi+=p;
 const t0=V[0].t,t1=V[V.length-1].t,X=t=>L+(t-t0)/(t1-t0)*(W-L-R),Y=v=>T+(1-(v-lo)/(hi-lo))*(H-T-B);
 x.lineWidth=1;x.strokeStyle=css('--line');x.textAlign='right';
 for(let i=0;i<=4;i++){const v=lo+(hi-lo)*i/4,y=Y(v);x.beginPath();x.moveTo(L,y);x.lineTo(W-R,y);x.stroke();x.fillText(v.toFixed(hi-lo<10?1:0),L-5,y+4)}
 x.textAlign='center';const dur=(t1-t0)/1000;
 for(let i=0;i<=4;i++)x.fillText((mode==='live'?dur*i/4-dur:dur*i/4).toFixed(0)+' s',L+(W-L-R)*i/4,H-3);
 ser.forEach(([k,c])=>{x.strokeStyle=css(c);x.lineWidth=1.8;x.beginPath();V.forEach((d,i)=>i?x.lineTo(X(d.t),Y(d[k])):x.moveTo(X(d.t),Y(d[k])));x.stroke()});
 if(mode!=='live'&&D[cur]){const cx=X(D[cur].t);x.strokeStyle=css('--ink');x.lineWidth=1;x.beginPath();x.moveTo(cx,T);x.lineTo(cx,H-B);x.stroke()}
}
function horizon(){
 const[x,W,H]=prep($('c-hor')),d=D[cur]||{pitch:0,roll:0},cx=W/2,cy=H/2,k=H/60;
 x.save();x.beginPath();x.arc(cx,cy,H/2-4,0,7);x.clip();
 x.translate(cx,cy);x.rotate(-d.roll*Math.PI/180);x.translate(0,d.pitch*k);
 x.fillStyle=css('--sky');x.fillRect(-W,-H*3,W*2,H*3);x.fillStyle=css('--gnd');x.fillRect(-W,0,W*2,H*3);
 x.strokeStyle='#fff';x.lineWidth=2;x.beginPath();x.moveTo(-W,0);x.lineTo(W,0);x.stroke();
 x.lineWidth=1;for(let p=-30;p<=30;p+=10){if(!p)continue;x.beginPath();x.moveTo(-18,-p*k);x.lineTo(18,-p*k);x.stroke()}
 x.restore();x.strokeStyle=css('--ink');x.lineWidth=2.5;x.beginPath();x.arc(cx,cy,H/2-4,0,7);x.stroke();
 x.strokeStyle='#ffd23f';x.lineWidth=3;x.beginPath();x.moveTo(cx-40,cy);x.lineTo(cx-12,cy);x.lineTo(cx,cy+8);x.lineTo(cx+12,cy);x.lineTo(cx+40,cy);x.stroke();
}
// ---------------------------------------------------------------- flight tracker (satellite map)
// Web Mercator, like every web map. Points carry x,y in "world" units (0-256 at zoom 0); on screen
// they are scaled by 2^zoom. Tiles: Esri World Imagery (free, no key). No internet = plain grid.
const TILE='https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/',TMAX=19,EARTH=40075016.686;
const M={z:3,cx:128,cy:128,fit:true,follow:true,sat:true,ver:-1,arr:null,pts:[],lo:0,hi:1},tiles=new Map();
let mapRaf=0;
function mapLater(){if(!mapRaf)mapRaf=requestAnimationFrame(()=>{mapRaf=0;drawMap()})}
function tile(z,x,y,load){
 const k=z+'/'+y+'/'+x;let t=tiles.get(k);
 if(t&&t.st===2&&load&&Date.now()-t.at>15000){tiles.delete(k);t=null}   // failed a while ago: try again
 if(!t&&load){
  t={st:0,img:new Image()};
  t.img.onload=()=>{t.st=1;mapLater()};t.img.onerror=()=>{t.st=2;t.at=Date.now();mapLater()};
  t.img.src=TILE+k;tiles.set(k,t);
  if(tiles.size>600)for(const[kk,tt]of tiles){if(tiles.size<=450)break;if(tt.st)tiles.delete(kk)}
 }
 return t;
}
let tileFailed=0;
function drawTile(x,z,tx,ty,px,py,s){
 const t=tile(z,tx,ty,true);
 if(t&&t.st===1){x.drawImage(t.img,px,py,s+.5,s+.5);return true}
 if(t&&t.st===2)tileFailed++;
 for(let u=1;u<=4&&z-u>=0;u++){const p=tile(z-u,tx>>u,ty>>u,false);   // a zoomed-out tile, until this one arrives
  if(p&&p.st===1){const f=256/(1<<u);x.drawImage(p.img,(tx&((1<<u)-1))*f,(ty&((1<<u)-1))*f,f,f,px,py,s+.5,s+.5);return true}}
 return false;
}
function mapPts(){
 if(M.ver===ver&&M.arr===D)return M.pts;
 M.ver=ver;M.arr=D;M.pts=[];let lo=1e9,hi=-1e9;
 for(let i=0;i<D.length;i++)if(D[i].x!==undefined){M.pts.push(i);lo=Math.min(lo,D[i].alt);hi=Math.max(hi,D[i].alt)}
 if(!(hi-lo>=1))hi=lo+1;M.lo=lo;M.hi=hi;return M.pts;
}
function bbox(){let a=1e9,b=1e9,c=-1e9,d=-1e9;for(const i of M.pts){const p=D[i];a=Math.min(a,p.x);b=Math.min(b,p.y);c=Math.max(c,p.x);d=Math.max(d,p.y)}return[a,b,c,d]}
function fitMap(W,H){
 if(!M.pts.length)return;const[a,b,c,d]=bbox(),m=40,w=c-a,h=d-b;M.cx=(a+c)/2;M.cy=(b+d)/2;
 M.z=w<1e-7&&h<1e-7?17:Math.max(2,Math.min(19,Math.log2(Math.min((W-2*m)/Math.max(w,1e-9),(H-2*m)/Math.max(h,1e-9)))));
}
const ALTC=[[62,199,255],[255,225,77],[255,75,62]];   // low, middle, high altitude
function altCol(f){f=Math.max(0,Math.min(1,f));const i=f<.5?0:1,g=f<.5?f*2:f*2-1,a=ALTC[i],b=ALTC[i+1];return`rgb(${a.map((v,j)=>Math.round(v+(b[j]-v)*g))})`}
function nice(v){const p=10**Math.floor(Math.log10(v)),m=v/p;return(m>=5?5:m>=2?2:1)*p}
function drawMap(){
 const c=$('c-map'),[x,W,H]=prep(c);if(!W)return;
 const P=mapPts(),live=mode==='live';
 if(live){if(M.follow&&P.length){const p=D[P[P.length-1]];M.cx=p.x;M.cy=p.y;if(M.z<12)M.z=17}}
 else if(M.fit)fitMap(W,H);
 const k=2**M.z,ox=W/2-M.cx*k,oy=H/2-M.cy*k,S=p=>[ox+p.x*k,oy+p.y*k];
 const lat=P.length?D[P[P.length-1]].lat:45,mpp=EARTH*Math.cos(lat*RAD)/(256*k);   // metres per screen pixel
 x.fillStyle='#1d2c44';x.fillRect(0,0,W,H);
 // plain grid (shows through wherever there is no imagery)
 const gs=nice(mpp*90)/mpp;x.strokeStyle='rgba(255,255,255,.08)';x.lineWidth=1;x.beginPath();
 for(let g=((ox%gs)+gs)%gs;g<W;g+=gs){x.moveTo(g,0);x.lineTo(g,H)}for(let g=((oy%gs)+gs)%gs;g<H;g+=gs){x.moveTo(0,g);x.lineTo(W,g)}x.stroke();
 let want=0,drawn=0;tileFailed=0;
 if(M.sat&&P.length){
  const tz=Math.max(0,Math.min(TMAX,Math.round(M.z+Math.log2(devicePixelRatio||1)))),n=2**tz,s=256*k/n;
  const x0=Math.floor(-ox/s),x1=Math.floor((W-ox)/s),y0=Math.max(0,Math.floor(-oy/s)),y1=Math.min(n-1,Math.floor((H-oy)/s));
  if((x1-x0+1)*(y1-y0+1)<=160)for(let ty=y0;ty<=y1;ty++)for(let tx=x0;tx<=x1;tx++){want++;if(drawTile(x,tz,((tx%n)+n)%n,ty,ox+tx*s,oy+ty*s,s))drawn++}
 }
 const hint=$('m-hint');
 hint.hidden=!(want&&!drawn&&tileFailed);
 hint.textContent='The satellite map needs internet, so the track is on a plain grid. Keep this page open: once this device is back on mobile data or normal WiFi, the map fills in.';
 x.shadowColor='rgba(0,0,0,.85)';x.shadowBlur=3;x.font='12px '+css('--font');x.fillStyle='#fff';
 if(!P.length){x.textAlign='center';x.fillText(live?'Waiting for a GPS fix…':D.length?'No GPS positions in this flight (no fix?)':'No flight loaded. Collect one from the plane, Open CSV, or try Demo flight',W/2,H/2);x.textAlign='left';$('ext').textContent='';return}
 // track: dark outline, then coloured by altitude
 x.shadowBlur=0;x.lineJoin='round';x.lineCap='round';
 if(P.length>1){
  x.strokeStyle='rgba(0,0,0,.6)';x.lineWidth=5.5;x.beginPath();P.forEach((i,j)=>{const[u,v]=S(D[i]);j?x.lineTo(u,v):x.moveTo(u,v)});x.stroke();
  const NB=12,paths=Array.from({length:NB},()=>new Path2D());
  for(let j=1;j<P.length;j++){const a=D[P[j-1]],b=D[P[j]],bk=Math.max(0,Math.min(NB-1,Math.floor(((a.alt+b.alt)/2-M.lo)/(M.hi-M.lo)*NB)));
   const[u0,v0]=S(a),[u1,v1]=S(b);paths[bk].moveTo(u0,v0);paths[bk].lineTo(u1,v1)}
  x.lineWidth=3;paths.forEach((p,i)=>{x.strokeStyle=altCol((i+.5)/NB);x.stroke(p)});
 }
 const dot=(p,fill)=>{const[u,v]=S(p);x.beginPath();x.arc(u,v,6,0,7);x.fillStyle=fill;x.fill();x.lineWidth=2;x.strokeStyle='#fff';x.stroke()};
 if(!live&&P.length>1){dot(D[P[0]],'#22b35e');dot(D[P[P.length-1]],'#e5484d')}
 // the plane: arrow along its GPS track, or a dot when it's too slow for a heading
 let ci=P[P.length-1];
 if(!live){let lo=0,hi=P.length-1;ci=P[0];while(lo<=hi){const m=(lo+hi)>>1;if(P[m]<=cur){ci=P[m];lo=m+1}else hi=m-1}}
 const d=D[ci],[pu,pv]=S(d);x.save();x.translate(pu,pv);x.beginPath();
 if(d.spd>3){x.rotate(d.hdg*RAD);x.moveTo(0,-12);x.lineTo(8,9);x.lineTo(0,4);x.lineTo(-8,9);x.closePath()}else x.arc(0,0,6.5,0,7);
 x.fillStyle='#ffd23f';x.fill();x.lineWidth=2;x.strokeStyle='#0a1f44';x.stroke();x.restore();
 // altitude key, scale bar, north, credit
 x.shadowBlur=3;x.fillStyle='#fff';
 const gr=x.createLinearGradient(10,0,100,0);ALTC.forEach((c,i)=>gr.addColorStop(i/2,`rgb(${c})`));
 x.fillText('Altitude',10,18);x.fillStyle=gr;x.fillRect(10,24,90,7);x.fillStyle='#fff';
 const r0=v=>Math.round(v)||0;x.fillText(r0(M.lo)+' m',10,45);x.textAlign='right';x.fillText(r0(M.hi)+' m',100,45);
 const sm=nice(mpp*100),sp=sm/mpp;x.textAlign='left';x.fillRect(10,H-14,sp,3);x.fillRect(10,H-19,2,8);x.fillRect(10+sp-2,H-19,2,8);
 x.fillText(sm>=1000?sm/1000+' km':sm+' m',14+sp,H-10);
 x.fillText('N ↑',W-34-46,20);
 if(drawn){x.textAlign='right';x.font='11px '+css('--font');x.fillText('Imagery © Esri',W-6,H-6)}
 x.textAlign='left';x.shadowBlur=0;
 const[a,b,c2,d2]=bbox();$('ext').textContent=Math.round(Math.max(c2-a,d2-b)*EARTH*Math.cos(lat*RAD)/256)+' m across';
}
const mc=$('c-map'),touch=new Map();let drag=null;
function zoomAt(sx,sy,dz){
 const r=mc.getBoundingClientRect(),k=2**M.z,px=M.cx+(sx-r.width/2)/k,py=M.cy+(sy-r.height/2)/k;
 M.z=Math.max(2,Math.min(20.5,M.z+dz));const k2=2**M.z;M.cx=px-(sx-r.width/2)/k2;M.cy=py-(sy-r.height/2)/k2;M.fit=false;mapLater();
}
mc.onpointerdown=e=>{mc.setPointerCapture(e.pointerId);touch.set(e.pointerId,[e.clientX,e.clientY]);drag={moved:0}};
mc.onpointermove=e=>{
 const prev=touch.get(e.pointerId);if(!prev)return;const now=[e.clientX,e.clientY];
 if(touch.size===1){const k=2**M.z;M.cx-=(now[0]-prev[0])/k;M.cy-=(now[1]-prev[1])/k}
 else if(touch.size===2){const o=[...touch].find(([id])=>id!==e.pointerId)[1],r=mc.getBoundingClientRect(),
  d0=Math.hypot(prev[0]-o[0],prev[1]-o[1]),d1=Math.hypot(now[0]-o[0],now[1]-o[1]);
  if(d0>0&&d1>0)zoomAt((now[0]+o[0])/2-r.left,(now[1]+o[1])/2-r.top,Math.log2(d1/d0))}
 if(drag){drag.moved+=Math.abs(now[0]-prev[0])+Math.abs(now[1]-prev[1]);if(drag.moved>4){M.fit=false;M.follow=false}}
 touch.set(e.pointerId,now);mapLater();
};
mc.onpointerup=mc.onpointercancel=e=>{touch.delete(e.pointerId);if(e.type==='pointerup'&&drag&&drag.moved<6&&!touch.size)pick(e);if(!touch.size)drag=null};
mc.addEventListener('wheel',e=>{e.preventDefault();const r=mc.getBoundingClientRect();zoomAt(e.clientX-r.left,e.clientY-r.top,-e.deltaY*(e.deltaMode?.05:.002))},{passive:false});
mc.ondblclick=e=>{const r=mc.getBoundingClientRect();zoomAt(e.clientX-r.left,e.clientY-r.top,1)};
// Tap the track: jump the playback to that moment
function pick(e){
 if(mode!=='flight'||!M.pts.length)return;const r=mc.getBoundingClientRect(),k=2**M.z,ox=r.width/2-M.cx*k,oy=r.height/2-M.cy*k;
 let best=-1,bd=18*18;for(const i of M.pts){const dx=ox+D[i].x*k-(e.clientX-r.left),dy=oy+D[i].y*k-(e.clientY-r.top),q=dx*dx+dy*dy;if(q<bd){bd=q;best=i}}
 if(best>=0){cur=best;$('scrub').value=cur;draw()}
}
$('m-in').onclick=()=>{const r=mc.getBoundingClientRect();zoomAt(r.width/2,r.height/2,1)};
$('m-out').onclick=()=>{const r=mc.getBoundingClientRect();zoomAt(r.width/2,r.height/2,-1)};
$('m-fit').onclick=()=>{M.fit=true;M.follow=true;mapLater()};
$('m-sat').onclick=()=>{M.sat=!M.sat;$('m-sat').setAttribute('aria-pressed',M.sat);mapLater()};
setInterval(()=>{if(!document.hidden&&M.sat&&M.pts.length)mapLater()},8000);   // retries tiles that failed while offline
// ---------------------------------------------------------------- numbers
function stats(){
 const el=$('stats');let items;
 if(!D.length)items=(mode==='live'?['Altitude','Climb rate','GPS speed','G-force','Temperature','Satellites']:['Max altitude','Max speed','Max G-force','Max climb rate','Flight time','GPS distance']).map(l=>['–',l]);
 else if(mode==='live'){
  const d=D[D.length-1],p=D[Math.max(0,D.length-6)],vs=(d.alt-p.alt)/(((d.t-p.t)/1000)||1);
  items=[[d.alt.toFixed(1)+' m','Altitude'],[(vs>0?'+':'')+vs.toFixed(1)+' m/s','Climb rate'],[d.spd.toFixed(0)+' km/h','GPS speed'],
   [d.g.toFixed(2)+' g','G-force'],[d.temp.toFixed(1)+' °C','Temperature'],[d.sats,'Satellites']];
 }else{
  const mx=k=>D.reduce((m,d)=>Math.max(m,d[k]),-1e9);let dist=0,climb=0;
  const g=D.filter(d=>d.lat&&d.lon);
  for(let i=1;i<g.length;i++){const R=6371000,r=Math.PI/180,dl=(g[i].lat-g[i-1].lat)*r,dn=(g[i].lon-g[i-1].lon)*r,
   q=Math.sin(dl/2)**2+Math.cos(g[i].lat*r)*Math.cos(g[i-1].lat*r)*Math.sin(dn/2)**2;dist+=2*R*Math.asin(Math.sqrt(q))}
  for(let i=5;i<D.length;i++)climb=Math.max(climb,(D[i].alt-D[i-5].alt)/((D[i].t-D[i-5].t)/1000||1));
  const dur=(D[D.length-1].t-D[0].t)/1000;
  items=[[mx('alt').toFixed(1)+' m','Max altitude'],[mx('spd').toFixed(0)+' km/h','Max speed'],
  [mx('g').toFixed(2)+' g','Max G-force'],[climb.toFixed(1)+' m/s','Max climb rate'],[Math.floor(dur/60)+':'+String(Math.floor(dur%60)).padStart(2,'0'),'Flight time'],
  [(dist/1000).toFixed(2)+' km','GPS distance']];
 }
 el.innerHTML=items.map(([v,l])=>`<div><b>${v}</b><span>${l}</span></div>`).join('');
}
function readouts(){
 const d=D[cur];if(!d){$('rd').innerHTML=['Time','Altitude','Climb','Speed','G-force','Heading','Pitch','Roll','Temp','Pressure','Satellites'].map(a=>`<div><span>${a}</span><b>–</b></div>`).join('');return}
 const p=D[Math.max(0,cur-5)],vs=(d.alt-p.alt)/(((d.t-p.t)/1000)||1);
 const r=[['Time',((d.t-D[0].t)/1000).toFixed(1)+' s'],['Altitude',d.alt.toFixed(1)+' m'],['Climb',vs.toFixed(1)+' m/s'],['Speed',d.spd.toFixed(0)+' km/h'],
 ['G-force',d.g.toFixed(2)+' g'],['Heading',d.hdg.toFixed(0)+'°'],['Pitch',d.pitch.toFixed(0)+'°'],['Roll',d.roll.toFixed(0)+'°'],
 ['Temp',d.temp.toFixed(1)+' °C'],['Pressure',d.pres.toFixed(1)+' hPa'],['Satellites',d.sats]];
 $('rd').innerHTML=r.map(([a,b])=>`<div><span>${a}</span><b>${b}</b></div>`).join('');
}
function draw(){const V=view();CH.forEach(([id,s])=>chart(id,s,V));horizon();drawMap();readouts()}
function render(){cancelAnimationFrame(raf);raf=requestAnimationFrame(()=>{const s=$('scrub');s.max=Math.max(0,D.length-1);
 if(mode==='live')cur=D.length-1;cur=Math.max(0,Math.min(cur,D.length-1));s.value=cur;stats();draw()})}
$('scrub').oninput=e=>{cur=+e.target.value;draw()};
CH.forEach(([id])=>{const c=$(id),f=e=>{if(mode!=='flight'||D.length<2||(e.type=='pointermove'&&!e.buttons))return;const r=c.getBoundingClientRect(),q=(e.clientX-r.left-42)/(r.width-50);cur=Math.max(0,Math.min(D.length-1,Math.round(q*(D.length-1))));$('scrub').value=cur;draw()};c.onpointerdown=f;c.onpointermove=f});
const st=t=>$('status').textContent=t;
// ---------------------------------------------------------------- link to the plane
// This page is served by the plane itself (upload.ino), so it just asks it:
// /state, /live, /collect, /newlog, /list, /log
let plane=null,want=false,busy=false,polling=false,gotOnce=false,autoKey='',lastAsk=0,csvText='',csvName='';
const got=new Set();   // flights downloaded this session ("file:rows")
const mmss=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0');
function pill(id,cls,txt,tip){const e=$(id);e.className='pill '+cls;e.lastElementChild.textContent=txt;e.title=tip||''}
const GPS={fix:['ok','GPS fix','Position fix: good to fly.'],
 search:['warn busy','GPS searching','The GPS module is working but has no position yet. Normal for the first minute or so outdoors with a clear view of the sky. It will not get a fix indoors.'],
 garbled:['bad','GPS error: bad data','Bytes arrive from the GPS module but none make sense. Check the baud rate (9600) and the TX/RX wires.'],
 nodata:['bad','GPS error: no data','Nothing is coming from the GPS module. Check its power and the GPS TX to GPIO16 wire.']};
// Status pills: plane, GPS, and where the log is going
function applyState(s){
 plane=s;
 if(!s){pill('p-plane','off','Plane: not reachable');pill('p-gps','','GPS: –','Shows once the plane is reachable');pill('p-sd','','Log: –','Shows once the plane is reachable');return}
 if(s.state==='logging')pill('p-plane','log','Plane: logging '+s.file+' · '+mmss(s.secs),s.rows+' samples so far');
 else if(s.state==='zeroing')pill('p-plane','warn busy','Plane: new log, keep still','Re-zeroing altitude and gyro');
 else pill('p-plane','ok','Plane: stopped · '+s.file+' ready',s.rows+' samples. Not logging: press New log to record again.');
 const g=GPS[s.gps]||GPS.nodata;
 pill('p-gps',g[0],g[1]+(s.gps==='fix'||s.gps==='search'?' · '+s.sats+' sats':''),g[2]+(s.gps==='fix'&&s.hdop?' HDOP '+s.hdop+' (under 2 is good).':''));
 if(!s.logOk||s.logErr)pill('p-sd','bad',s.storage==='sd'?'SD card error':'Log error',s.logErr?'Writing the log failed. SD card pulled out or full? Press New log to try again.':'The log file could not be opened.');
 else if(s.storage==='sd')pill('p-sd','ok','Saving to SD card','Every log gets its own file on the card: flight001.csv, flight002.csv, …');
 else pill('p-sd','warn','Saving to flash · '+s.flashPct+'% full','No SD card found, so it logs to the ESP32’s own flash. That holds one flight, replaced at the next power-up or New log: download it before then.');
}
function setBtn(){$('btn-col').textContent=want?'Stop waiting':'Collect now'}
async function poll(){
 if(polling||busy||mode!=='flight')return;polling=true;
 let s=null;
 try{const r=await fetch(API+'/state',{cache:'no-store'});if(r.ok)s=await r.json()}catch(e){}
 polling=false;if(mode!=='flight')return;
 const was=plane?plane.state:null;applyState(s);
 if(!s){
  if(want)st('Waiting for the plane. Its WiFi is off while it flies and comes back about 3 s after landing. Make sure this device rejoins it.');
  else if(!gotOnce&&!FLIGHT.length)st('Not connected to the plane. Join its WiFi ('+(LOCAL?'RC-Logger':'the plane’s network')+') on this device to use Collect now, New log, Live and the GPS / SD status. Its WiFi is off while it flies. Open CSV and Demo flight work any time.');
  return;
 }
 if(was!==s.state)loadList();
 if(s.state==='logging'){
  if(want&&Date.now()-lastAsk>3000){lastAsk=Date.now();fetch(API+'/collect',{method:'POST'}).catch(()=>{});st('Telling the plane to stop logging…')}
  else if(!want&&!gotOnce&&was!=='logging')st('Plane is logging. Press Collect now to stop it and download the flight, or switch to Live to watch the readings.');
 }
 // logging has stopped (Collect now, landing or BOOT): download that flight once by itself
 else if(s.state==='ready'){const key=s.file+':'+s.rows;if(want||key!==autoKey){autoKey=key;getLog('')}}
}
async function loadList(){
 try{
  const r=await fetch(API+'/list',{cache:'no-store'});if(!r.ok)return;
  const l=await r.json(),sel=$('flights'),keep=sel.value,logging=plane&&plane.state==='logging';
  sel.innerHTML='<option value="">Newest flight</option>'+l.files.sort((a,b)=>b[0].localeCompare(a[0])).map(([n,sz])=>
   `<option value="${n}">${n} · ${Math.max(1,Math.round(sz/1024))} KB${logging&&n===l.latest?' (logging)':''}</option>`).join('');
  if([...sel.options].some(o=>o.value===keep))sel.value=keep;
 }catch(e){}
}
function showFlight(txt,name,msg){
 FLIGHT=[];parse(txt,FLIGHT);csvText=txt;csvName=name;cur=flightCur=0;M.fit=true;
 if(mode!=='flight')setMode('flight');else D=FLIGHT;
 st(FLIGHT.length?msg+': '+FLIGHT.length+' samples, '+mmss((FLIGHT[FLIGHT.length-1].t-FLIGHT[0].t)/1000)+'.':name+' has no samples in it (powered up and stopped without logging?).');
 render();
}
// Download a flight. name '' = the newest one
async function getLog(name){
 if(busy)return;busy=true;want=false;setBtn();
 const label=name||(plane&&plane.file)||'the flight',where=plane?(plane.storage==='sd'?' from the SD card':' from the plane’s flash'):'';
 st('Downloading '+label+'…');
 try{
  const r=await fetch(API+'/log'+(name?'?f='+encodeURIComponent(name):''),{cache:'no-store'});
  if(!r.ok){st(await r.text());return}
  let txt='';
  if(r.body&&r.body.getReader){
   const len=+r.headers.get('Content-Length')||0,rd=r.body.getReader(),dec=new TextDecoder();let n=0;
   for(;;){const{done,value}=await rd.read();if(done)break;n+=value.length;txt+=dec.decode(value,{stream:true});
    if(len)st('Downloading '+label+': '+Math.round(n/len*100)+'%')}
   txt+=dec.decode();
  }else txt=await r.text();
  gotOnce=true;if(!name&&plane)got.add(plane.file+':'+plane.rows);
  showFlight(txt,label,'Got '+label+where);
 }catch(e){st('Download failed ('+e.message+'). Press Get flight data to try again.')}
 finally{busy=false}
}
$('btn-req').onclick=()=>{
 const f=$('flights').value;
 if(!f&&plane&&plane.state==='logging'){st('The plane is still logging. Press Collect now to stop it and download the flight.');return}
 getLog(f);
};
// Collect now: stops the logging (same as holding BOOT) and downloads the flight.
// If the plane is flying (WiFi off) the page keeps waiting and collects it right after landing.
$('btn-col').onclick=()=>{
 if(want){want=false;setBtn();st('Stopped waiting for the plane');return}
 if(plane&&plane.state==='ready'){getLog('');return}
 want=true;lastAsk=0;setBtn();
 st(plane?'Telling the plane to stop logging…':'Waiting for the plane. If it is flying, it gets collected after it lands.');
 poll();
};
// New log: a fresh recording without power-cycling. Two taps, because it re-zeroes the plane
// (and with no SD card, replaces the flight in flash).
let armed=0;
function disarm(){clearTimeout(armed);armed=0;document.querySelectorAll('.newlog').forEach(b=>{b.textContent='New log';b.classList.remove('arm')})}
document.querySelectorAll('.newlog').forEach(b=>b.onclick=()=>{
 if(!plane){st('Can’t reach the plane. Join its WiFi first.');return}
 if(plane.state==='zeroing')return;
 if(!armed){
  let m='New log: keep the plane still and level for 2 s while it re-zeroes altitude and gyro.';
  if(plane.storage!=='sd')m+=' No SD card, so this replaces the flight in the plane’s flash'+(plane.state==='logging'?' (the one being logged now)':got.has(plane.file+':'+plane.rows)?'':' (not downloaded yet)')+'.';
  else if(plane.state==='logging')m+=' '+plane.file+' is closed and kept on the SD card.';
  st(m+' Tap again to start.');
  document.querySelectorAll('.newlog').forEach(x=>{x.textContent='Tap again to start';x.classList.add('arm')});
  armed=setTimeout(disarm,6000);return;
 }
 disarm();want=false;setBtn();
 fetch(API+'/newlog',{method:'POST'}).then(r=>{st(r.ok?'Starting a new log. Keep the plane still…':'The plane said no ('+r.status+')');setTimeout(poll,700)})
  .catch(()=>st('Can’t reach the plane.'));
});
// ---------------------------------------------------------------- Live tab
// Asks /live about 4 times a second for every sample since the last one it got.
let liveSeq=0,liveGen=0;
async function liveTick(gen){
 if(gen!==liveGen)return;
 let ok=false;
 try{
  const r=await fetch(API+'/live?since='+liveSeq,{cache:'no-store'});
  if(r.ok){const j=await r.json();if(gen!==liveGen)return;ok=true;
   applyState(j.st);
   if(j.seq<liveSeq)LIVE.length=0;                 // the plane restarted
   if(j.csv)parse(j.csv,LIVE);
   if(LIVE.length>6000)LIVE.splice(0,LIVE.length-6000);
   liveSeq=j.seq;
   const s=j.st,warn=(!s.baro?' Barometer not found.':'')+(!s.imu?' IMU not found.':'');
   st('Live from the plane · '+(s.state==='logging'?'logging '+s.file+' in the background':s.state==='zeroing'?'starting a new log':'not logging (stopped)')+
    ' · '+LIVE.length+' readings on this page (Export CSV saves them).'+warn);
   render();
  }
 }catch(e){}
 if(!ok){applyState(null);st('Can’t reach the plane. If it is flying its WiFi is off; live readings come back about 3 s after it lands. Otherwise check this device is still on the plane’s WiFi.')}
 setTimeout(()=>liveTick(gen),ok?250:1500);
}
function setMode(m){
 if(m===mode)return;
 if(mode==='flight')flightCur=cur;
 mode=m;liveGen++;disarm();
 $('tab-flight').setAttribute('aria-selected',m==='flight');$('tab-live').setAttribute('aria-selected',m==='live');
 $('bar-flight').hidden=m!=='flight';$('bar-live').hidden=m!=='live';$('scrub').hidden=m==='live';
 $('pb-title').textContent=m==='live'?'Live':'Playback';
 D=m==='live'?LIVE:FLIGHT;cur=m==='live'?D.length-1:flightCur;M.fit=true;M.follow=true;
 if(m==='live'){st('Connecting to the plane for live readings…');liveTick(liveGen)}
 else{st(FLIGHT.length?'Showing '+csvName+'.':'Flight data: collect or download a flight from the plane.');poll()}
 render();
}
$('tab-flight').onclick=()=>setMode('flight');$('tab-live').onclick=()=>setMode('live');
$('btn-clear').onclick=()=>{LIVE.length=0;ver++;render()};
function save(txt,name){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([txt],{type:'text/csv'}));a.download=name;a.click()}
const asCsv=arr=>HEAD+'\n'+arr.map(d=>F.map(k=>d[k]).join(',')).join('\n')+'\n';
$('btn-lcsv').onclick=()=>{if(!LIVE.length){st('No live readings yet');return}
 const n=new Date(),p=v=>String(v).padStart(2,'0');save(asCsv(LIVE),`live_${n.getFullYear()}${p(n.getMonth()+1)}${p(n.getDate())}_${p(n.getHours())}${p(n.getMinutes())}.csv`)};
$('btn-csv').onclick=()=>{if(!FLIGHT.length){st('Nothing to export yet');return}save(csvText||asCsv(FLIGHT),csvName||'flight_log.csv')};
$('btn-open').onclick=()=>$('file').click();
$('file').onchange=async e=>{const f=e.target.files[0];if(!f)return;showFlight(await f.text(),f.name,'Opened '+f.name);e.target.value=''};
$('btn-demo').onclick=()=>{const A=[];
 for(let i=0;i<600;i++){const t=i/5,ph=t/25,roll=35*Math.sin(ph*2),pitch=8*Math.cos(Math.min(t/120,1)*Math.PI)+2*Math.sin(t),r=roll*Math.PI/180,p=pitch*Math.PI/180,
  alt=Math.max(0,Math.sin(Math.min(t/120,1)*Math.PI)*120+Math.sin(t/3)*3),gl=1/Math.cos(r)+(Math.random()-.5)*.06;
  A.push({t:t*1000,alt,pres:1013-alt*.12,temp:22-alt*.0065+Math.random()*.1,ax:Math.sin(p)*gl,ay:Math.sin(r)*Math.cos(p)*gl,az:Math.cos(r)*Math.cos(p)*gl,pitch,roll,
  lat:40+.0025*Math.sin(ph),lon:-100+.004*Math.cos(ph),spd:55+15*Math.sin(t/9)+Math.random(),hdg:((ph*57.3)%360+360)%360,sats:9})}
 showFlight(asCsv(A),'demo_flight.csv','Demo flight (simulated data)')};
setInterval(()=>{if(!document.hidden)poll()},1500);poll();
addEventListener('resize',render);render();
</script></body></html>
)html";
