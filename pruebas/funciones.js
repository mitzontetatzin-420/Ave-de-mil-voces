// Prueba de funciones en navegador: sonido, aves, guardar, cantos, capas, arpegio
const {chromium}=require('playwright');
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});const c=await b.newContext({viewport:{width:844,height:390},hasTouch:true});const p=await c.newPage();const err=[];p.on('pageerror',e=>err.push(e.message));
 const srv=require('http').createServer((q,r)=>{r.writeHead(200,{'content-type':'text/html'});r.end(require('fs').readFileSync(__dirname+'/../web/index.html'))}).listen(8137);await p.goto('http://localhost:8137/');await p.click('#portada');await p.waitForTimeout(800);
 const pico=()=>p.evaluate(()=>Math.max(...scope.map(Math.abs)));const espera=ms=>p.waitForTimeout(ms);let ok=0,mal=0;const ver=(n,c)=>{console.log((c?'ok  ':'MAL ')+n);c?ok++:mal++};
 ver('motor en hilo de audio',await p.evaluate(()=>!!node&&!!node.port));
 await p.evaluate(()=>E('on',60,.8));await espera(700);ver('suena una nota (pico '+(await pico()).toFixed(2)+')',await pico()>.02);await p.evaluate(()=>E('alloff'));await espera(1500);
 await espera(1500);ver('cantos reales cargados ('+(await p.evaluate(()=>CANTOS.filter(c=>c&&c.fab).length))+' de 6)',await p.evaluate(()=>CANTOS.slice(0,6).every(c=>c&&c.fab&&c.d.length>1000)));
 await p.evaluate(()=>{S.edit=0;cambiaAve(2,true);aplica(deFabrica(FABRICA.findIndex(f=>f[1]=='Selva distorsionada')));E('on',60,.9)});await espera(800);ver('Selva distorsionada suena ('+(await pico()).toFixed(2)+')',await pico()>.05);await p.evaluate(()=>E('alloff'));await espera(600);
 for(let a=0;a<4;a++){await p.evaluate(x=>{S.edit=0;cambiaAve(x,true);E('on',64,.8)},a);await espera(900);const k=await pico();ver('ave '+a+' suena ('+k.toFixed(2)+')',k>.01);await p.evaluate(()=>E('alloff'));await espera(400)}
 await p.evaluate(()=>{S.edit=0;cambiaAve(0,true);ponP(I.corte,.3);hojaGuardar()});await espera(200);await p.click('.guardar button:nth-child(2)');await espera(200);
 ver('guardar en lugar 2',await p.evaluate(()=>MIOS[0][1]&&Math.abs(MIOS[0][1].p[I.corte]-.3)<1e-6&&C().origen=='u1'));
 await p.evaluate(()=>{const d=new Float32Array(48000);for(let i=0;i<d.length;i++)d[i]=Math.sin(i*.3)*.8;cargaCanto(3,d,48000);CANTOS[3]={nombre:'Prueba',d,sr:48000};cambiaAve(2,true);ponP(I.fuente,1);ponP(I.lugar,oc(3,8));E('on',60,.9)});await espera(600);
 ver('Clarín toca un canto cargado ('+(await pico()).toFixed(2)+')',await pico()>.05);await p.evaluate(()=>E('alloff'));await espera(500);
 await p.evaluate(()=>{cambiaAve(3,true);ponP(I.fuente,1);ponP(I.lugar,oc(3,8));E('on',60,.9)});await espera(900);ver('Tecolote desmenuza el canto ('+(await pico()).toFixed(2)+')',await pico()>.02);await p.evaluate(()=>E('alloff'));await espera(500);
 await p.evaluate(()=>{S.mz[MI.capab]=1;S.mz[MI.modo]=oc(1,3);mandaTodo();E('on',40,.8);E('on',80,.8)});await espera(700);ver('capas divididas suenan',await pico()>.02);await p.evaluate(()=>E('alloff'));
 await p.evaluate(()=>{S.mz[MI.arp]=1;S.mz[MI.modo]=oc(0,3);mandaTodo();E('on',60,.8);E('on',64,.8);E('on',67,.8)});await espera(1200);ver('arpegio suena',await pico()>.02);await p.evaluate(()=>{E('off',60);E('off',64);E('off',67);S.mz[MI.arp]=0;mandaTodo()});
 // capas por separado: con el volumen de A en cero, la capa A queda muda y la B suena al elegirla
 await p.evaluate(()=>{E('alloff');S.teclado='elegida';S.edit=1;aplica(deFabrica(0));S.edit=0;syncTeclado();S.pag='tocar';render();S.mz[MI.vola]=0;E('setM',MI.vola,0)});await espera(3000);await p.evaluate(()=>nOn(64,.8));await espera(700);const pA=await pico();await p.evaluate(()=>{E('off',64)});await espera(1500);
 await p.evaluate(()=>{document.querySelector('.capa[data-capa="1"]').click();nOn(64,.8)});await espera(700);const pB=await pico();await p.evaluate(()=>{E('off',64);S.mz[MI.vola]=.8;E('setM',MI.vola,.8)});
 ver('capas por separado: A muda '+pA.toFixed(3)+', B suena '+pB.toFixed(3),pA<pB/5&&pB>.03);
 const tq=await p.evaluate(()=>{S.edit=0;syncTeclado();S.pag='tocar';render();const t=[...document.querySelectorAll('#lado .pill')].find(b=>b.textContent.startsWith('Toca'));const a=t.textContent;t.click();return [a,S.teclado,S.mz[MI.teclado]]});ver('botón Toca solo A / A + B ('+tq.join(', ')+')',tq[0]=='Toca solo A'&&tq[1]=='dos'&&tq[2]==0);
 await p.evaluate(()=>{S.teclado='elegida';syncTeclado();persiste()});await espera(1500);
 // asistente MiniLab: una tecla, 16 perillas (CC) y 8 pads (notas en canal 10)
 const asis=await p.evaluate(async()=>{MAPA=[];abreAsistente(16,8,'tu MiniLab');const w=ms=>new Promise(r=>setTimeout(r,ms));webMidi([144,60,100]);webMidi([128,60,0]);
  for(let k=0;k<16;k++){for(let j=0;j<4;j++)webMidi([176,20+k,60+j]);await w(470)}for(let k=0;k<8;k++){webMidi([153,36+k,100]);await w(470)}
  const r={n:MAPA.length,pads:S.aj.pads,primero:MAPA[0].dest,ultimo:MAPA[MAPA.length-1].dest};cierraAsistente();return r});
 ver('asistente MiniLab: '+asis.n+' controles, pads en canal '+asis.pads,asis.n==24&&asis.pads==10&&asis.primero=='p:corte'&&asis.ultimo=='a:canto');
 const cc=await p.evaluate(()=>{S.edit=0;const antes=C().p[I.corte];webMidi([176,20,10]);const a=C().p[I.corte];webMidi([176,20,120]);return [antes,a,C().p[I.corte]]});ver('la perilla 1 mueve el corte ('+cc.map(v=>v.toFixed(2)).join(' → ')+')',Math.abs(cc[1]-10/127)<.01&&Math.abs(cc[2]-120/127)<.01);
 const rel=await p.evaluate(()=>{const m=MAPA.find(m=>m.dest=='p:reso');m.relFijo=false;vistos={};ponP(I.reso,.5);for(let j=0;j<8;j++)webMidi([176,m.num,65]);return [C().p[I.reso],m.rel]});ver('perilla sin fin (relativa) detectada y sube poco a poco ('+rel[0].toFixed(3)+')',rel[1]==64&&rel[0]>.5&&rel[0]<.6);
 const pad=await p.evaluate(()=>{const a=S.mz[MI.arp];webMidi([153,39,100]);return [a,S.mz[MI.arp]]});ver('el pad 4 prende el arpegio',pad[0]!=pad[1]);await p.evaluate(()=>{S.mz[MI.arp]=0;E('setM',MI.arp,0)});
 const gen=await p.evaluate(async()=>{MAPA=[];abreAsistente(4,4);const w=ms=>new Promise(r=>setTimeout(r,ms));webMidi([144,60,100]);for(let k=0;k<4;k++){webMidi([176,1+k*2,30]);webMidi([176,1+k*2,40]);await w(470)}for(let k=0;k<4;k++){webMidi([176,40+k,127]);await w(470)}const r=MAPA.map(m=>m.dest).join(',');cierraAsistente();return r});
 ver('asistente para cualquier controlador (4 perillas + 4 botones por CC)',gen=='p:corte,p:reso,p:canto,p:renvio,a:sec,a:capa,a:teclado,a:arp');
 const bt=await p.evaluate(()=>{empiezaAprender('a:oct+');webMidi([176,90,127]);const t=S.mz[MI.transp];webMidi([176,90,127]);const r=Math.round(S.mz[MI.transp]*24)-12;S.mz[MI.transp]=.5;E('setM',MI.transp,.5);return r});ver('mapear un botón (subir octava = +'+bt+')',bt==12);
 const aj=await p.evaluate(()=>{S.pag='ajustes';render();return document.querySelectorAll('#main .grupo').length});ver('página Ajustes ('+aj+' grupos)',aj>=6);
 const ca=await p.evaluate(()=>{S.edit=0;cambiaAve(0,true);aplica(deFabrica(FABRICA.findIndex(f=>f[1]=='Quetzal que canta')));nOn(72,.8)});await espera(900);const pc=await pico();await p.evaluate(()=>E('off',72));ver('Quetzal que canta suena con su canto real ('+pc.toFixed(2)+')',pc>.02);
 await p.evaluate(()=>{S.edit=0;aplica(deFabrica(0));S.edit=1;aplica(deFabrica(fabricaDe(2)[0]));S.edit=0;syncTeclado();S.pag='secuencia';render();S.mz[MI.sec]=1;E('setM',MI.sec,1);mandaSec()});await espera(1200);
 const sq=await p.evaluate(()=>({pos:secAhora,ahora:document.querySelectorAll('.paso.ahora').length}));const pk=await pico();ver('secuenciador corre (paso '+sq.pos+', pico '+pk.toFixed(2)+')',sq.pos>=0&&sq.ahora==1&&pk>.02);
 await p.evaluate(()=>{S.sec.sel=2;secNota(67,.9)});ver('con un paso elegido, la tecla pone su nota',await p.evaluate(()=>S.sec.capas[S.sec.edit][2].n==67&&S.sec.sel==3));
 await p.evaluate(()=>{S.mz[MI.sec]=0;E('setM',MI.sec,0)});await espera(400);ver('el secuenciador para',await p.evaluate(()=>secAhora==-1));
 await p.evaluate(()=>{webMidi([250]);const per=60000/128/24;let k=0;const t0=performance.now();window.__rel=setInterval(()=>{const ahora=performance.now();while(k*per<=ahora-t0){webMidi([248],t0+k*per);k++}},5)});await espera(2500);
 const rj=await p.evaluate(()=>({bpm:S.bpm,vivo:RELOJ.vivo}));ver('sigue el reloj MIDI ('+rj.bpm+' BPM)',rj.vivo&&Math.abs(rj.bpm-128)<1.5);
 await p.evaluate(()=>clearInterval(window.__rel));await espera(1500);ver('se suelta cuando el reloj para',await p.evaluate(()=>!RELOJ.vivo));
 await p.evaluate(()=>{[...document.querySelectorAll('#riel button')].find(b=>b.textContent=='Mezcla').click();guardaMezcla(0)});await espera(200);await p.click('#hoja .lista .op');ver('mezcla guardada',await p.evaluate(()=>!!MEZCLAS[0]));
 await espera(700);await p.reload();await espera(500);ver('recuerda el estado al reabrir',await p.evaluate(()=>S.pag=='mezcla'&&MIOS[0][1]!=null));
 console.log('errores',err.length?err:'ninguno');console.log(ok,'bien,',mal,'mal');await b.close();srv.close();process.exit(mal?1:0)})();
