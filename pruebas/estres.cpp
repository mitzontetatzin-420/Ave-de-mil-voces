// Prueba de estres con AddressSanitizer: parametros al azar, cantos de varios largos, muchas notas.
// Busca lecturas fuera de memoria que en el navegador no truenan pero en Android si.
#include "../motor/ave.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
using namespace ave;
int main(int argc, char** argv) {
  int rondas = argc > 1 ? atoi(argv[1]) : 300; srand(7);
  auto rf = [] { return rand() / (float)RAND_MAX; };
  for (int r = 0; r < rondas; r++) {
    Motor* m = crea(48000, r + 1);
    const int largos[8] = {0, 62400, 100800, 216000, 480000, 383000, 48000 * 12, 1000};
    for (int k = 0; k < 8; k++) { int n = largos[(k + r) % 8]; float sr = (r % 3 == 0) ? 44100.f : 48000.f; std::vector<float> d(n); for (int i = 0; i < n; i++) d[i] = sinf(i * .3f) * rf(); cargaMuestra(m, k, n ? d.data() : nullptr, n, sr); }
    for (int c = 0; c < 2; c++) { ponAve(m, c, rand() % 5); for (int i = 0; i < NP; i++) ponParam(m, c, i, (r % 4 == 0) ? (rand() % 2) * 1.f : rf()); }
    for (int i = 0; i < NM; i++) ponMezcla(m, i, rf()); tempo(m, 60 + rf() * 140);
    float L[128], R[128]; int act[16] = {0};
    for (int b = 0; b < 2000; b++) {
      if (rand() % 20 == 0) { int n = 24 + rand() % 72; notaOn(m, n, rf()); }
      if (rand() % 25 == 0) { notaOff(m, 24 + rand() % 72); }
      if (rand() % 200 == 0) todasOff(m);
      if (rand() % 50 == 0) { int c = rand() % 2; ponParam(m, c, rand() % NP, rf()); }
      if (rand() % 300 == 0) ponAve(m, rand() % 2, rand() % 5);
      if (rand() % 10 == 0) secPaso(m, rand() % 3 - (rand() % 5 == 0), rand() % 18 - 1, rand() % 140 - 10, rf(), rf(), rf());
      if (rand() % 400 == 0) ponMezcla(m, MSEC, rf());
      if (rand() % 100 == 0) vuelo(m, rf(), rf());
      if (rand() % 100 == 0) doblar(m, rf() * 2 - 1);
      procesa(m, L, R, 128);
      for (int i = 0; i < 128; i++) if (!std::isfinite(L[i])) { printf("NaN ronda %d bloque %d\n", r, b); return 1; }
    }
    destruye(m);
  }
  printf("estres ok\n"); return 0;
}
