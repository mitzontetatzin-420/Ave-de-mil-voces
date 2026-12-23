// Prueba del canto como instrumento: analisis, Tono afinado a la nota, Rebanadas distintas por tecla y Nube estable
#include "../motor/ave.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>
using namespace ave;
static std::vector<float> lee(const std::string& r) { FILE* f = fopen(r.c_str(), "rb"); std::vector<float> d; if (!f) return d; fseek(f, 0, SEEK_END); long n = ftell(f) / 4; fseek(f, 0, SEEK_SET); d.resize(n); fread(d.data(), 4, n, f); fclose(f); return d; }
static float tonoDominante(const std::vector<float>& x, float lo, float hi) { int N = (int)x.size(); double best = 0; float fm = 0; for (float fr = lo; fr < hi; fr += .5f) { double re = 0, im = 0; for (int i = 0; i < N; i++) { re += x[i] * cos(2 * M_PI * fr * i / 48000); im += x[i] * sin(2 * M_PI * fr * i / 48000); } if (re * re + im * im > best) { best = re * re + im * im; fm = fr; } } return fm; }
static Motor* nuevo(const char* dir, int ave, float modo) { Motor* m = crea(48000, 1); const char* n[4] = {"1-quetzal", "2-colibri", "3-clarin", "4-tecolote"};
  for (int k = 0; k < 4; k++) { auto d = lee(std::string(dir) + "/" + n[k] + ".raw"); cargaMuestra(m, k, d.data(), (int)d.size(), 48000); }
  ponAve(m, 0, ave); ponMezcla(m, MCAPAB, 0); for (int i : {RENVIO, CORO, EMEZCLA, DCANT, LTONO, LFILTRO, LTIMBRE}) ponParam(m, 0, i, 0); ponParam(m, 0, CORTE, 1); ponParam(m, 0, FENV, .5f);
  ponParam(m, 0, CANTO, 1); ponParam(m, 0, CMODO, modo); ponParam(m, 0, CINI, .3f); ponParam(m, 0, CTAM, .5f); ponParam(m, 0, CDISP, 0); ponParam(m, 0, CDENS, .5f); ponParam(m, 0, CREC, .5f); ponParam(m, 0, CFIJO, 0); ponParam(m, 0, AS, 1); ponParam(m, 0, AA, 0); return m; }
static std::vector<float> toca(Motor* m, int nota, int bloques) { float L[128], R[128]; std::vector<float> x; notaOn(m, nota, .9f); for (int b = 0; b < bloques; b++) { procesa(m, L, R, 128); x.insert(x.end(), L, L + 128); } notaOff(m, nota); return x; }
int main(int c, char** v) { const char* dir = c > 1 ? v[1] : "."; int fallas = 0;
  { Motor* m = nuevo(dir, 0, 0); float cz[32]; for (int k = 0; k < 4; k++) { int n = cortes(m, k, cz, 16); printf("lugar %d: %d trinos, primero %.3f-%.3f\n", k + 1, n, cz[0], cz[1]); if (n < 1) fallas++; } destruye(m); }
  for (int ave = 0; ave < 4; ave++) { Motor* m = nuevo(dir, ave, 0); ponParam(m, 0, CTAM, 0); auto x = toca(m, 57, 300); std::vector<float> y(x.begin() + 12000, x.begin() + 12000 + 9600); float fd = tonoDominante(y, 150, 900); destruye(m);
    auto amp = [&](float fr) { double re = 0, im = 0; for (size_t i = 0; i < y.size(); i++) { re += y[i] * cos(2 * M_PI * fr * i / 48000); im += y[i] * sin(2 * M_PI * fr * i / 48000); } return sqrt(re * re + im * im) / y.size(); }; printf("Tono afinado, ave %d, nota La3: pico %.1f Hz | armonicos 1-4: %.4f %.4f %.4f %.4f\n", ave, fd, amp(220), amp(440), amp(660), amp(880)); bool ok = fabs(fd - 220) < 220 * .02f; /* la fundamental debe ser la nota */ if (!ok) fallas++; }
  { Motor* m = nuevo(dir, 2, 0); ponParam(m, 0, CTAM, 0); ponMezcla(m, MESCALA, 1.f / 7); ponMezcla(m, MTONICA, 0); auto x = toca(m, 61, 300); std::vector<float> y(x.begin() + 12000, x.begin() + 21600); float fd = tonoDominante(y, 200, 300);
    printf("Escala mayor: Do# (277 Hz) cae en Do (%.1f Hz)\n", fd); if (fabs(fd - 261.6f) > 5) fallas++; destruye(m); }
  { Motor* m = nuevo(dir, 2, 1.f); auto a = toca(m, 36, 200); destruye(m); m = nuevo(dir, 2, 1.f); auto b = toca(m, 37, 200); destruye(m); double ea = 0, eb = 0, dif = 0; for (size_t i = 0; i < a.size(); i++) { ea += a[i] * a[i]; eb += b[i] * b[i]; dif += (a[i] - b[i]) * (a[i] - b[i]); }
    printf("Rebanadas: tecla 36 energia %.2f, tecla 37 %.2f, diferencia %.2f\n", ea, eb, dif); if (ea < .5 || eb < .5 || dif < .3 * (ea + eb)) fallas++; }
  { Motor* m = nuevo(dir, 3, .5f); ponParam(m, 0, CDISP, .6f); ponParam(m, 0, CREC, .7f); auto x = toca(m, 48, 400); double e = 0; bool nan = false; float pk = 0; for (float s : x) { e += s * s; nan |= !std::isfinite(s); pk = fmaxf(pk, fabsf(s)); } destruye(m);
    printf("Nube del Tecolote: rms %.3f, pico %.2f%s\n", sqrt(e / x.size()), pk, nan ? " NaN!" : ""); if (nan || e / x.size() < 1e-4) fallas++; }
  printf(fallas ? "FALLA (%d)\n" : "canto ok\n", fallas); return fallas; }
