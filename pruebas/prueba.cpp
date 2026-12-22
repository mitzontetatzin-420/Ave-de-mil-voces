// Prueba del motor: cada ave suena, sin NaN, nivel razonable y cuanto CPU gasta
#include "../motor/ave.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstring>
using namespace ave;
static void wav(const char* f, const std::vector<float>& L, const std::vector<float>& R) { FILE* o = fopen(f, "wb"); int n = L.size(); int dt = n * 4, sr = 48000, br = sr * 4; short ch = 2, bi = 16, al = 4, pcm = 1; int rf = 36 + dt, fm = 16;
  fwrite("RIFF", 1, 4, o); fwrite(&rf, 4, 1, o); fwrite("WAVEfmt ", 1, 8, o); fwrite(&fm, 4, 1, o); fwrite(&pcm, 2, 1, o); fwrite(&ch, 2, 1, o); fwrite(&sr, 4, 1, o); fwrite(&br, 4, 1, o); fwrite(&al, 2, 1, o); fwrite(&bi, 2, 1, o); fwrite("data", 1, 4, o); fwrite(&dt, 4, 1, o);
  for (int i = 0; i < n; i++) { short a = (short)lrintf(fmaxf(-1, fminf(1, L[i])) * 32767), b = (short)lrintf(fmaxf(-1, fminf(1, R[i])) * 32767); fwrite(&a, 2, 1, o); fwrite(&b, 2, 1, o); } fclose(o); }
#include <xmmintrin.h>
#include <pmmintrin.h>
int main(int argc, char** argv) { _mm_setcsr(_mm_getcsr() | 0x8040);  /* sin denormales, como en el celular */
  const char* nombres[5] = {"quetzal", "colibri", "clarin", "tecolote", "guacamaya"};
  int fallas = 0;
  for (int a = 0; a < 4; a++) {
    Motor* m = crea(48000, 1234); ponAve(m, 0, a); ponMezcla(m, MCAPAB, 0);
    if (a == CLARIN) { ponParam(m, 0, A1, .3f); ponParam(m, 0, AR, .5f); }
    std::vector<float> L, R; float bl[128], br[128]; double t = 0; float pico = 0, rms = 0; bool nan = false;
    const int notas[4] = {48, 55, 60, 64}; const int seg = 4 * 48000 / 128;
    for (int b = 0; b < seg; b++) {
      if (b == 10) for (int k = 0; k < 4; k++) notaOn(m, notas[k] + (a == CLARIN ? 24 : 0), .8f);
      if (b == seg * 2 / 3) for (int k = 0; k < 4; k++) notaOff(m, notas[k] + (a == CLARIN ? 24 : 0));
      auto t0 = std::chrono::steady_clock::now(); procesa(m, bl, br, 128); t += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
      for (int i = 0; i < 128; i++) { if (!std::isfinite(bl[i])) nan = true; pico = fmaxf(pico, fabsf(bl[i])); rms += bl[i] * bl[i]; L.push_back(bl[i]); R.push_back(br[i]); }
    }
    rms = sqrtf(rms / L.size()); const double cpu = t / 4.0 * 100;
    printf("%-10s pico %.2f  rms %.3f  cpu %.2f%% (4 notas)  %s\n", nombres[a], pico, rms, cpu, nan ? "NaN!" : "");
    if (nan || pico < .02f) fallas++;
    char f[64]; snprintf(f, 64, "/tmp/claude-0/s/881126508275/scratchpad/ave_%s.wav", nombres[a]); wav(f, L, R); destruye(m);
  }
  // capas: Quetzal + Clarin juntas, 8 notas, peor caso de CPU
  { Motor* m = crea(48000, 5); ponAve(m, 0, QUETZAL); ponAve(m, 1, TECOLOTE); ponMezcla(m, MCAPAB, 1); float bl[128], br[128]; double t = 0;
    for (int k = 0; k < 8; k++) notaOn(m, 48 + k * 3, .9f); ponParam(m, 0, DCANT, .5f); ponParam(m, 0, CORO, .5f); ponParam(m, 0, EMEZCLA, .4f); ponParam(m, 1, EMEZCLA, .4f); ponParam(m, 1, A3, .8f);
    for (int b = 0; b < 3 * 375; b++) { auto t0 = std::chrono::steady_clock::now(); procesa(m, bl, br, 128); t += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
    printf("peor caso: 2 capas x 8 voces con efectos: cpu %.2f%%\n", t / 3 * 100); destruye(m); }
  return fallas;
}
