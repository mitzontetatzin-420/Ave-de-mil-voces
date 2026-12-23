// Ave de mil voces, by Natural Waves: motor de sonido.
#include "ave.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

namespace ave {
namespace {

constexpr float PI = 3.14159265358979f, DOSPI = 6.28318530717959f;
inline float lim(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float mezcla(float a, float b, float t) { return a + (b - a) * t; }
inline float tanhR(float x) { x = lim(x, -3.f, 3.f); const float x2 = x * x; return x * (27 + x2) / (27 + 9 * x2); }
inline float e2(float x) { return std::exp2(x); }
inline float hz(float nota) { return 440.f * e2((nota - 69.f) / 12.f); }

struct Azar { uint32_t s; explicit Azar(uint32_t v = 1) : s(v ? v : 1) {} inline uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  inline float f() { return (u() >> 8) * (1.f / 16777216.f); } inline float b() { return f() * 2 - 1; } };

// ---------- tablas compartidas ----------
constexpr float DN = 1e-18f;  // ruido minimo inaudible contra denormales
constexpr int SEN = 4096;
float tSen[SEN + 1];
inline float sen(float fase) { float p = (fase - std::floor(fase)) * SEN; if (!(p >= 0.f && p < (float)SEN)) p = 0.f;  // protege de 1.0 por redondeo, NaN e infinitos
  const int i = (int)p; const float t = p - i; return tSen[i] + (tSen[i + 1] - tSen[i]) * t; }
constexpr int VEN = 1024; float tVen[VEN + 1];   // ventana de grano (Hann)

// Tablas de ondas de Guacamaya: 8 tablas x 16 cuadros x 8 niveles (uno por octava)
constexpr int TT = 8, TC = 16, TN = 8, TL = 1024;
std::vector<float> ondas;  // [t][c][n][TL+1]
inline const float* onda(int t, int c, int n) { return &ondas[(((size_t)t * TC + c) * TN + n) * (TL + 1)]; }

void fft(std::vector<float>& re, std::vector<float>& im, bool inv) {
  const int n = (int)re.size();
  for (int i = 1, j = 0; i < n; i++) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); } }
  for (int len = 2; len <= n; len <<= 1) { const double a = (inv ? 2 : -2) * M_PI / len; const float wr = (float)std::cos(a), wi = (float)std::sin(a);
    for (int i = 0; i < n; i += len) { float cr = 1, ci = 0; for (int k = 0; k < len / 2; k++) { const int p = i + k, q = p + len / 2; const float xr = re[q] * cr - im[q] * ci, xi = re[q] * ci + im[q] * cr;
      re[q] = re[p] - xr; im[q] = im[p] - xi; re[p] += xr; im[p] += xi; const float t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t; } } }
}

// Amplitud del armonico h (1..512) de la tabla t en la posicion x (0..1)
float espectro(int t, float x, int h, float& fase) {
  fase = 0; const float n = (float)h;
  switch (t) {
    case 0: return mezcla(1.f / n, (h & 1) ? 1.f / n : 0.f, x);                                 // Plumas: sierra a cuadrada
    case 1: { const float F[5][2] = {{730, 1090}, {530, 1840}, {270, 2290}, {570, 840}, {300, 870}};  // Vocal: a e i o u
      const float p = x * 4; const int i = std::min(3, (int)p); const float u = p - i, f1 = mezcla(F[i][0], F[i + 1][0], u), f2 = mezcla(F[i][1], F[i + 1][1], u), f = n * 130.f;
      return (std::exp(-std::pow((f - f1) / 90.f, 2)) + .6f * std::exp(-std::pow((f - f2) / 140.f, 2)) + .05f / n); }
    case 2: { const int F[] = {1, 2, 3, 5, 8, 13, 21, 34, 55}; float a = 0; for (int k = 0; k < 9; k++) if (h == F[k]) a = std::exp(-std::pow((k - x * 8) / 2.2f, 2)); fase = h * .7f; return a; }  // Cristal
    case 3: { const float w = mezcla(.5f, .04f, x); return std::sin(PI * n * w) / n; }               // Pulso
    case 4: { const int B[] = {1, 2, 3, 4, 6, 8, 10, 12, 16}; float a = 0; for (int k = 0; k < 9; k++) if (h == B[k]) a = (k == 0 ? 1.f : .5f + .5f * std::sin(x * 6.f + k)) / (1 + k * .25f); return a; }  // Organo
    case 5: { Azar r(h * 2654435761u + 7); const float a = r.f(), b = r.f(); fase = r.f() * 6.28f; return std::pow(a, 2.f - x * 1.5f) * std::exp(-n / (8 + x * 120)) * (b > .3f ? 1.f : .2f); }  // Metal
    case 6: { const float pico = 2 + x * 28; return 1.f / n * (1 + 4 * std::exp(-std::pow((n - pico) / (1 + pico * .15f), 2))) * std::exp(-n / 60); }  // Barro
    default: { const float c = 1 + x * 23; return std::exp(-std::pow((n - c) / 1.3f, 2)) + (h == 1 ? .25f : 0.f); }  // Arcoiris
  }
}

void hazOndas() {
  ondas.assign((size_t)TT * TC * TN * (TL + 1), 0.f);
  std::vector<float> re(TL), im(TL);
  for (int t = 0; t < TT; t++) for (int c = 0; c < TC; c++) {
    const float x = c / float(TC - 1); float gan = 1;
    for (int nv = 0; nv < TN; nv++) {
      const int maxH = 512 >> nv; std::fill(re.begin(), re.end(), 0.f); std::fill(im.begin(), im.end(), 0.f);
      for (int h = 1; h <= maxH && h < TL / 2; h++) { float f; const float a = espectro(t, x, h, f); re[h] = a * std::sin(f) * .5f; im[h] = -a * std::cos(f) * .5f; re[TL - h] = re[h]; im[TL - h] = -im[h]; }
      fft(re, im, true);
      if (nv == 0) { float p = 1e-6f; for (float v : re) p = std::max(p, std::fabs(v)); gan = .95f / p; }
      float* d = &ondas[(((size_t)t * TC + c) * TN + nv) * (TL + 1)]; for (int i = 0; i < TL; i++) d[i] = re[i] * gan; d[TL] = d[0];
    }
  }
}

bool listo = false;
constexpr bool GUACAMAYA_ACTIVA = false;
void inicia() {
  if (listo) return; listo = true;
  for (int i = 0; i <= SEN; i++) tSen[i] = (float)std::sin(2 * M_PI * i / SEN);
  for (int i = 0; i <= VEN; i++) tVen[i] = .5f - .5f * (float)std::cos(2 * M_PI * i / VEN);
  // las tablas de ondas solo servian a la Guacamaya, que ya no esta en la app: no se construyen (ahorra arranque)
  if (GUACAMAYA_ACTIVA) hazOndas();
}

inline float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }

// ---------- envolvente ----------
struct Env {
  int etapa = 0; float v = 0, ca = 0, cd = 0, cr = 0, s = 0;
  void tiempos(float a, float d, float sus, float r, float sr) { auto c = [&](float t) { return 1 - std::exp(-1.f / (std::max(t, .0005f) * sr)); }; ca = c(a * .6f); cd = c(d * .35f); cr = c(r * .35f); s = sus; }
  void dispara(bool desdeCero) { etapa = 1; if (desdeCero) v = 0; }
  void suelta() { if (etapa) etapa = 4; }
  inline float paso() { switch (etapa) { case 1: v += (1.25f - v) * ca; if (v >= 1) { v = 1; etapa = 2; } break; case 2: v += (s - v) * cd; break; case 4: v -= v * cr; if (v < 1e-4f) { v = 0; etapa = 0; } break; default: break; } return v; }
};

// ---------- cantos sinteticos ----------
// Un pajaro: canta silabas una tras otra segun su especie.
struct Pajaro {
  Azar r{1}; float t = 0, dur = .1f, hueco = .1f, f0 = 1, f1 = 1, curva = 0, fase = 0, fase2 = 0, a = 0, ruido = 0, desv = 0;
  int especie = 0, cuenta = 0, paso = 0; bool sonando = false; float am = 0, faseAm = 0, lp = 0, lr = 0;
  void nueva(float vel, float rango) {
    const float k = 1.f / vel; sonando = true; t = 0; paso++;
    switch (especie) {
      case 0: dur = (.25f + r.f() * .35f) * k; f0 = 1; f1 = e2(rango * (.3f + r.f() * .5f)); curva = 1; hueco = (.15f + r.f() * .5f) * k; break;              // silbido: sube y baja
      case 1: if (cuenta <= 0) cuenta = 5 + (int)(r.f() * 10); cuenta--; dur = (.025f + r.f() * .025f) * k; f0 = e2(rango * .9f); f1 = 1; curva = 0; hueco = cuenta ? .012f * k : (.35f + r.f() * .6f) * k; break;  // trino
      case 2: dur = (.03f + r.f() * .09f) * k; f0 = e2(r.b() * rango * .8f); f1 = e2(r.b() * rango * .8f); curva = r.f() > .7f ? 1.f : 0.f; hueco = (r.f() > .85f ? .25f : .015f + r.f() * .05f) * k; break;  // gorjeo
      case 3: if ((paso & 1) == 1) { dur = .17f * k; f0 = e2(rango * .55f); f1 = e2(rango * .62f); hueco = .06f * k; } else { dur = .3f * k; f0 = e2(rango * .1f); f1 = e2(-rango * .15f); hueco = (.7f + r.f() * .5f) * k; } curva = 0; break;  // llamado fii-uu
      case 4: { const int s = paso % 4; dur = (s == 3 ? .45f : .16f) * k; f0 = 1; f1 = s == 3 ? e2(-.12f * rango) : 1.f; curva = 0; hueco = (s == 3 ? 1.6f + r.f() : .12f) * k; break; }  // tecolote: hu hu hu-huuu
      case 5: { if (cuenta <= 0) cuenta = 3 + (int)(r.f() * 3); cuenta--; dur = (.1f + r.f() * .05f) * k; f0 = e2(rango * .2f); f1 = e2(-rango * .25f); curva = 0; hueco = cuenta ? .05f * k : (.6f + r.f() * .8f) * k; break; }  // chachalaca, raspa
      case 6: dur = (.04f + r.f() * .05f) * k; f0 = e2(-rango * .6f); f1 = e2(rango * (.6f + r.f() * .5f)); curva = 2; hueco = (.08f + r.f() * .5f) * k; break;  // gota: zanate liquido
      default: dur = (.5f + r.f()) * k; f0 = 1; f1 = 1; curva = 0; hueco = (.02f + r.f() * .2f) * k; break;  // zumbido de colibri
    }
    lr = std::log2(f1 / f0);  // se calcula una vez por silaba y no en cada muestra
  }
  // fb: frecuencia base en Hz. Devuelve una muestra.
  inline float muestra(float fb, float vel, float rango, float aspero, float brillo, float dt) {
    if (!sonando) { t += dt; if (t >= hueco) nueva(vel, rango); return 0; }
    const float x = t / dur; if (x >= 1) { sonando = false; t = 0; return 0; }
    float g = curva == 1 ? sen(x * .5f) : (curva == 2 ? x * x : x);  // forma del barrido
    float f = fb * f0 * e2(lr * g) * (1 + desv);
    float amp = sen(std::min(1.f, x * 1.15f) * .5f); amp = std::sqrt(std::max(0.f, amp));
    float s;
    if (especie == 7) {  // alas: ruido pulsado + destellos
      faseAm += 48 * dt; ruido = r.b(); lp += (ruido - lp) * .35f; s = lp * (.5f + .5f * sen(faseAm)) * .9f; fase += f * 1.8f * dt; s += .25f * sen(fase) * (x > .8f ? 1.f : 0.f);
    } else {
      fase += f * dt; if (fase > 1) fase -= 1; fase2 += f * 2 * dt; if (fase2 > 1) fase2 -= 1;
      s = sen(fase) + brillo * (.35f * sen(fase2) + .15f * sen(fase * 3));
      if (especie == 4) { s = sen(fase) * .9f; lp += (r.b() - lp) * .08f; s += lp * (.12f + aspero * .8f); }
      if (especie == 5 || aspero > 0) { faseAm += (especie == 5 ? 70.f : 30.f + aspero * 120.f) * dt; if (faseAm > 1) faseAm -= 1; const float k = especie == 5 ? std::max(.6f, aspero) : aspero;
        s *= 1 - k + k * (faseAm < .5f ? 1.f : -.2f); s += k * .35f * r.b(); }
    }
    t += dt; return s * amp;
  }
};

// Ritmo base de cada especie (multiplica la frecuencia de la nota)
const float BASE[8] = {1.f, 1.f, 1.f, 1.f, .25f, .5f, 1.f, 1.f};

// ---------- muestras ----------
// Un canto cargado y lo que el motor sabe de el: tono que canta (f0), energia y sus trinos (cortes)
struct Muestra { std::vector<float> d; int hop = 480; std::vector<float> f0, env; std::vector<int> voz, vozPk; std::vector<std::pair<int, int>> cortes;
  // la perilla Posicion solo recorre los momentos donde el ave si canta (se salta los silencios)
  float posVoz(float x) const { if (voz.empty()) return x * (d.size() - 1); const int k = std::clamp((int)(x * voz.size()), 0, (int)voz.size() - 1); return (float)std::max(0, vozPk[k] - 48); }  /* justo en el golpe mas fuerte de ese momento: nunca cae entre dos chasquidos */
  float raiz(float pos) const { if (f0.empty()) return 2000.f; const int k = std::clamp((int)(pos / hop), 0, (int)f0.size() - 1); return f0[k]; } };
// Escucha el canto una vez al cargarlo: que tono tiene en cada momento y donde empieza y acaba cada trino
void analiza(Muestra& mu, float sr) {
  const int N = (int)mu.d.size(), W = 1024, H = mu.hop; if (N < W) { mu.cortes = {{0, std::max(0, N - 1)}}; return; }
  const int F = (N - W) / H + 1; mu.f0.assign(F, 0); mu.env.assign(F, 0); std::vector<float> re(W), im(W);
  const int b0 = std::max(2, (int)(250.f * W / sr)), b1 = std::min(W / 2 - 2, (int)(11000.f * W / sr));
  for (int k = 0; k < F; k++) { const int o = k * H; double e = 0;
    for (int i = 0; i < W; i++) { const float x = mu.d[o + i]; e += x * x; re[i] = x * tVen[i * VEN / W]; im[i] = 0; }
    mu.env[k] = (float)std::sqrt(e / W); fft(re, im, false);
    int bi = b0; float best = 0; for (int b = b0; b <= b1; b++) { const float g = re[b] * re[b] + im[b] * im[b]; if (g > best) { best = g; bi = b; } }
    auto mg = [&](int b) { return std::sqrt(re[b] * re[b] + im[b] * im[b]); }; const float a = mg(bi - 1), c0 = mg(bi), c = mg(bi + 1), den = a - 2 * c0 + c;
    float fpico = (bi + (den != 0 ? .5f * (a - c) / den : 0)) * sr / W;
    // la fundamental: autocorrelacion (el primer pico fuerte), para no confundir un armonico con la nota del ave
    for (int b = 0; b < W; b++) { const float g = re[b] * re[b] + im[b] * im[b]; re[b] = g; im[b] = 0; } fft(re, im, true);
    const float r0 = std::max(1e-12f, re[0]); const int lmin = std::max(2, (int)(sr / 11000.f)), lmax = std::min(W / 2 - 2, (int)(sr / 150.f)); float fac = 0;
    for (int l = lmin + 1; l < lmax; l++) if (re[l] > re[l - 1] && re[l] >= re[l + 1] && re[l] > .45f * r0) { const float y0 = re[l - 1], y1 = re[l], y2 = re[l + 1], dd = y0 - 2 * y1 + y2; fac = sr / (l + (dd != 0 ? .5f * (y0 - y2) / dd : 0)); break; }
    mu.f0[k] = fac > 0 ? fac : fpico; }
  float emax = 1e-9f; for (float e : mu.env) emax = std::max(emax, e);
  // donde casi no hay canto, el tono se queda con el ultimo que si sono
  float ult = -1; for (int k = 0; k < F; k++) { if (mu.env[k] > .1f * emax) ult = mu.f0[k]; else if (ult > 0) mu.f0[k] = ult; }
  ult = -1; for (int k = F - 1; k >= 0; k--) { if (mu.env[k] > .1f * emax) ult = mu.f0[k]; else if (ult > 0 && mu.env[k] <= .1f * emax) mu.f0[k] = ult; }
  mu.voz.clear(); mu.vozPk.clear(); for (int k = 0; k < F; k++) if (mu.env[k] > .25f * emax) { mu.voz.push_back(k); int b = k * H; float bm = 0; for (int i = k * H; i < std::min(N, k * H + W); i++) if (std::fabs(mu.d[i]) > bm) { bm = std::fabs(mu.d[i]); b = i; } mu.vozPk.push_back(b); }
  // trinos: tramos donde la energia sube del umbral, con un poco de aire antes y despues
  std::vector<std::tuple<float, int, int>> tr; const float um = .14f * emax; bool on = false; int ini = 0; float pk = 0;
  for (int k = 0; k <= F; k++) { const float e = k < F ? mu.env[k] : 0;
    if (!on && e > um) { on = true; ini = k; pk = e; } else if (on) { pk = std::max(pk, e); if (e < um * .55f || k == F || k - ini > (int)(1.2f * sr / H)) { on = false; if (k - ini >= 3) tr.emplace_back(pk, std::max(0, ini * H - H), std::min(N - 1, k * H + W)); } } }
  if (tr.size() > 16) { std::sort(tr.begin(), tr.end(), [](auto& x, auto& y) { return std::get<0>(x) > std::get<0>(y); }); tr.resize(16); }
  std::sort(tr.begin(), tr.end(), [](auto& x, auto& y) { return std::get<1>(x) < std::get<1>(y); });
  mu.cortes.clear(); for (auto& t : tr) mu.cortes.emplace_back(std::get<1>(t), std::get<2>(t)); if (mu.cortes.empty()) mu.cortes = {{0, N - 1}};
}

// ---------- voz ----------
struct Voz {
  bool activa = false, gate = false; int nota = 0; float fuerza = 1, gan = 1, edad = 0, tono = 60, meta = 60, pan = 0;
  Env amp, fil; Azar r{1};
  float f1 = 0, f2 = 0, fs = 0, pm = 0, pm2 = 0, pc2 = 0, fb = 0, fb2 = 0, desv2 = 0;  // fases
  float z[4] = {0, 0, 0, 0}, ic1 = 0, ic2 = 0;  // filtro
  Pajaro aves[4];
  float pos = 0, cpos = -1;                               // muestra y canto real
  struct Grano { bool v = false; float p = 0, paso = 1, t = 0, dur = 1, pan = 0; } granos[16]; float sigGrano = 0, recorre = 0;  // granos del canto
  int corte = 0; float rpos = -1;  // rebanada que suena
  float tf = 0, tA = 0, tB = 0; int tPer = 0;  // tono: fase y dos cabezas que leen un ciclo del canto
  float hold = 0, cont = 0;
};

struct Capa {
  int ave = 0; float p[NP]; float lfo = 0, lfoSH = 0, lfoV = 0; Azar r{3}; Voz v[VOCES]; int orden = 0;
  // efectos
  float dlast = 0, dHold = 0, dCont = 0, dcx = 0, dcy = 0, dcxR = 0, dcyR = 0;
  std::vector<float> coroL, coroR; int coroW = 0; float coroF = 0;
  std::vector<float> ecoL, ecoR; int ecoW = 0; float ecoLp = 0, ecoLpR = 0, ecoT = .3f;
  float bufL[BLOQUE], bufR[BLOQUE];
  bool oida = false;  // hubo sonido hace poco (para apagar efectos)
  float silencio = 0;
};

const float DEF[NP] = {
  .8f, .2f, .2f, .3f, .5f, 0, .5f, 0,           // VOL A1..A6 RUIDO
  0, .6f, .2f, .2f, .6f, .5f, .02f, .35f, .6f, .35f,  // filtro y su envolvente
  .02f, .4f, .8f, .4f,                          // volumen
  0, .4f, 0, 0, 0,                              // lfo
  0, 0, .3f, .5f,                               // modo glide ancho paneo
  0, 0, 0, .45f, .3f, 0, .6f, .15f,             // efectos
  .6f, .17f, .5f, 0, .5f, 0, 0, 0, 0            // VEL BEND OCTAVA ETIMBRE FINO FUENTE LUGAR LIBRE
};

} // namespace

struct Motor {
  float sr, dt; Azar r; Capa c[CAPAS]; float mz[NM] = {0, .5f, .8f, .8f, .5f, .6f, .85f, 0, 0, 0, .5f, 0, .5f, 0, 0, 0, 1, 0, 25.f / 51.f, .5f, 2.f / 3.f, 0, 0};
  int apretada[128] = {};  // a que nota de la escala fue cada tecla (para soltar la misma); 0 = la misma
  // afinacion global en semitonos: La de 415 a 466 Hz y transporte de -12 a +12
  float global() const { return 12.f * std::log2((415.f + 51.f * mz[MAFIN]) / 440.f) + (float)(std::lround(mz[MTRANSP] * 24) - 12); }
  // secuenciador
  struct Paso { int nota = -1; float fz = .8f, largo = .5f, prob = 1; } sec[CAPAS][PASOS]; bool secAntes = false; double secInicio = 0; long secUlt = -1; int secPos = -1, secSuena[CAPAS] = {-1, -1}; double secFin[CAPAS] = {0, 0}; int extEdad = 1000;
  // arpegiador
  float bpm = 120; double pulso = 0, pulsoExt = -1; int arpNotas[32]; float arpFz[32]; int arpN = 0, apretadas = 0, arpPaso = 0, arpSuena = -1; double arpSig = 0, arpFin = 0; int arpDir = 1; bool arpCorre = false;
  float bend = 0, wheel = 0, vx = .5f, vy = .5f;
  std::shared_ptr<Muestra> mu[MUESTRAS]; std::shared_ptr<Muestra> bosque;
  // sala (reverb de 8 lineas)
  std::vector<float> sl[8]; int slW = 0; float slz[8] = {0}; int slLen[8];
  float scope[128]; int scopeW = 0; float limG = 1;
  explicit Motor(float s, uint32_t seed) : sr(s), dt(1.f / s), r(seed) {
    for (int k = 0; k < CAPAS; k++) { std::memcpy(c[k].p, DEF, sizeof DEF); c[k].r = Azar(seed * 7 + k * 31 + 1);
      c[k].coroL.assign(2048, 0); c[k].coroR.assign(2048, 0); c[k].ecoL.assign((size_t)(sr * 2) + 4, 0); c[k].ecoR.assign((size_t)(sr * 2) + 4, 0);
      for (int i = 0; i < VOCES; i++) { c[k].v[i].r = Azar(seed * 13 + k * 101 + i * 7 + 1); for (int j = 0; j < 4; j++) c[k].v[i].aves[j].r = Azar(seed + k * 977 + i * 53 + j * 11 + 5); } }
    c[1].ave = CLARIN;
    const int L[8] = {1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116};
    for (int i = 0; i < 8; i++) { slLen[i] = (int)(L[i] * sr / 44100.f); sl[i].assign((size_t)(slLen[i] * 2.2f) + 4, 0); }
    std::memset(scope, 0, sizeof scope);
    hazBosque();
  }
  // Un coro de pajaros sinteticos para que Tecolote tenga algo que desmenuzar sin grabar nada
  void hazBosque() {
    auto m = std::make_shared<Muestra>(); const int n = (int)(sr * 6); m->d.assign(n, 0);
    Pajaro p[10]; const int esp[10] = {2, 1, 0, 6, 3, 2, 1, 2, 0, 6}; const float fb[10] = {2600, 3400, 1900, 2200, 2900, 4100, 2300, 3100, 1500, 3700};
    for (int k = 0; k < 10; k++) { p[k].r = Azar(9001 + k * 77); p[k].especie = esp[k]; p[k].hueco = k * .17f; }
    Azar az(4242); float viento = 0, v2 = 0;
    for (int i = 0; i < n; i++) { float s = 0; for (int k = 0; k < 7; k++) s += p[k].muestra(fb[k], 1.2f, 1.1f, 0, .3f, dt) * .32f;
      viento += (az.b() - viento) * .02f; v2 += (viento - v2) * .02f; s += v2 * 1.5f * (.6f + .4f * std::sin(i * 6.2831853f / (sr * 3.7f))); m->d[i] = s; }
    float pk = 1e-6f; for (float x : m->d) pk = std::max(pk, std::fabs(x)); for (float& x : m->d) x *= .9f / pk;
    bosque = m;
  }
  float P(int k, int i) const { return c[k].p[i]; }
  int opc(int k, int i, int n) const { return std::min(n - 1, (int)(c[k].p[i] * n)); }
};

namespace {

void iniciaVoz(Motor& m, Capa& c, Voz& v, int nota, float fz, float gan, bool legato) {
  const bool reusar = legato && v.activa && v.gate;
  v.activa = true; v.gate = true; v.nota = nota; v.fuerza = fz; v.gan = gan; v.edad = 0;
  const int oct = (int)std::lround(c.p[OCTAVA] * 4) - 2;
  v.meta = nota + oct * 12 + (c.p[FINO] - .5f) + m.global();
  if (!reusar && (c.p[GLIDE] < .01f || !v.activa)) v.tono = v.meta;
  if (c.p[GLIDE] < .01f && !reusar) v.tono = v.meta;
  const float sr = m.sr;
  v.amp.tiempos(.001f * std::pow(10000.f, c.p[AA]), .003f * std::pow(3000.f, c.p[AD]), c.p[AS], .003f * std::pow(3000.f, c.p[AR]), sr);
  v.fil.tiempos(.001f * std::pow(10000.f, c.p[FA]), .003f * std::pow(3000.f, c.p[FD]), c.p[FS], .003f * std::pow(3000.f, c.p[FR]), sr);
  if (!reusar) {
    v.amp.dispara(v.amp.v < .001f); v.fil.dispara(true);
    v.f1 = v.r.f(); v.f2 = v.r.f(); v.fs = 0; v.pm = 0; v.pm2 = 0; v.pc2 = 0; v.fb = v.fb2 = 0;
    if (v.amp.v < .001f) { v.z[0] = v.z[1] = v.z[2] = v.z[3] = v.ic1 = v.ic2 = 0; }
    for (int j = 0; j < 4; j++) { auto& a = v.aves[j]; a.t = 0; a.sonando = false; a.hueco = j ? v.r.f() * .25f : 0; a.cuenta = 0; a.paso = 0; a.desv = j ? v.r.b() * .12f : 0; }
    // muestra: arranca en el inicio elegido
    v.pos = -1; v.cpos = -1; v.rpos = -1; v.tf = 0; v.tA = -1; v.tB = -1; v.recorre = 0; for (auto& g : v.granos) g.v = false; v.sigGrano = 0;
  }
  v.pan = (c.orden++ % 2 ? 1.f : -1.f) * c.p[ANCHO] * (.5f + .5f * v.r.f());
}

Voz* buscaVoz(Capa& c) {
  Voz* libre = nullptr; for (auto& v : c.v) if (!v.activa) { libre = &v; break; }
  if (libre) return libre;
  Voz* peor = &c.v[0]; float pe = -1;
  for (auto& v : c.v) { const float s = (v.gate ? 0.f : 1000.f) + v.edad - v.amp.v * 10; if (s > pe) { pe = s; peor = &v; } }
  return peor;
}

void notaCapa(Motor& m, int k, int nota, float fz, float gan) {
  Capa& c = m.c[k]; const int modo = m.opc(k, MODO, 3);
  if (modo > 0) { Voz& v = c.v[0]; const bool leg = modo == 2 && v.activa && v.gate; for (int i = 1; i < VOCES; i++) c.v[i].amp.suelta(); iniciaVoz(m, c, v, nota, fz, gan, leg); if (!leg && v.amp.etapa == 0) v.amp.dispara(true); return; }
  iniciaVoz(m, c, *buscaVoz(c), nota, fz, gan, false);
}

// Fuente de cada ave: llena s[] con n muestras de la voz
void fuente(Motor& m, Capa& c, Voz& v, float f, float timbreMod, float envF, float* s, int n) {
  const float dt = m.dt, *p = c.p; const float A[6] = {p[A1], p[A2], p[A3], p[A4], p[A5], p[A6]};
  switch (c.ave) {
    case QUETZAL: {
      static const float INT[9] = {-12, -7, -5, 0, 3, 4, 5, 7, 12};
      const float f2 = f * e2((INT[std::min(8, (int)(A[3] * 9))] + A[2] * A[2] * .6f) / 12.f), d1 = f * dt, d2 = f2 * dt, ds = f * .5f * dt;
      const float pw = lim(mezcla(.5f, .06f, A[5]) + timbreMod * .4f, .04f, .96f), sub = A[4], ruido = p[RUIDO];
      auto forma = [&](float ph, float d, float w) { float sw = 2 * ph - 1 - blep(ph, d); float ph2 = ph + 1 - pw; if (ph2 >= 1) ph2 -= 1; float sq = sw - (2 * ph2 - 1 - blep(ph2, d)); float tri = 1 - 4 * std::fabs(ph - .5f);
        return w < .5f ? mezcla(sw, sq, w * 2) : mezcla(sq, tri, (w - .5f) * 2); };
      for (int i = 0; i < n; i++) {
        float a = forma(v.f1, d1, A[0]), b = forma(v.f2, d2, A[1]); float sq = v.fs < .5f ? 1.f : -1.f;
        s[i] = (a + b) * .5f + sub * sq * .5f + ruido * v.r.b() * .5f;
        v.f1 += d1; if (v.f1 >= 1) v.f1 -= 1; v.f2 += d2; if (v.f2 >= 1) v.f2 -= 1; v.fs += ds; if (v.fs >= 1) v.fs -= 1;
      }
    } break;
    case COLIBRI: {
      static const float R[16] = {.5f, 1, 1.5f, 2, 2.5f, 3, 3.5f, 4, 5, 6, 7, 8, 9, 11, 13, 14};
      const float rm = R[std::min(15, (int)(A[0] * 16))] * (1 + A[5] * .045f), rc2 = R[std::min(15, (int)(A[3] * 16))];
      const float idx = lim(A[1] * A[1] * 10 * (1 + p[ETIMBRE] * 2 * envF) + timbreMod * 4, 0.f, 14.f), fbk = A[2] * 1.3f, mixB = A[4], ruido = p[RUIDO];
      const float dc = f * dt, dmod = f * rm * dt, dc2 = f * rc2 * dt;
      for (int i = 0; i < n; i++) {
        const float mo = sen(v.pm + v.fb * fbk * .16f); v.fb = (v.fb + mo) * .5f;
        const float a = sen(v.f1 + mo * idx * .16f);
        const float mo2 = sen(v.pm2); const float b = sen(v.pc2 + mo2 * idx * .1f);
        s[i] = a * (1 - mixB * .5f) + b * mixB * .7f + ruido * v.r.b() * .3f;
        v.f1 += dc; v.f1 -= (int)v.f1; v.pm += dmod; v.pm -= (int)v.pm; v.pc2 += dc2; v.pc2 -= (int)v.pc2; v.pm2 += f * dt; v.pm2 -= (int)v.pm2;
      }
    } break;
    case CLARIN: {
      if (p[FUENTE] < .5f) {
        const int esp = std::min(7, (int)(A[0] * 8)); const float vel = .4f * e2(A[1] * 2.6f), rango = A[2] * 1.6f + .05f, asp = lim(A[3] + timbreMod * .5f, 0.f, 1.f), brillo = A[5];
        const int bandada = 1 + std::min(3, (int)(A[4] * 4));
        const float natural = 2600.f * BASE[esp], fb = mezcla(f * 4 * BASE[esp], natural, p[LIBRE]);  // dos octavas arriba: el Do central canta cerca de 1 kHz
        for (int j = 0; j < bandada; j++) v.aves[j].especie = esp;
        const float g = 1.8f / std::sqrt((float)bandada);
        for (int i = 0; i < n; i++) { float x = 0; for (int j = 0; j < bandada; j++) x += v.aves[j].muestra(fb, vel, rango, asp, brillo, dt); s[i] = x * g + p[RUIDO] * v.r.b() * .3f; }
      } else {
        auto mm = std::atomic_load(&m.mu[std::min(MUESTRAS - 1, (int)(p[LUGAR] * MUESTRAS))]);
        if (!mm || mm->d.empty()) { std::fill(s, s + n, 0.f); break; }
        const auto& d = mm->d; const float N = (float)d.size(); const float ini = A[0] * (N - 2), largo = std::max(256.f, A[1] * (N - ini - 1)); const bool lazo = A[2] > .5f, rev = A[5] > .5f;
        const float paso = (f / 261.63f) * (rev ? -1.f : 1.f); const float bits = A[3]; const int bandada = 1 + std::min(3, (int)(A[4] * 4));
        if (v.pos < 0) v.pos = rev ? ini + largo - 1 : ini;
        const float qs = e2(16 - bits * 13) ; const float hold = 1 + bits * bits * 20;
        for (int i = 0; i < n; i++) {
          float x = 0;
          for (int j = 0; j < bandada; j++) { float q = v.pos + j * 1931.f * (1 + j * .07f); if (q >= ini + largo) q -= largo; const int i0 = (int)q; const float t = q - i0; if (i0 >= 0 && i0 + 1 < (int)d.size()) x += d[i0] + (d[i0 + 1] - d[i0]) * t; }
          x /= std::sqrt((float)bandada);
          v.pos += paso;
          if (!rev && v.pos >= ini + largo) { if (lazo) v.pos -= largo; else { v.pos = ini + largo - 1; x = 0; } }
          if (rev && v.pos < ini) { if (lazo) v.pos += largo; else { v.pos = ini; x = 0; } }
          if (bits > .01f) { if (++v.cont >= hold) { v.cont = 0; v.hold = std::round(x * qs) / qs; } x = v.hold; }
          s[i] = x * 2.2f;  // las grabaciones de campo tienen poco cuerpo: se suben para igualar al canto sintetico
        }
      }
    } break;
    case TECOLOTE: {
      std::shared_ptr<Muestra> mm = p[FUENTE] >= .5f ? std::atomic_load(&m.mu[std::min(MUESTRAS - 1, (int)(p[LUGAR] * MUESTRAS))]) : nullptr;
      if (!mm || mm->d.empty()) mm = m.bosque;
      const auto& d = mm->d; const float N = (float)d.size();
      const float pos = lim(A[0] + timbreMod * .3f, 0.f, 1.f) * (N - 1), dur = .01f * std::pow(50.f, A[1]) * m.sr, dens = 2 * std::pow(40.f, A[2]), disp = A[3] * .3f * N, azT = A[4] * 12, rev = A[5];
      const float paso = mezcla(f / 261.63f, 1.f, p[LIBRE]); const float gGr = 1.5f / std::sqrt(std::max(1.f, dens * dur / m.sr));
      for (int i = 0; i < n; i++) {
        v.sigGrano -= dt * dens;
        if (v.sigGrano <= 0) { v.sigGrano += 1; for (auto& g : v.granos) if (!g.v) { g.v = true; g.t = 0; g.dur = dur * (.8f + .4f * v.r.f()); g.p = lim(pos + v.r.b() * disp, 0.f, N - 2); g.paso = paso * e2(v.r.b() * azT / 12.f) * (v.r.f() < rev ? -1.f : 1.f); break; } }
        float x = 0;
        for (auto& g : v.granos) if (g.v) { const int i0 = (int)g.p; const float t = g.p - i0; const float smp = (i0 >= 0 && i0 + 1 < (int)N) ? d[i0] + (d[i0 + 1] - d[i0]) * t : 0;
          const float w = tVen[std::min(VEN, (int)(g.t / g.dur * VEN))]; x += smp * w; g.p += g.paso; g.t += 1; if (g.t >= g.dur || g.p < 0 || g.p >= N - 2) g.v = false; }
        s[i] = x * gGr * (p[FUENTE] >= .5f ? 2.f : 1.f) + p[RUIDO] * v.r.b() * .2f;
      }
    } break;
    default: {  // GUACAMAYA
      const int t = std::min(TT - 1, (int)(A[0] * TT)); const float x = lim(A[1] + timbreMod * .5f + p[ETIMBRE] * envF * .5f, 0.f, 1.f) * (TC - 1);
      const int c0 = std::min(TC - 2, (int)x); const float cu = x - c0;
      const float maxH = .5f / std::max(f * dt, 1e-6f); const int nv = lim(std::ceil(std::log2(512.f / std::max(1.f, maxH))), 0.f, (float)TN - 1);
      const float* w0 = onda(t, c0, nv), *w1 = onda(t, c0 + 1, nv);
      const float warp = (A[2] - .5f) * 2, det = e2(A[3] * A[3] * .5f / 12.f), sub = A[4], fold = A[5], d1 = f * dt, d2 = d1 * det;
      auto lee = [&](float ph) { if (warp != 0) { ph = warp > 0 ? std::pow(ph, 1 + warp * 3) : 1 - std::pow(1 - ph, 1 - warp * 3); } const float q = lim(ph, 0.f, 1.f) * TL; const int i0 = std::min(TL - 1, std::max(0, (int)q)); const float u = q - i0; const float a = w0[i0] + (w0[i0 + 1] - w0[i0]) * u, b = w1[i0] + (w1[i0 + 1] - w1[i0]) * u; return a + (b - a) * cu; };
      for (int i = 0; i < n; i++) {
        float y = lee(v.f1) * (A[3] > .01f ? .6f : 1.f); if (A[3] > .01f) y += lee(v.f2) * .6f; y += sub * sen(v.fs) * .6f;
        if (fold > .01f) y = sen(y * (1 + fold * 3) * .25f);
        s[i] = y + p[RUIDO] * v.r.b() * .3f;
        v.f1 += d1; if (v.f1 >= 1) v.f1 -= 1; v.f2 += d2; if (v.f2 >= 1) v.f2 -= 1; v.fs += d1 * .5f; if (v.fs >= 1) v.fs -= 1;
      }
    }
  }
}

// Procesa una capa entera en bL/bR (suma)
// ---------- el canto como instrumento ----------
// Tono: granos cortos y parejos afinados a la nota (el ave canta tu melodia). Nube: granos largos, dispersos, que recorren el canto.
// Rebanadas: cada tecla dispara un trino del canto, tal cual.
void cantoVoz(Motor& m, Capa& c, Voz& v, float f, float timbreMod, float* s, int n) {
  const float* p = c.p; const int lug = p[CLUGAR] > .01f ? std::clamp((int)std::lround(p[CLUGAR] * 8) - 1, 0, MUESTRAS - 1) : std::min(MUESTRAS - 1, c.ave);
  auto mm = std::atomic_load(&m.mu[lug]);
  if (!mm || mm->d.size() < 2048) return;
  const auto& d = mm->d; const float N = (float)d.size(), mix = p[CANTO], dt = m.dt; const int modo = std::min(2, (int)(p[CMODO] * 3));
  float buf[BLOQUE]; std::fill(buf, buf + n, 0.f);
  if (modo == 2) {  // rebanadas
    const int nc = (int)mm->cortes.size(); if (nc == 0) return; if (v.corte >= nc) v.corte = nc - 1; if (v.rpos < 0) { v.corte = ((v.nota - 36) % nc + nc) % nc; v.rpos = (float)mm->cortes[v.corte].first; }
    const auto cz = mm->cortes[v.corte]; const float fin = (float)cz.second, ini = (float)cz.first;
    const float paso = (p[CFIJO] > .5f ? 1.f : e2((p[FINO] - .5f) * 2 / 12.f)) * e2((std::lround(p[OCTAVA] * 4) - 2)) ;  // libre: suena a su tono; afinado: tono original con octava y afinar
    const float largo = .1f + p[CTAM] * .9f, finU = ini + (fin - ini) * largo;
    for (int i = 0; i < n; i++) { float x = 0; if (v.rpos >= 0 && v.rpos < finU - 1) { const int i0 = (int)v.rpos; const float t = v.rpos - i0; x = d[i0] + (d[i0 + 1] - d[i0]) * t;
        const float resta = finU - v.rpos; if (resta < 256) x *= resta / 256.f; v.rpos += paso; if (v.rpos >= finU - 1 && p[CLAZO] > .5f) v.rpos = ini; }
      buf[i] = x * 1.6f; }
  } else if (modo == 0) {  // tono: un pedazo de canto de 1 a 12 periodos se repite afinado a la nota (dos cabezas con ventana, sin chasquidos)
    const int k = 1 + (int)std::lround(p[CTAM] * 3); /* 1 periodo = afinado puro; mas periodos = mas textura del ave */ const float rec = (p[CREC] - .5f) * 2;
    v.recorre += rec * std::fabs(rec) * n * dt * .08f; v.recorre -= std::floor(v.recorre);
    float posN = p[CINI] + timbreMod * .35f + v.recorre; posN -= std::floor(posN); const float pos = std::min(N - 4096, mm->posVoz(posN));
    const float f0 = std::max(150.f, mm->raiz(pos)), Lc = k * m.sr / f0;          // largo del ciclo en muestras del canto
    const float fl = p[CFIJO] > .5f ? f * f0 / 261.63f : f;                         // afinado: el canto suena en tu nota; libre: Do4 = su tono
    const float inc = std::min(.45f, (fl / k) * dt); const float jit = p[CDISP] * p[CDISP] * .3f;
    if (v.tA < 0) { v.tA = pos; v.tB = pos; }
    for (int i = 0; i < n; i++) {
      if (!(v.tf >= 0 && v.tf < 1)) v.tf = 0; float ph = v.tf, ph2 = ph + .5f; if (ph2 >= 1) ph2 -= 1;
      auto lee = [&](float base, float q) { const float x = base + q * Lc; const int i0 = (int)x; if (i0 < 0 || i0 + 1 >= (int)N) return 0.f; const float t = x - i0; return d[i0] + (d[i0 + 1] - d[i0]) * t; };
      const float wA = tVen[(int)(ph * VEN)], wB = tVen[(int)(ph2 * VEN)];
      buf[i] = (lee(v.tA, ph) * wA + lee(v.tB - .5f * Lc, ph2) * wB) * 1.6f; /* la cabeza B lee el mismo punto del ciclo que la A: las ventanas suman 1 */
      v.tf += inc; if (v.tf >= 1) { v.tf -= std::floor(v.tf); v.tA = lim(pos + v.r.b() * jit * Lc * 4, 0.f, N - Lc - 2); }   // cada cabeza toma la posicion nueva al dar la vuelta
      if (ph < .5f && ph2 + inc >= 1) v.tB = lim(pos + v.r.b() * jit * Lc * 4, Lc, N - Lc - 2);
    }
  } else {          // nube: granos
    const bool tono = false;
    const float tam = tono ? (.02f + p[CTAM] * .16f) : (.04f + p[CTAM] * p[CTAM] * .9f);       // segundos por grano
    const float dur = tam * m.sr, dens = tono ? 3.2f / tam : (2.f + p[CDENS] * p[CDENS] * 60.f);  // granos por segundo
    const float disp = p[CDISP], rec = (p[CREC] - .5f) * 2;                                         // recorrido: -1 atras, 0 quieto, 1 adelante
    v.recorre += rec * std::fabs(rec) * n * dt * .25f; if (v.recorre > 1) v.recorre -= 1; if (v.recorre < 0) v.recorre += 1;
    float posN = p[CINI] + timbreMod * .35f + v.recorre; posN -= std::floor(posN); const float pos = std::min(N - dur - 2, mm->posVoz(posN));
    const float gGr = (tono ? 1.1f : 1.4f) / std::sqrt(std::max(1.f, dens * tam));
    for (int i = 0; i < n; i++) {
      v.sigGrano -= dt * dens;
      if (v.sigGrano <= 0) { v.sigGrano += 1 + (tono ? 0 : v.r.b() * disp * .8f);
        for (auto& g : v.granos) if (!g.v) { g.v = true; g.t = 0; g.dur = dur * (tono ? 1.f : .7f + .6f * v.r.f());
          g.p = lim(pos + v.r.b() * disp * (tono ? .01f : .2f) * N, 0.f, N - 2);
          const float raiz = std::max(150.f, mm->raiz(g.p));
          float paso = p[CFIJO] > .5f ? std::min(8.f, f / 261.63f) : lim(f / raiz, 1.f / 64, 4.f);   // afinado: el tono del ave cae justo en tu nota
          if (!tono) paso *= e2(v.r.b() * disp * disp * 12.f / 12.f);
          g.paso = paso; g.pan = v.r.b() * disp; break; } }
      float x = 0;
      for (auto& g : v.granos) if (g.v) { const int i0 = (int)g.p; const float t = g.p - i0; const float smp = (i0 >= 0 && i0 + 1 < (int)N) ? d[i0] + (d[i0 + 1] - d[i0]) * t : 0;
        x += smp * tVen[std::min(VEN, (int)(g.t / g.dur * VEN))]; g.p += g.paso; g.t += 1; if (g.t >= g.dur || g.p >= N - 2) g.v = false; }
      buf[i] = x * gGr * 2.f; }
  }
  for (int i = 0; i < n; i++) s[i] = s[i] * (1 - mix) + buf[i] * mix;
}

void procesaCapa(Motor& m, int k, int n) {
  Capa& c = m.c[k]; float* p = c.p; float* oL = c.bufL, *oR = c.bufR; std::memset(oL, 0, n * 4); std::memset(oR, 0, n * 4);
  // LFO de la capa
  const float lv = .05f * std::pow(400.f, p[LVEL]); c.lfo += lv * n * m.dt; bool vuelta = false; if (c.lfo >= 1) { c.lfo -= (int)c.lfo; vuelta = true; }
  if (vuelta) c.lfoSH = c.r.b();
  float lfo; switch (m.opc(k, LFORMA, 5)) { case 0: lfo = sen(c.lfo); break; case 1: lfo = 1 - 4 * std::fabs(c.lfo - .5f); break; case 2: lfo = 2 * c.lfo - 1; break; case 3: lfo = c.lfo < .5f ? 1.f : -1.f; break; default: lfo = c.lfoSH; }
  c.lfoV += (lfo - c.lfoV) * .5f; lfo = c.lfoV;
  const float vib = (p[LTONO] * p[LTONO] * 12 + m.wheel * .5f) * lfo, lfF = p[LFILTRO] * 4 * lfo, lfT = (p[LTIMBRE] + m.wheel * .3f) * lfo;
  const float bendSt = m.bend * std::max(1.f, std::round(p[BEND] * 12));
  const float vxT = (m.vx - .5f) * 1.2f, vyO = (m.vy - .5f) * 6;
  const int ftipo = m.opc(k, FTIPO, 4); const float reso = p[RESO], calor = 1 + p[CALOR] * p[CALOR] * 7, glide = p[GLIDE] * p[GLIDE] * 2;
  float s[BLOQUE];
  for (auto& v : c.v) if (v.activa) {
    v.edad += n * m.dt;
    if (glide > 0) v.tono += (v.meta - v.tono) * std::min(1.f, n * m.dt / (glide * .35f + 1e-4f)); else v.tono = v.meta;
    const float f = hz(v.tono + vib + bendSt);
    // envolventes (por bloque para la modulacion; por muestra para el volumen)
    float envF = v.fil.v; for (int i = 0; i < n; i++) envF = v.fil.paso();
    if (p[CANTO] < .999f) fuente(m, c, v, std::min(f, m.sr * .45f), lfT + vxT, envF, s, n); else std::fill(s, s + n, 0.f);  // solo canto: los osciladores no gastan
    // el canto del ave (lugar 1 Quetzal, 2 Colibri, 3 Clarin, 4 Tecolote) en una de tres formas, mezclado con los osciladores
    if (p[CANTO] > .002f) cantoVoz(m, c, v, f, lfT + vxT, s, n);
    // filtro
    const float corte = 20 * std::pow(1000.f, p[CORTE]);
    float oct = (p[FENV] - .5f) * 12 * envF + (v.tono - 60) / 12 * p[FTECLA] + lfF + vyO + (p[VEL] * (v.fuerza - .7f) * 2);
    const float fc = lim(corte * e2(oct), 20.f, m.sr * .45f); const float g = std::tan(PI * fc / m.sr);
    if (ftipo == 0) {  // escalera de 24 dB con saturacion
      const float G = g / (1 + g), G2 = G * G, G4 = G2 * G2, kk = reso * 4.1f, comp = 1 + kk * .45f;
      for (int i = 0; i < n; i++) {
        // estimacion lineal y luego saturacion en la entrada
        const float S = G * G * G * (v.z[0] / (1 + g)) + G * G * (v.z[1] / (1 + g)) + G * (v.z[2] / (1 + g)) + v.z[3] / (1 + g);
        const float y4 = (G4 * s[i] * calor + S) / (1 + kk * G4);
        float u = tanhR(s[i] * calor - kk * y4) + DN;  // DN evita numeros denormales (lentos en el navegador)
        for (int st = 0; st < 4; st++) { const float vv = (u - v.z[st]) * G; const float y = vv + v.z[st]; v.z[st] = y + vv; u = y; }
        s[i] = u * comp / std::sqrt(calor);
      }
    } else {  // variable de estado de 12 dB
      const float kq = 2 - 1.96f * reso, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2;
      for (int i = 0; i < n; i++) {
        const float x = tanhR(s[i] * calor) / std::sqrt(calor) * 1.2f + DN;
        const float v3 = x - v.ic2, v1 = a1 * v.ic1 + a2 * v3, v2 = v.ic2 + a2 * v.ic1 + a3 * v3; v.ic1 = 2 * v1 - v.ic1; v.ic2 = 2 * v2 - v.ic2;
        s[i] = ftipo == 1 ? v2 : (ftipo == 2 ? v1 * kq : x - kq * v1 - v2);
      }
    }
    // volumen
    const float velG = 1 - p[VEL] + p[VEL] * v.fuerza; const float gan = v.gan * velG * .5f;
    const float pl = std::cos((v.pan + 1) * PI * .25f), pr = std::sin((v.pan + 1) * PI * .25f);
    for (int i = 0; i < n; i++) { const float a = v.amp.paso() * gan; const float y = s[i] * a; oL[i] += y * pl; oR[i] += y * pr; }
    if (v.amp.etapa == 0) v.activa = false;
  }
  // paneo de la capa
  const float pan = (p[PANEO] - .5f) * 2, gl = std::min(1.f, 1 - pan), gr = std::min(1.f, 1 + pan), vol = p[VOL] * p[VOL] * 1.6f * (k ? m.mz[MVOLB] : m.mz[MVOLA]) * 1.25f;
  float pico = 0;
  for (int i = 0; i < n; i++) { oL[i] *= gl * vol; oR[i] *= gr * vol; pico = std::max(pico, std::fabs(oL[i]) + std::fabs(oR[i])); }
  if (pico > 1e-5f) c.silencio = 0; else c.silencio += n * m.dt;
  if (c.silencio > 6) return;  // sin sonido ni colas: no gastar en efectos
  // distorsion
  const int dt_ = m.opc(k, DTIPO, 4); const float dc = p[DCANT];
  if (dc > .001f) {
    const float g = 1 + dc * dc * 30, comp = 1 / (1 + dc * 2.2f);
    for (int i = 0; i < n; i++) for (int ch = 0; ch < 2; ch++) {
      float& x = ch ? oR[i] : oL[i]; float y;
      switch (dt_) {
        case 0: y = tanhR(x * g) * (1 / tanhR(std::min(g, 3.f))) * .9f; break;
        case 1: { const float z = x * g; y = lim(z, -1.f, 1.f); y = y - y * y * y * .15f; } break;
        case 2: y = sen(x * g * .25f) * .9f; break;
        default: { const float bits = e2(14 - dc * 11.5f); const float hold = 1 + dc * dc * 24;
          if (ch == 0) { if (++c.dCont >= hold) { c.dCont = 0; c.dHold = std::round(oL[i] * bits) / bits; c.dlast = std::round(oR[i] * bits) / bits; } }
          y = ch ? c.dlast : c.dHold; } break;
      }
      x = mezcla(x, y * (dt_ == 3 ? 1.f : comp * 1.6f), std::min(1.f, dc * 3));
    }
  }
  // coro
  if (p[CORO] > .001f) {
    const float mx = p[CORO];
    for (int i = 0; i < n; i++) {
      c.coroF += .27f * m.dt; if (c.coroF > 1) c.coroF -= 1;
      c.coroL[c.coroW] = oL[i]; c.coroR[c.coroW] = oR[i];
      auto lee = [&](std::vector<float>& b, float ms) { float q = c.coroW - ms * m.sr * .001f; while (q < 0) q += 2048; const int i0 = (int)q; const float t = q - i0; return b[i0 & 2047] + (b[(i0 + 1) & 2047] - b[i0 & 2047]) * t; };
      const float a = lee(c.coroL, 9 + 5 * sen(c.coroF)), b = lee(c.coroR, 9 + 5 * sen(c.coroF + .33f)), a2 = lee(c.coroR, 13 + 6 * sen(c.coroF + .66f));
      oL[i] = oL[i] * (1 - mx * .4f) + (a + a2 * .5f) * mx * .6f; oR[i] = oR[i] * (1 - mx * .4f) + (b + a2 * .5f) * mx * .6f;
      c.coroW = (c.coroW + 1) & 2047;
    }
  }
  // eco estereo
  if (p[EMEZCLA] > .001f) {
    const float meta = .02f * std::pow(75.f, p[ETIEMPO]), fb = p[ERETRO] * .92f, mx = p[EMEZCLA], br = .05f + p[EBRILLO] * .9f; const int L = (int)c.ecoL.size();
    for (int i = 0; i < n; i++) {
      c.ecoT += (meta - c.ecoT) * .0005f; float q = c.ecoW - c.ecoT * m.sr; while (q < 0) q += L; if (!(q >= 0)) q = 0; const int i0 = ((int)q) % L; /* el redondeo puede dar q == L */ const float t = q - i0; const int i1 = (i0 + 1) % L;
      const float yl = c.ecoL[i0] + (c.ecoL[i1] - c.ecoL[i0]) * t, yr = c.ecoR[i0] + (c.ecoR[i1] - c.ecoR[i0]) * t;
      c.ecoLp += (yr - c.ecoLp) * br; c.ecoLpR += (yl - c.ecoLpR) * br;
      c.ecoL[c.ecoW] = tanhR(oL[i] * .7f + oR[i] * .3f + c.ecoLp * fb) + DN; c.ecoR[c.ecoW] = tanhR(c.ecoLpR * fb) + DN;
      oL[i] += yl * mx; oR[i] += yr * mx; c.ecoW = (c.ecoW + 1) % L;
    }
  }
}

} // namespace

Motor* crea(float sr, uint32_t semilla) { inicia(); return new Motor(sr, semilla); }
void destruye(Motor* m) { delete m; }
void ponAve(Motor* m, int k, int a) { if (k < 0 || k >= CAPAS) return; a = std::clamp(a, 0, AVES - 1); if (!GUACAMAYA_ACTIVA && a == GUACAMAYA) a = QUETZAL; if (m->c[k].ave != a) { for (auto& v : m->c[k].v) v.amp.suelta(); m->c[k].ave = a; } }
int aveDe(Motor* m, int k) { return m->c[std::clamp(k, 0, CAPAS - 1)].ave; }
void ponParam(Motor* m, int k, int i, float v) { if (k >= 0 && k < CAPAS && i >= 0 && i < NP) m->c[k].p[i] = lim(v, 0.f, 1.f); }
float param(Motor* m, int k, int i) { return (k >= 0 && k < CAPAS && i >= 0 && i < NP) ? m->c[k].p[i] : 0.f; }
void ponMezcla(Motor* m, int i, float v) { if (i >= 0 && i < NM) m->mz[i] = lim(v, 0.f, 1.f); }
static void suena(Motor* m, int nota, float fz) {
  fz = lim(fz, 0.f, 1.f); const int modo = std::min(2, (int)(m->mz[MMODO] * 3)); const bool a = m->mz[MCAPAA] > .5f, b = m->mz[MCAPAB] > .5f;
  const int tec = (int)std::lround(lim(m->mz[MTECLADO], 0.f, 1.f) * 2);  // 0 las dos, 1 solo A, 2 solo B
  if (tec == 1) { if (a) notaCapa(*m, 0, nota, fz, 1); return; }
  if (tec == 2) { if (b) notaCapa(*m, 1, nota, fz, 1); return; }
  if (!a && !b) return;
  if (!b) { notaCapa(*m, 0, nota, fz, 1); return; }
  if (!a) { notaCapa(*m, 1, nota, fz, 1); return; }
  if (modo == 0) { notaCapa(*m, 0, nota, fz, 1); notaCapa(*m, 1, nota, fz, 1); }
  else if (modo == 1) { const int punto = 36 + (int)std::lround(m->mz[MPUNTO] * 48); notaCapa(*m, nota < punto ? 0 : 1, nota, fz, 1); }
  else { const float t = lim((fz - .45f) / .3f, 0.f, 1.f); const float wb = t * t * (3 - 2 * t), wa = 1 - wb; if (wa > .03f) notaCapa(*m, 0, nota, fz, wa); if (wb > .03f) notaCapa(*m, 1, nota, fz, wb); }
}
static void calla(Motor* m, int nota) {
  for (int k = 0; k < CAPAS; k++) { Capa& c = m->c[k]; const int modo = m->opc(k, MODO, 3);
    for (auto& v : c.v) if (v.activa && v.gate && v.nota == nota) { if (modo > 0 && &v != &c.v[0]) continue; v.gate = false; v.amp.suelta(); v.fil.suelta(); } }
}

// ---------- arpegiador ----------
static bool arpOn(Motor* m) { return m->mz[MARP] > .5f; }
// Escala: cada tecla cae en la nota de la escala mas cercana (hacia abajo), para no desafinar nunca en vivo
static const int ESC[8][12] = {{0,1,2,3,4,5,6,7,8,9,10,11},{0,2,4,5,7,9,11,-1},{0,2,3,5,7,8,10,-1},{0,2,4,7,9,-1},{0,3,5,7,10,-1},{0,2,3,5,7,9,10,-1},{0,1,3,5,7,8,10,-1},{0,2,3,7,8,-1}};
int enEscala(const Motor* m, int nota) { const int e = std::clamp((int)std::lround(m->mz[MESCALA] * 7), 0, 7); if (e == 0) return nota;
  const int t = std::clamp((int)std::lround(m->mz[MTONICA] * 11), 0, 11); const int r = ((nota - t) % 12 + 12) % 12; int mejor = 0;
  for (int i = 0; i < 12 && ESC[e][i] >= 0; i++) { if (ESC[e][i] <= r) mejor = ESC[e][i]; if (i > 0 && ESC[e][i] == 0) break; } return std::clamp(nota - r + mejor, 0, 127); }
void notaOn(Motor* m, int nota, float fz) {
  { const int n0 = std::clamp(nota, 0, 127); const bool reb = m->c[0].p[CANTO] > .5f && std::min(2, (int)(m->c[0].p[CMODO] * 3)) == 2; m->apretada[n0] = reb ? n0 : enEscala(m, n0); nota = m->apretada[n0]; }
  { const int cv = (int)std::lround(m->mz[MCURVA] * 3); fz = lim(fz, 0.f, 1.f); fz = cv == 0 ? .8f : cv == 1 ? std::pow(fz, .55f) : cv == 3 ? std::pow(fz, 1.7f) : fz; }  // fija, suave, normal, dura
  if (!arpOn(m)) { suena(m, nota, fz); return; }
  if (m->mz[MARPHOLD] > .5f && m->apretadas == 0) m->arpN = 0;  // sostener: un acorde nuevo reemplaza al anterior
  m->apretadas++;
  for (int i = 0; i < m->arpN; i++) if (m->arpNotas[i] == nota) return;
  if (m->arpN < 32) { int i = m->arpN++; while (i > 0 && m->arpNotas[i - 1] > nota) { m->arpNotas[i] = m->arpNotas[i - 1]; m->arpFz[i] = m->arpFz[i - 1]; i--; } m->arpNotas[i] = nota; m->arpFz[i] = fz; }
  if (!m->arpCorre) { m->arpCorre = true; m->arpPaso = 0; m->arpDir = 1; m->arpSig = m->pulso; }
}
void notaOff(Motor* m, int nota) {
  { const int n0 = std::clamp(nota, 0, 127); nota = m->apretada[n0] > 0 ? m->apretada[n0] : n0; }
  if (!arpOn(m)) { calla(m, nota); return; }
  m->apretadas = std::max(0, m->apretadas - 1);
  if (m->mz[MARPHOLD] > .5f) return;
  for (int i = 0; i < m->arpN; i++) if (m->arpNotas[i] == nota) { for (int j = i; j < m->arpN - 1; j++) { m->arpNotas[j] = m->arpNotas[j + 1]; m->arpFz[j] = m->arpFz[j + 1]; } m->arpN--; break; }
}
static void arpAvanza(Motor* m, int n) {
  const double dp = n * m->dt * m->bpm / 60.0;
  if (m->pulsoExt >= 0) { m->pulso = m->pulsoExt; m->pulsoExt = -1; } else m->pulso += dp;
  if (!arpOn(m)) { if (m->arpSuena >= 0) { calla(m, m->arpSuena); m->arpSuena = -1; } m->arpCorre = false; m->arpN = 0; m->apretadas = 0; return; }
  if (m->arpSuena >= 0 && m->pulso >= m->arpFin) { calla(m, m->arpSuena); m->arpSuena = -1; }
  if (m->arpN == 0) { m->arpCorre = false; return; }
  static const double RITMO[6] = {1, .5, 1 / 3.0, .25, 1 / 6.0, .125};
  const double paso = RITMO[std::min(5, (int)(m->mz[MARPVEL] * 6))];
  if (m->pulso + 1e-9 < m->arpSig) return;
  // alinear al ritmo para que siga a Link y al reloj
  m->arpSig = (std::floor(m->pulso / paso + 1e-6) + 1) * paso;
  const int oct = 1 + std::min(2, (int)(m->mz[MARPOCT] * 3)), total = m->arpN * oct, modo = std::min(3, (int)(m->mz[MARPMODO] * 4));
  int idx;
  if (modo == 3) idx = (int)(m->r.f() * total);
  else { int k = m->arpPaso++; if (modo == 0) idx = k % total; else if (modo == 1) idx = total - 1 - k % total;
    else { const int ciclo = std::max(1, total * 2 - 2); const int q = k % ciclo; idx = q < total ? q : ciclo - q; } }
  idx = std::clamp(idx, 0, total - 1);
  const int nota = m->arpNotas[idx % m->arpN] + 12 * (idx / m->arpN); const float fz = m->arpFz[idx % m->arpN];
  if (m->arpSuena >= 0) calla(m, m->arpSuena);
  suena(m, nota, fz); m->arpSuena = nota; m->arpFin = m->pulso + paso * (.1 + .88 * m->mz[MARPGATE]);
}
// ---------- secuenciador ----------
static void callaCapa(Motor* m, int k, int nota) { Capa& c = m->c[k]; const int modo = m->opc(k, MODO, 3);
  for (auto& v : c.v) if (v.activa && v.gate && v.nota == nota) { if (modo > 0 && &v != &c.v[0]) continue; v.gate = false; v.amp.suelta(); v.fil.suelta(); } }
static void secAvanza(Motor* m) {
  if (m->extEdad < 100000) m->extEdad++;
  for (int k = 0; k < CAPAS; k++) if (m->secSuena[k] >= 0 && m->pulso >= m->secFin[k]) { callaCapa(m, k, m->secSuena[k]); m->secSuena[k] = -1; }
  if (m->mz[MSEC] <= .5f) { if (m->secAntes) { for (int k = 0; k < CAPAS; k++) if (m->secSuena[k] >= 0) { callaCapa(m, k, m->secSuena[k]); m->secSuena[k] = -1; } m->secAntes = false; m->secPos = -1; } return; }
  if (!m->secAntes) {  // arranca: con Link o reloj MIDI se alinea al compas; si no, empieza en el dieciseisavo que viene
    m->secAntes = true; m->secUlt = -1; m->secInicio = m->extEdad < 200 ? std::floor(m->pulso / 4 + 1e-6) * 4 : std::floor(m->pulso * 4 + 1e-6) / 4; }
  const double rel = (m->pulso - m->secInicio) * 4; if (rel < 0) return;
  long idx = (long)std::floor(rel + 1e-9); const double fr = rel - idx, sw = m->mz[MSWING] * .5;
  if ((idx & 1) && fr < sw) idx--;  // columpio: los pasos pares (2, 4, 6...) llegan un poco tarde
  if (idx <= m->secUlt) return;
  m->secUlt = idx; const int p = (int)(idx % PASOS); m->secPos = p;
  for (int k = 0; k < CAPAS; k++) { if ((k == 1 && m->mz[MCAPAB] <= .5f) || (k == 0 && m->mz[MCAPAA] <= .5f)) continue; const auto& s = m->sec[k][p];
    if (s.nota < 0 || (s.prob < .999f && m->r.f() > s.prob)) continue;
    if (m->secSuena[k] >= 0) callaCapa(m, k, m->secSuena[k]);
    notaCapa(*m, k, s.nota, lim(s.fz, .05f, 1.f), 1); m->secSuena[k] = s.nota; m->secFin[k] = m->pulso + .25 * (.08 + s.largo * 1.9); }
}
void secPaso(Motor* m, int k, int paso, int nota, float fz, float largo, float prob) {
  if (k < 0 || k >= CAPAS || paso < 0 || paso >= PASOS) return; auto& s = m->sec[k][paso];
  s.nota = nota < 0 ? -1 : std::clamp(nota, 0, 127); s.fz = lim(fz, 0.f, 1.f); s.largo = lim(largo, 0.f, 1.f); s.prob = lim(prob, 0.f, 1.f); }
int secPos(Motor* m) { return m->secPos; }
void tempo(Motor* m, float bpm) { m->bpm = lim(bpm, 30.f, 300.f); }
void compas(Motor* m, double p) { m->pulsoExt = p; m->extEdad = 0; }
void todasOff(Motor* m) { m->arpN = 0; m->apretadas = 0; m->arpSuena = -1; for (auto& c : m->c) for (auto& v : c.v) { v.gate = false; v.amp.suelta(); v.fil.suelta(); } }
void rueda(Motor* m, float v) { m->wheel = lim(v, 0.f, 1.f); }
void doblar(Motor* m, float v) { m->bend = lim(v, -1.f, 1.f); }
void vuelo(Motor* m, float x, float y) { m->vx = lim(x, 0.f, 1.f); m->vy = lim(y, 0.f, 1.f); }
void cargaMuestra(Motor* m, int lugar, const float* d, int n, float sro) {
  if (lugar < 0 || lugar >= MUESTRAS) return; auto nu = std::make_shared<Muestra>();
  if (d && n > 0) { const double paso = sro / m->sr; const int largo = std::min(MAXLARGO, (int)(n / paso)); nu->d.resize(largo); float pico = 1e-6f;
    for (int i = 0; i < largo; i++) { const double q = i * paso; const int i0 = (int)q; const float t = (float)(q - i0); const float a = d[std::min(i0, n - 1)], b = d[std::min(i0 + 1, n - 1)]; nu->d[i] = a + (b - a) * t; pico = std::max(pico, std::fabs(nu->d[i])); }
    const float g = .9f / pico; for (auto& x : nu->d) x *= g; analiza(*nu, m->sr); }
  std::atomic_store(&m->mu[lugar], nu);
}
int cortes(Motor* m, int lugar, float* out, int max) { if (lugar < 0 || lugar >= MUESTRAS) return 0; auto mm = std::atomic_load(&m->mu[lugar]); if (!mm || mm->d.empty()) return 0;
  const float N = (float)mm->d.size(); int k = 0; for (auto& c : mm->cortes) { if (k >= max) break; out[2 * k] = c.first / N; out[2 * k + 1] = c.second / N; k++; } return k; }
int largoMuestra(Motor* m, int lugar) { if (lugar < 0 || lugar >= MUESTRAS) return 0; auto x = std::atomic_load(&m->mu[lugar]); return x ? (int)x->d.size() : 0; }

void procesa(Motor* m, float* L, float* R, int n) {
  n = std::min(n, BLOQUE); std::memset(L, 0, n * 4); std::memset(R, 0, n * 4);
  arpAvanza(m, n); secAvanza(m);
  float envL[BLOQUE] = {0}, envR[BLOQUE] = {0};
  const bool enc[CAPAS] = {m->mz[MCAPAA] > .5f, m->mz[MCAPAB] > .5f};
  for (int k = 0; k < CAPAS; k++) {
    if (!enc[k]) continue; Capa& c = m->c[k]; procesaCapa(*m, k, n); if (c.silencio > 6) continue;
    const float env = c.p[RENVIO]; for (int i = 0; i < n; i++) { L[i] += c.bufL[i]; R[i] += c.bufR[i]; envL[i] += c.bufL[i] * env; envR[i] += c.bufR[i] * env; }
  }
  // sala: 8 lineas con mezcla de Hadamard
  const float tam = .35f + m->mz[MSALA] * .65f, fb = .55f + m->mz[MSALA] * .42f, dmp = .15f + (1 - m->mz[MBRILLO]) * .6f;
  for (int i = 0; i < n; i++) {
    float y[8]; for (int j = 0; j < 8; j++) { const int L_ = (int)(m->slLen[j] * tam * 2); const int sz = (int)m->sl[j].size(); int q = m->slW - L_; while (q < 0) q += sz; y[j] = m->sl[j][q % sz]; m->slz[j] += (y[j] - m->slz[j]) * (1 - dmp); y[j] = m->slz[j]; }
    float h[8]; for (int j = 0; j < 8; j++) h[j] = y[j];
    for (int s = 1; s < 8; s <<= 1) for (int j = 0; j < 8; j++) if (!(j & s)) { const float a = h[j], c = h[j + s]; h[j] = a + c; h[j + s] = a - c; }
    const float inL = envL[i], inR = envR[i];
    for (int j = 0; j < 8; j++) { const int sz = (int)m->sl[j].size(); m->sl[j][m->slW % sz] = h[j] * .35355f * fb + ((j & 1) ? inR : inL) * .5f + DN; }
    m->slW++; if (m->slW > (1 << 30)) m->slW = 0;
    L[i] += (y[0] + y[2] + y[4] + y[6]) * .35f; R[i] += (y[1] + y[3] + y[5] + y[7]) * .35f;
  }
  // volumen general y limitador suave
  const float vol = m->mz[MVOL] * m->mz[MVOL] * 1.2f;
  for (int i = 0; i < n; i++) {
    float l = L[i] * vol, r = R[i] * vol; const float pk = std::max(std::fabs(l), std::fabs(r));
    const float meta = pk * m->limG > .95f ? .95f / pk : 1.f; m->limG += (meta - m->limG) * (meta < m->limG ? .5f : .0005f);
    l *= m->limG; r *= m->limG; L[i] = tanhR(l * 1.05f) * .96f; R[i] = tanhR(r * 1.05f) * .96f;
    if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { L[i] = R[i] = 0; }
    if ((i & 3) == 0) { m->scope[m->scopeW] = L[i]; m->scopeW = (m->scopeW + 1) & 127; }
  }
}
const float* osciloscopio(Motor* m) { return m->scope; }
int vocesActivas(Motor* m) { int n = 0; for (auto& c : m->c) for (auto& v : c.v) n += v.activa; return n; }

} // namespace ave
