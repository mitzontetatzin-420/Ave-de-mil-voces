#!/bin/bash
# Motor para el navegador (WebAssembly)
cd "$(dirname "$0")"
emcc -std=c++17 -O3 -ffast-math -fno-finite-math-only -fno-exceptions -fno-rtti -fno-threadsafe-statics puente.cpp motor/ave.cpp \
  -sSTANDALONE_WASM --no-entry -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432 -o motor.wasm
