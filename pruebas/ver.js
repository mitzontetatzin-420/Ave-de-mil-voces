// Abre la app en un navegador de celular y de compu, toca cosas y guarda capturas
const {chromium,devices}=require('playwright');const D=process.argv[2]||'/tmp/claude-0/s/881126508275/scratchpad/ver';require('fs').mkdirSync(D,{recursive:true});
(async()=>{const b=await chromium.launch({args:['--autoplay-policy=no-user-gesture-required']});
for(const [nom,op] of [['cel',{viewport:{width:844,height:390},deviceScaleFactor:1,hasTouch:true,isMobile:true}],['compu',{viewport:{width:1280,height:800}}]]){
 const c=await b.newContext(op);const p=await c.newPage();const err=[];p.on('pageerror',e=>err.push(e.message));p.on('console',m=>{if(m.type()=='error')err.push(m.text())});
 await p.goto('file://'+__dirname+'/../web/index.html');await p.waitForTimeout(500);await p.screenshot({path:`${D}/${nom}-0portada.png`});
 await p.click('#portada');await p.waitForTimeout(700);
 const t=await p.$('#teclas .b:nth-child(8)');const bb=await t.boundingBox();await p.mouse.move(bb.x+bb.width/2,bb.y+bb.height*.7);await p.mouse.down();await p.waitForTimeout(900);
 await p.screenshot({path:`${D}/${nom}-1tocar.png`});await p.mouse.up();
 for(const pag of ['secuencia','sonido','filtro','mov','efectos','cantos','mezcla','ajustes']){await p.evaluate(x=>{S.pag=x;render()},pag);await p.waitForTimeout(150);await p.screenshot({path:`${D}/${nom}-2${pag}.png`})}
 await p.evaluate(()=>{S.edit=1;S.pag='sonido';render()});await p.waitForTimeout(150);await p.screenshot({path:`${D}/${nom}-3clarin.png`});
 await p.evaluate(()=>hojaSonidos());await p.waitForTimeout(200);await p.screenshot({path:`${D}/${nom}-4hoja.png`});
 for(const a of [3,2,1]){await p.evaluate(x=>{cierraHoja();S.edit=0;cambiaAve(x,true);S.pag='tocar';render()},a);await p.waitForTimeout(200);await p.screenshot({path:`${D}/${nom}-5ave${a}.png`})}
 console.log(nom,'errores:',err.length?err:'ninguno');await c.close()}
await b.close()})();
