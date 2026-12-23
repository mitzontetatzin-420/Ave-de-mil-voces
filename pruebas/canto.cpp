// Prueba: el canto real entra al sonido del ave, sigue al teclado o queda fijo; la afinacion 432 baja el tono
#include "../motor/ave.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace ave;
static float pico(std::vector<float>& x) { int N = 16384; double mejor = 0; float fm = 0; for (float f = 100; f < 4000; f += 1) { double re = 0, im = 0; for (int i = 0; i < N; i++) { re += x[i] * cos(2 * M_PI * f * i / 48000); im += x[i] * sin(2 * M_PI * f * i / 48000); } double a = re * re + im * im; if (a > mejor) { mejor = a; fm = f; } } return fm; }
static float toca(float canto, float fijo, int nota, float afin, int ave = QUETZAL) {
  Motor* m = crea(48000, 1); std::vector<float> d(48000 * 2); for (size_t i = 0; i < d.size(); i++) d[i] = sinf(2 * M_PI * 1000 * i / 48000.f);
  cargaMuestra(m, 0, d.data(), (int)d.size(), 48000); ponAve(m, 0, ave); ponMezcla(m, MCAPAB, 0); ponMezcla(m, MAFIN, afin);
  ponParam(m, 0, CANTO, canto); ponParam(m, 0, CFIJO, fijo); ponParam(m, 0, CORTE, 1); ponParam(m, 0, RENVIO, 0); ponParam(m, 0, CORO, 0); ponParam(m, 0, EMEZCLA, 0); ponParam(m, 0, LTONO, 0); ponParam(m, 0, DCANT, 0);
  notaOn(m, nota, .9f); float L[128], R[128]; std::vector<float> x; for (int b = 0; b < 200; b++) { procesa(m, L, R, 128); if (b > 60) x.insert(x.end(), L, L + 128); } destruye(m); x.resize(16384); return pico(x); }
int main() { int f = 0;
  float a = toca(1, 1, 60, 25 / 51.f), b = toca(1, 1, 72, 25 / 51.f), c = toca(1, 0, 72, 25 / 51.f), d = toca(0, 0, 69, 25 / 51.f), e = toca(0, 0, 69, 17 / 51.f);
  printf("canto fijo, Do4: %.0f Hz (1000) | canto fijo, Do5: %.0f Hz (1000) | canto sigue teclado, Do5: %.0f Hz (2000)\n", a, b, c);
  printf("sin canto, La4 a 440: %.0f Hz | a 432: %.0f Hz\n", d, e);
  if (fabs(a - 1000) > 15 || fabs(b - 1000) > 15 || fabs(c - 2000) > 30 || fabs(d - 440) > 4 || fabs(e - 432) > 4) f = 1;
  printf(f ? "FALLA\n" : "canto ok\n"); return f; }
