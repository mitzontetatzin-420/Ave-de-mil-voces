#include "../motor/ave.h"
#include <cstdio>
#include <vector>
using namespace ave;
int main() { for (int e = 0; e < 8; e++) { Motor* m = crea(48000, 77); ponAve(m, 0, CLARIN); ponMezcla(m, MCAPAB, 0); ponParam(m, 0, A1, (e + .5f) / 8); ponParam(m, 0, A2, .4f); ponParam(m, 0, A3, .5f); ponParam(m, 0, A4, 0); ponParam(m, 0, CORTE, 1); ponParam(m, 0, FENV, .5f); ponParam(m, 0, RENVIO, 0);
  char f[80]; snprintf(f, 80, "/tmp/claude-0/s/881126508275/scratchpad/esp%d.raw", e); FILE* o = fopen(f, "wb"); float l[128], r[128]; notaOn(m, 67, .8f);
  for (int b = 0; b < 375 * 4; b++) { procesa(m, l, r, 128); fwrite(l, 4, 128, o); } fclose(o); destruye(m); } }
