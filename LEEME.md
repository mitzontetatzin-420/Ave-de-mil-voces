# Ave de mil voces, by Natural Waves

Sintetizador analogodigital para celular con cuatro aves y dos capas a la vez:
Quetzal (analógico), Colibrí (FM), Clarín (cantos de aves sintéticos o grabados), y Tecolote (granos). Clarín y Tecolote traen cantos reales de cada ave.

- `motor/`: motor de sonido en C++ sin dependencias (lo usan la APK y la versión web).
- `app.src.html`: la pantalla. `sonidos.js`: 100 sonidos de fábrica. `niveles.js`: volumen parejo de cada uno (sale de `node pruebas/niveles.js --ajusta`).
- `construir.sh` compila el motor a WebAssembly (Emscripten). `armar.sh` junta todo en `web/index.html`; copia ese archivo a `android/app/src/main/assets/` antes de subir.
- `android/`: APK con motor nativo (Oboe), Ableton Link, MIDI por OTG, micrófono y grabación. La arma GitHub Actions (`.github/workflows/apk.yml`) y deja la APK y las capturas del emulador en la rama `salida`.
- Pruebas: `pruebas/prueba.cpp` (motor), `pruebas/niveles.js` (todos los sonidos), `pruebas/ver.js` (pantallas en navegador).

Licencias: código, nombres, dibujos y sonidos propios. Fuente Bricolage Grotesque (OFL, `fuentes/`). Oboe (Apache 2.0) y Ableton Link (GPLv2) se descargan al armar.
