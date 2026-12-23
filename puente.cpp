// Une el motor con la pantalla: funciones sencillas para WebAssembly y para el motor nativo de Android
#include "motor/ave.h"
#define API extern "C" __attribute__((used, visibility("default")))
namespace { ave::Motor* M = nullptr; float L[ave::BLOQUE], R[ave::BLOQUE]; float carga[ave::MAXLARGO]; }
API void init(float sr, int semilla) { if (!M) M = ave::crea(sr, (uint32_t)semilla); }
API void setAve(int capa, int a) { ave::ponAve(M, capa, a); }
API int getAve(int capa) { return ave::aveDe(M, capa); }
API void setP(int capa, int i, float v) { ave::ponParam(M, capa, i, v); }
API float getP(int capa, int i) { return ave::param(M, capa, i); }
API void setM(int i, float v) { ave::ponMezcla(M, i, v); }
API void on(int n, float v) { ave::notaOn(M, n, v); }
API void off(int n) { ave::notaOff(M, n); }
API void alloff() { ave::todasOff(M); }
API void wheel(float v) { ave::rueda(M, v); }
API void bend(float v) { ave::doblar(M, v); }
API void fly(float x, float y) { ave::vuelo(M, x, y); }
API void bpm(float b) { ave::tempo(M, b); }
API void beat(double p) { ave::compas(M, p); }
API float* bufCarga() { return carga; }
API void load(int lugar, int n, float sr) { ave::cargaMuestra(M, lugar, carga, n, sr); }
API int sampleLen(int lugar) { return ave::largoMuestra(M, lugar); }
API void process(int n) { ave::procesa(M, L, R, n); }
API float* outL() { return L; }
API float* outR() { return R; }
API const float* scope() { return ave::osciloscopio(M); }
API int voices() { return ave::vocesActivas(M); }
API void step(int capa, int paso, int nota, float fz, float largo, float prob) { ave::secPaso(M, capa, paso, nota, fz, largo, prob); }
API int secpos() { return ave::secPos(M); }
static float CZ[64];
API float* cortesBuf() { return CZ; }
API int cortes(int lugar) { return ave::cortes(M, lugar, CZ, 32); }
