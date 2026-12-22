// Prueba del secuenciador: avanza a tiempo, suena, respeta el columpio y se calla al parar
#include "../motor/ave.h"
#include <cstdio>
#include <cmath>
using namespace ave;
int main() {
  Motor* m = crea(48000, 5); ponAve(m, 0, QUETZAL); ponMezcla(m, MCAPAB, 0); tempo(m, 120);
  for (int p = 0; p < PASOS; p++) secPaso(m, 0, p, p % 4 == 0 ? 48 : -1, .9f, .4f, 1);
  float L[128], R[128]; int fallas = 0;
  ponMezcla(m, MSEC, 1);
  int cambios = 0, ult = -9; double tPrimero[PASOS]; for (double& x : tPrimero) x = -1; float pico = 0;
  for (int b = 0; b < 48000 * 2 / 128; b++) { procesa(m, L, R, 128); for (float x : L) pico = std::fmax(pico, std::fabs(x)); int p = secPos(m); if (p != ult) { cambios++; ult = p; if (p >= 0 && tPrimero[p] < 0) tPrimero[p] = b * 128 / 48000.0; } }
  // a 120 BPM un dieciseisavo dura 0.125 s: en 2 s son 16 pasos
  printf("pasos en 2 s: %d (esperado 16), paso 4 a los %.3f s (esperado .5), pico %.2f\n", cambios, tPrimero[4], pico);
  if (cambios < 15 || cambios > 17 || std::fabs(tPrimero[4] - .5) > .01 || pico < .05f) fallas++;
  // columpio: el paso 1 (segundo) llega tarde
  Motor* m2 = crea(48000, 5); tempo(m2, 120); ponMezcla(m2, MSWING, .6f); ponMezcla(m2, MSEC, 1); double t1 = -1;
  for (int b = 0; b < 200; b++) { procesa(m2, L, R, 128); if (secPos(m2) == 1 && t1 < 0) t1 = b * 128 / 48000.0; }
  printf("con columpio el paso 2 llega a los %.3f s (sin columpio .125)\n", t1); if (!(t1 > .15)) fallas++;
  ponMezcla(m, MSEC, 0); float cola = 0; for (int b = 0; b < 48000 * 3 / 128; b++) { procesa(m, L, R, 128); if (b > 48000 * 2.5 / 128) for (float x : L) cola = std::fmax(cola, std::fabs(x)); }
  printf("al parar: paso %d, sonido que queda %.4f\n", secPos(m), cola); if (secPos(m) != -1 || cola > .02f) fallas++;
  printf(fallas ? "FALLA\n" : "secuencia ok\n"); return fallas;
}
