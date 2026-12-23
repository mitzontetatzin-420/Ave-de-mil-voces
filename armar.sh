#!/bin/bash
# Junta las paginas finales: «Ave de mil voces» (web/index.html) y «Canto» (web/canto.html), con fuente, sonidos, niveles y motor adentro
cd "$(dirname "$0")"; mkdir -p web
python3 - <<'P'
import base64,json,glob,os
base=open('app.src.html').read()
base=base.replace('@@FUENTE@@',base64.b64encode(open('fuentes/bricolage.woff2','rb').read()).decode())
NOM={'quetzal':'Quetzal','colibri':'Colibrí','clarin':'Clarín','tecolote':'Tecolote','coro-manana':'Coro de la mañana','noche-grillos':'Noche de grillos'}
can=[{'n':NOM[os.path.basename(p)[2:-4]],'b':base64.b64encode(open(p,'rb').read()).decode()} for p in sorted(glob.glob('cantos/*.mp3'))]
base=base.replace('@@CANTOS@@',json.dumps(can,ensure_ascii=False))
imgs=[(base64.b64encode(open(f'aves/{i}.webp','rb').read()).decode() if os.path.exists(f'aves/{i}.webp') else None) for i in range(4)]
base=base.replace('@@AVESIMG@@',json.dumps(imgs))
base=base.replace('@@WASM@@',base64.b64encode(open('motor.wasm','rb').read()).decode())
for app,son,niv,sale in [('aves','sonidos.js','niveles.js','web/index.html'),('canto','sonidos-canto.js','niveles-canto.js','web/canto.html')]:
  h=base.replace('@@APP@@',app).replace('@@SONIDOS@@',open(son).read()).replace('@@NIVELES@@',open(niv).read() if os.path.exists(niv) else 'const NIVELES=[];')
  open(sale,'w').write(h); print(sale,len(h)//1024,'KB')
P
