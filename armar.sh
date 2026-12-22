#!/bin/bash
# Junta la pagina final: fuente, sonidos, niveles y motor adentro de un solo archivo
cd "$(dirname "$0")"; mkdir -p web
python3 - <<'P'
import base64
h=open('app.src.html').read()
h=h.replace('@@FUENTE@@',base64.b64encode(open('fuentes/bricolage.woff2','rb').read()).decode())
h=h.replace('@@SONIDOS@@',open('sonidos.js').read()).replace('@@NIVELES@@',open('niveles.js').read())
import json,glob,os
NOM={'trino-arroyo':'Trino del arroyo','llamado-doble':'Llamado doble','trino-alba':'Trino del alba','coro-manana':'Coro de la mañana','selva-viva':'Selva viva','noche-grillos':'Noche de grillos'}
can=[{'n':NOM[os.path.basename(p)[2:-4]],'b':base64.b64encode(open(p,'rb').read()).decode()} for p in sorted(glob.glob('cantos/*.mp3'))]
h=h.replace('@@CANTOS@@',json.dumps(can,ensure_ascii=False))
imgs=[(base64.b64encode(open(f'aves/{i}.webp','rb').read()).decode() if os.path.exists(f'aves/{i}.webp') else None) for i in range(5)]
h=h.replace('@@AVESIMG@@',json.dumps(imgs))
h=h.replace('@@WASM@@',base64.b64encode(open('motor.wasm','rb').read()).decode())
open('web/index.html','w').write(h)
print('web/index.html',len(h)//1024,'KB')
P
