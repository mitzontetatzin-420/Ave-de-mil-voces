#!/bin/bash
# Uso: prueba-emulador.sh [apk] [paquete] [carpeta]
# Abre la app en el emulador, corre la prueba interna y guarda capturas y registro
APK=${1:-/tmp/sal/Ave-de-mil-voces.apk}; P=${2:-mx.naturalwaves.avedemilvoces}; S=/tmp/fotos/${3:-aves}; mkdir -p $S
foto(){ adb exec-out screencap -p > $S/$1.png; }
for q in mx.naturalwaves.avedemilvoces mx.naturalwaves.avecanto; do [ "$q" != "$P" ] && adb shell am force-stop $q; done
adb install -r "$APK"; adb shell settings put secure immersive_mode_confirmations confirmed; adb logcat -c
adb shell am start -n $P/mx.naturalwaves.avedemilvoces.MainActivity --ez prueba true; sleep 5; foto 1-portada
for i in $(seq 40); do adb logcat -d | grep -q 'PRUEBA fin\|PRUEBA error' && break; sleep 2; done; foto 2-mezcla
adb shell input keyevent BACK; sleep 2; foto 3-tocar
read W H < <(adb shell wm size | tail -1 | sed 's/.*: //; s/x/ /'); if [ $H -gt $W ]; then t=$W; W=$H; H=$t; fi
adb shell input swipe $((W*60/100)) $((H*88/100)) $((W*60/100)) $((H*88/100)) 2500 & sleep 1.2; foto 4-nota; wait
adb shell input tap $((W*3/100)) $((H*30/100)); sleep 2; foto 5-voz
adb shell dumpsys meminfo $P | grep -E "TOTAL" | head -2 > $S/memoria.txt; adb shell top -b -n 1 | grep -iE "${P##*.}" | head -3 > $S/cpu.txt
adb logcat -d > $S/todo.txt; grep -E "AveMilVoces|AndroidRuntime|F DEBUG|FATAL" $S/todo.txt | tail -80 > $S/registro.txt; rm $S/todo.txt; echo "vivo: $(adb shell pidof $P)" >> $S/registro.txt
