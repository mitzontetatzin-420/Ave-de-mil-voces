// Ave de mil voces, by Natural Waves: motor de sonido.
// C++17 sin dependencias. Lo usan la APK (nativo) y la version web (WebAssembly).
#pragma once
#include <cstdint>

namespace ave {

constexpr int AVES = 5;        // Quetzal, Colibri, Clarin, Tecolote, Guacamaya
constexpr int CAPAS = 2;       // A y B, como en Nahual
constexpr int NP = 58;         // parametros de una capa, todos de 0 a 1
constexpr int VOCES = 8;       // por capa
constexpr int BLOQUE = 128;    // muestras maximas por llamada a procesa()
constexpr int MUESTRAS = 8;    // lugares para cantos grabados o cargados
constexpr int MAXLARGO = 48000 * 12;

enum Ave { QUETZAL, COLIBRI, CLARIN, TECOLOTE, GUACAMAYA };

// Parametros de una capa. A1..A6 cambian de sentido segun el ave.
enum P {
  VOL, A1, A2, A3, A4, A5, A6, RUIDO,
  FTIPO, CORTE, RESO, CALOR, FENV, FTECLA, FA, FD, FS, FR,
  AA, AD, AS, AR,
  LFORMA, LVEL, LTONO, LFILTRO, LTIMBRE,
  MODO, GLIDE, ANCHO, PANEO,
  DTIPO, DCANT, CORO, ETIEMPO, ERETRO, EMEZCLA, EBRILLO, RENVIO,
  VEL, BEND, OCTAVA, ETIMBRE, FINO, FUENTE, LUGAR, LIBRE, RESERVA,
  CANTO, CFIJO, CLAZO, CINI,  // canto del ave: cuanto canto contra osciladores, afinado/libre, repetir rebanada, posicion
  CMODO, CTAM, CDENS, CDISP, CREC, CLUGAR  // forma (tono, nube, rebanadas), tamano del grano, densidad, dispersion, recorrido, que grabacion (0 = la del ave, k/8 = lugar k)
};

// Mezcla de las dos capas y sala compartida
enum M { MMODO, MPUNTO, MVOLA, MVOLB, MSALA, MBRILLO, MVOL, MCAPAB,
         MARP, MARPMODO, MARPVEL, MARPOCT, MARPGATE, MARPHOLD, MSEC, MSWING, MCAPAA, MTECLADO, MAFIN, MTRANSP, MCURVA, MESCALA, MTONICA, NM };  // escala: 0 libre, luego mayor, menor, penta mayor, penta menor, dorica, frigia, hirajoshi (8 opciones); tonica 0..11 /11  // MTECLADO: 0 las dos (segun MMODO), .5 solo A, 1 solo B  // arpegiador: encendido, sube/baja/ambos/azar, ritmo, octavas, largo, sostener

struct Motor;
Motor* crea(float sr, uint32_t semilla);
void destruye(Motor*);
void ponAve(Motor*, int capa, int ave);   // cambia el motor de la capa
int aveDe(Motor*, int capa);
void ponParam(Motor*, int capa, int i, float v);
float param(Motor*, int capa, int i);
void ponMezcla(Motor*, int i, float v);
void notaOn(Motor*, int nota, float fuerza);
void notaOff(Motor*, int nota);
void todasOff(Motor*);
void tempo(Motor*, float bpm);
void compas(Motor*, double pulso);   // posicion en pulsos (Ableton Link); negativo = reloj propio
void rueda(Motor*, float v);           // rueda de modulacion 0..1
void doblar(Motor*, float v);          // -1..1
void vuelo(Motor*, float x, float y);  // panel de vuelo 0..1, 0.5 = sin cambio
// Carga un canto (mono). Copia los datos; se puede llamar desde otro hilo.
void cargaMuestra(Motor*, int lugar, const float* datos, int largo, float srOrigen);
// Cortes (trinos) que el motor encontro en un canto: llena pares inicio,fin (0..1) y regresa cuantos
int cortes(Motor*, int lugar, float* out, int max);
int largoMuestra(Motor*, int lugar);
void procesa(Motor*, float* L, float* R, int n);
const float* osciloscopio(Motor*);     // 128 valores recientes
int vocesActivas(Motor*);
// Secuenciador: 16 pasos por capa (dieciseisavos). nota < 0 = paso apagado. MSEC lo arranca, MSWING lo columpia.
constexpr int PASOS = 16;
void secPaso(Motor*, int capa, int paso, int nota, float fuerza, float largo, float prob);
int secPos(Motor*);   // paso que suena ahora, -1 si esta parado

} // namespace ave
