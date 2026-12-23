// Sonidos de fabrica de «Canto»: todo sale de la grabacion de cada ave (lugar 1 Quetzal, 2 Colibri, 3 Clarin, 4 Tecolote)
const o=(k,n)=>k/(n-1);
const CANTO_AVES=['Quetzal','Colibrí','Clarín','Tecolote'];
const CANTO_BASE={canto:1,clugar:0,cfijo:0};
const FABRICA=[];
CANTO_AVES.forEach((N,a)=>{const s=(nombre,c)=>FABRICA.push([a,nombre,Object.assign({},CANTO_BASE,c)]);
 s(N+' · tono puro',{cmodo:o(0,3),ctam:0,cini:.3,corte:1,aa:.01,ad:.4,as:.9,ar:.45,renvio:.25,emezcla:.1});
 s('Flauta del '+N,{cmodo:o(0,3),ctam:1/3,cini:.5,corte:.75,reso:.2,lvel:.35,ltono:.06,aa:.09,as:.9,ar:.55,renvio:.4,emezcla:.2,etiempo:.5,eretro:.35});
 s('Bajo del '+N,{cmodo:o(0,3),ctam:2/3,cini:.2,octava:.25,corte:.45,reso:.35,fenv:.75,fa:.01,fd:.25,fs:.2,fr:.2,aa:.005,as:1,ar:.2,dtipo:o(0,4),dcant:.3,renvio:.05});
 s('Campanas del '+N,{cmodo:o(0,3),ctam:1/3,cini:.5,corte:.95,aa:.005,ad:.8,as:.4,ar:.7,coro:.4,emezcla:.35,etiempo:.55,eretro:.5,renvio:.6});
 s('Nube del '+N,{cmodo:o(1,3),ctam:.5,cdens:.55,cdisp:.4,crec:.6,cini:.4,corte:.85,aa:.6,as:1,ar:.9,renvio:.6,coro:.3});
 s(N+' congelado',{cmodo:o(1,3),ctam:.7,cdens:.7,cdisp:.15,crec:.5,cini:.55,corte:.8,aa:.8,as:1,ar:.95,renvio:.75,emezcla:.3,etiempo:.7,eretro:.6});
 s('Trinos del '+N,{cmodo:o(2,3),ctam:1,aa:.005,as:1,ar:.3,corte:1,renvio:.3,emezcla:.2,etiempo:.4,eretro:.3});
 s('Trinos rotos del '+N,{cmodo:o(2,3),ctam:.5,clazo:1,aa:.005,as:1,ar:.25,corte:.9,dtipo:o(3,4),dcant:.45,emezcla:.4,etiempo:.35,eretro:.5,renvio:.25});
});
