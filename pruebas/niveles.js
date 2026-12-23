// Toca cada sonido de fabrica con el motor web, revisa que no truene y ajusta su volumen a un nivel parejo
const fs=require('fs');const CANTO=process.argv.includes('--canto');eval(fs.readFileSync(__dirname+'/../'+(CANTO?'sonidos-canto.js':'sonidos.js'),'utf8').replace('const FABRICA','global.FABRICA').replace('const o=','global.o='));
const APP=fs.readFileSync(__dirname+'/../app.src.html','utf8');const NOMBRES=eval(APP.match(/const NOMBRES=('[^']*'\.split\(' '\))/)[1]);
const DEF=eval(APP.match(/const DEF=(\[[^\]]*\])/)[1]);  // se leen de la pantalla para que nunca se desfasen
const m=new WebAssembly.Module(fs.readFileSync(__dirname+'/../motor.wasm'));
function motor(){const im={};for(const i of WebAssembly.Module.imports(m))(im[i.module]??={})[i.name]=()=>0;const x=new WebAssembly.Instance(m,im).exports;x._initialize&&x._initialize();x.init(48000,7);return x}
const ajusta=process.argv.includes('--ajusta'); const res=[]; let malos=0;
// una cancion corta de prueba con un canto grabado falso en el lugar 0 (para los sonidos que usan "Mis cantos")
const {execFileSync}=require('child_process');
const REALES=fs.readdirSync(__dirname+'/../cantos').filter(n=>n.endsWith('.mp3')).sort().map(n=>{const b=execFileSync('ffmpeg',['-v','error','-i',__dirname+'/../cantos/'+n,'-ac','1','-ar','48000','-f','f32le','-'],{maxBuffer:1<<28});const d=new Float32Array(b.buffer,b.byteOffset,b.length/4);let pk=0;for(const v of d)pk=Math.max(pk,Math.abs(v));return d.map(v=>v*.9/pk)});
function carga(x,k,d){const b=new Float32Array(x.memory.buffer,x.bufCarga(),d.length);b.set(d);x.load(k,d.length,48000)}
function canto(x){const n=48000*2,f=new Float32Array(n);for(let i=0;i<n;i++){const t=i/48000;f[i]=Math.sin(2*Math.PI*(2500+900*Math.sin(t*9))*t)*Math.max(0,Math.sin(t*12))}carga(x,6,f);REALES.forEach((d,k)=>carga(x,k,d))}
FABRICA.forEach(([ave,nombre,c],k)=>{
  const x=motor(); canto(x); x.setM(7,0); x.setAve(0,ave);
  const p=DEF.slice(); for(const [n,v] of Object.entries(c)){const i=NOMBRES.indexOf(n); if(i<0)throw Error('param '+n); p[i]=v}
  p[0]=.8; p.forEach((v,i)=>x.setP(0,i,v));
  const cm=p[NOMBRES.indexOf('cmodo')],can=p[NOMBRES.indexOf('canto')]>.5;const notas=can?(cm>.6?[36,38]:[48,55,60]):ave==2?[67]:(p[27]>.34?[48]:[48,55,60,64]); const seg=3.5; let s2=0,pico=0,nan=false,cnt=0,ven=0,vn=0,maxv=0;
  for(let b=0;b<seg*48000/128;b++){ if(b==4)notas.forEach(n=>x.on(n,.8)); if(b==Math.floor(2.5*48000/128))notas.forEach(n=>x.off(n));
    x.process(128); const L=new Float32Array(x.memory.buffer,x.outL(),128); for(const v of L){ if(!Number.isFinite(v))nan=true; pico=Math.max(pico,Math.abs(v)); if(b>20){s2+=v*v;cnt++} ven+=v*v;vn++; if(vn==4800){maxv=Math.max(maxv,ven/vn);ven=0;vn=0} } }
  const rms=Math.sqrt(maxv), db=20*Math.log10(rms+1e-9);
  res.push({k,ave,nombre,db:+db.toFixed(1),pico:+pico.toFixed(2)}); if(nan||rms<.003||pico>.99){malos++;console.log('REVISAR',k,nombre,{nan,rms,pico})}
});
const meta=-17; // nivel objetivo en dB
for(const r of res){ r.vol=+Math.min(1,Math.max(.25,.8*Math.pow(10,(meta-r.db)/40))).toFixed(2) }
console.log(res.map(r=>`${r.ave} ${r.nombre.padEnd(22)} ${String(r.db).padStart(6)} dB  pico ${r.pico}  vol ${r.vol}`).join('\n'));
if(ajusta) fs.writeFileSync(__dirname+'/../'+(CANTO?'niveles-canto.js':'niveles.js'),'const NIVELES='+JSON.stringify(res.map(r=>r.vol))+';\n');
console.log('malos',malos); process.exit(malos?1:0);
