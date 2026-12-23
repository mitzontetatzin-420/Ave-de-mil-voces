// Motor nativo de Ave de mil voces: audio de baja latencia (Oboe), Ableton Link y grabacion a WAV
#include <ableton/Link.hpp>
#include <ableton/link/HostTimeFilter.hpp>
#include <oboe/Oboe.h>
#include <android/log.h>
#include <jni.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "motor/ave.h"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "AveMilVoces", __VA_ARGS__)
namespace {
constexpr double SR = 48000;
struct Cmd { int op; float a[6]; };
template <class X, size_t N> struct Cola { X d[N]; std::atomic<size_t> w{0}, r{0};
  bool mete(const X& x) { const size_t i = w.load(std::memory_order_relaxed); if (i - r.load(std::memory_order_acquire) >= N) return false; d[i % N] = x; w.store(i + 1, std::memory_order_release); return true; }
  bool saca(X& x) { const size_t i = r.load(std::memory_order_relaxed); if (i == w.load(std::memory_order_acquire)) return false; x = d[i % N]; r.store(i + 1, std::memory_order_release); return true; } };
Cola<Cmd, 16384> cola; std::mutex puerta;  // pantalla y MIDI mandan ordenes desde hilos distintos
bool manda(const Cmd& c) { std::lock_guard<std::mutex> g(puerta); return cola.mete(c); }
Cola<float, 96000 * 4> cinta;
inline void sinDenormales() {
#if defined(__aarch64__)
  uint64_t v; asm volatile("mrs %0, fpcr" : "=r"(v)); asm volatile("msr fpcr, %0" ::"r"(v | (1ull << 24)));
#elif defined(__arm__)
  uint32_t v; asm volatile("vmrs %0, fpscr" : "=r"(v)); asm volatile("vmsr fpscr, %0" ::"r"(v | (1u << 24)));
#elif defined(__x86_64__)
  __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
}
// El orden es el de OPS en app.src.html
enum { setAve_, setP_, setM_, on_, off_, alloff_, wheel_, bend_, fly_, bpm_, step_ };
// Reloj MIDI de fuera (24 pulsos por negra): se mide el tempo con los ultimos pulsos y se sigue el compas
struct RelojMidi { std::atomic<int64_t> ult{0}; std::atomic<long> tics{0}; std::atomic<float> bpm{0}; int64_t t[48] = {0}; int n = 0, w = 0; std::mutex mx; };
static RelojMidi rm;
static int64_t ahoraNs() { return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static bool relojVivo(int64_t ahora) { const int64_t u = rm.ult.load(); return u && ahora - u < 500000000LL && rm.bpm.load() > 0; }
struct Motor : oboe::AudioStreamDataCallback, oboe::AudioStreamErrorCallback {
  ave::Motor* m; ableton::Link link{120}; ableton::link::HostTimeFilter<ableton::Link::Clock> reloj; std::shared_ptr<oboe::AudioStream> st; std::mutex mx; bool quiero = false;
  double muestras = 0, lat = .02; int cuenta = 0, resto = 0; float L[ave::BLOQUE], R[ave::BLOQUE], restoL[128], restoR[128]; float bpmPropio = 120;
  int rafagas = 2; std::atomic<bool> graba{false}; std::atomic<float> carga{0}; std::atomic<bool> perdio{false}; std::thread escribe; std::atomic<bool> cierra{false}; std::atomic<long> cuadros{0};
  Motor() { m = ave::crea((float)SR, (uint32_t)(std::chrono::steady_clock::now().time_since_epoch().count() & 0xffffff)); }
  bool abre() {
    oboe::AudioStreamBuilder b; b.setDirection(oboe::Direction::Output)->setPerformanceMode(oboe::PerformanceMode::LowLatency)->setSharingMode(oboe::SharingMode::Exclusive)->setFormat(oboe::AudioFormat::Float)
      ->setChannelCount(2)->setSampleRate((int)SR)->setSampleRateConversionQuality(oboe::SampleRateConversionQuality::Medium)->setUsage(oboe::Usage::Media)->setContentType(oboe::ContentType::Music)->setDataCallback(this)->setErrorCallback(this);
    if (b.openStream(st) != oboe::Result::OK) { LOGI("no abrio el audio"); return false; }
    st->setBufferSizeInFrames(st->getFramesPerBurst() * rafagas); reloj.reset(); muestras = 0; const auto r = st->requestStart();
    LOGI("audio %s, rafaga %d, sr %d", oboe::convertToText(r), st->getFramesPerBurst(), st->getSampleRate()); return r == oboe::Result::OK; }
  bool arranca() { std::lock_guard<std::mutex> g(mx); quiero = true; if (st && st->getState() != oboe::StreamState::Closed && st->getState() != oboe::StreamState::Disconnected) return true; return abre(); }
  void latencia(int r) { std::lock_guard<std::mutex> g(mx); rafagas = std::clamp(r, 1, 8); if (st) st->setBufferSizeInFrames(st->getFramesPerBurst() * rafagas); }
  void para() { std::lock_guard<std::mutex> g(mx); quiero = false; if (st) { st->stop(); st->close(); st.reset(); } ave::todasOff(m); }
  void onErrorAfterClose(oboe::AudioStream*, oboe::Result) override { std::lock_guard<std::mutex> g(mx); if (quiero) { st.reset(); abre(); } }
  void orden(const Cmd& c) { const float* a = c.a; const int i = (int)a[0];
    switch (c.op) { case setAve_: ave::ponAve(m, i, (int)a[1]); break; case setP_: ave::ponParam(m, i, (int)a[1], a[2]); break; case setM_: ave::ponMezcla(m, i, a[1]); break;
      case on_: ave::notaOn(m, i, a[1]); break; case off_: ave::notaOff(m, i); break; case alloff_: ave::todasOff(m); break; case wheel_: ave::rueda(m, a[0]); break;
      case bend_: ave::doblar(m, a[0]); break; case fly_: ave::vuelo(m, a[0], a[1]); break; case bpm_: bpmPropio = a[0]; if (link.isEnabled()) { auto s = link.captureAudioSessionState(); s.setTempo(a[0], link.clock().micros()); link.commitAudioSessionState(s); } ave::tempo(m, a[0]); break;
      case step_: ave::secPaso(m, i, (int)a[1], (int)a[2], a[3], a[4], a[5]); break; } }
  void bloque(std::chrono::microseconds t) {
    if (link.isEnabled()) { auto s = link.captureAudioSessionState(); ave::tempo(m, (float)s.tempo()); ave::compas(m, s.beatAtTime(t, 4)); }
    else { const int64_t ya = ahoraNs(); if (relojVivo(ya)) { const float b = rm.bpm.load(); ave::tempo(m, b); const double desde = (ya - rm.ult.load()) / 1e9 * b / 60.0; ave::compas(m, std::max(0L, rm.tics.load() - 1) / 24.0 + std::min(1 / 24.0, desde)); } }
    ave::procesa(m, L, R, 128); }
  oboe::DataCallbackResult onAudioReady(oboe::AudioStream* s, void* p, int32_t n) override {
    sinDenormales(); const auto t0 = std::chrono::steady_clock::now(); Cmd c; while (cola.saca(c)) orden(c);
    if (cuenta++ % 64 == 0) { if (const auto l = s->calculateLatencyMillis()) lat += (std::clamp(l.value(), 0., 400.) / 1000 - lat) * (cuenta < 200 ? .5 : .05); }
    auto ahora = reloj.sampleTimeToHostTime(muestras) + std::chrono::microseconds((long long)(lat * 1e6)); muestras += n;
    float* o = (float*)p; int h = 0;
    while (h < n) { if (!resto) { bloque(ahora + std::chrono::microseconds((long long)(h / SR * 1e6))); std::memcpy(restoL, L, sizeof restoL); std::memcpy(restoR, R, sizeof restoR); resto = 128; }
      const int k = std::min(resto, n - h), d = 128 - resto; for (int i = 0; i < k; i++) { o[(h + i) * 2] = restoL[d + i]; o[(h + i) * 2 + 1] = restoR[d + i]; } h += k; resto -= k; }
    if (graba) { for (int i = 0; i < n * 2; i++) if (!cinta.mete(o[i])) { perdio = true; break; } }
    const float u = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() / (float)(n / SR); carga = carga + (u - carga) * .05f;
    return oboe::DataCallbackResult::Continue; }
  bool grabaInicia(const char* ruta) {
    if (graba || escribe.joinable()) return false; FILE* f = fopen(ruta, "wb"); if (!f) return false; float x; while (cinta.saca(x)) {} cierra = false; perdio = false; cuadros = 0; char cab[44] = {0}; fwrite(cab, 1, 44, f); graba = true;
    escribe = std::thread([this, f] { std::vector<int16_t> b; long tot = 0;
      for (;;) { const bool fin = cierra; float y; b.clear(); while (b.size() < 19200 && cinta.saca(y)) b.push_back((int16_t)std::lround(std::clamp(y, -1.f, 1.f) * 32767));
        if (!b.empty()) { tot += (long)fwrite(b.data(), 2, b.size(), f); cuadros = tot / 2; } else if (fin) break; else std::this_thread::sleep_for(std::chrono::milliseconds(20)); }
      const uint32_t dt = (uint32_t)tot * 2, rf = 36 + dt, fm = 16, sr = (uint32_t)SR, by = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bi = 16; rewind(f);
      fwrite("RIFF", 1, 4, f); fwrite(&rf, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fm, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&by, 4, 1, f); fwrite(&al, 2, 1, f); fwrite(&bi, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&dt, 4, 1, f); fclose(f); });
    return true; }
  long grabaTermina() { if (!escribe.joinable()) return 0; graba = false; std::this_thread::sleep_for(std::chrono::milliseconds(30)); cierra = true; escribe.join(); return cuadros; }
  std::string estado() { char b[32]; std::string s; s.reserve(1200); snprintf(b, 32, "%.3f,%d,%d,%d,%.1f,%d", carga.load(), ave::vocesActivas(m), link.isEnabled() ? 1 : 0, (int)link.numPeers(), relojVivo(ahoraNs()) ? rm.bpm.load() : 0.f, ave::secPos(m)); s += b;
    const float* v = ave::osciloscopio(m); for (int i = 0; i < 128; i++) { snprintf(b, 32, ",%.3f", v[i]); s += b; } return s; }
};
Motor& M() { static Motor* m = new Motor; return *m; }
std::string S_(JNIEnv* e, jstring s) { const char* c = e->GetStringUTFChars(s, nullptr); std::string r(c); e->ReleaseStringUTFChars(s, c); return r; }
}
#define J(R, n) extern "C" JNIEXPORT R JNICALL Java_mx_naturalwaves_avedemilvoces_Motor_##n
J(jboolean, arranca)(JNIEnv*, jclass) { return M().arranca(); }
J(void, para)(JNIEnv*, jclass) { M().para(); }
J(void, envia)(JNIEnv* e, jclass, jstring s) { const std::string t = S_(e, s); const char* p = t.c_str();
  while (*p) { char* q; Cmd c{(int)strtol(p, &q, 10), {0, 0, 0, 0, 0, 0}}; if (q == p) break; p = q; for (int i = 0; i < 6 && *p == ','; i++) { c.a[i] = strtof(p + 1, &q); p = q; }
    for (int k = 0; k < 200 && !manda(c); k++) std::this_thread::sleep_for(std::chrono::milliseconds(1)); if (*p == ';') p++; else break; } }
// MIDI de fuera: llega directo al motor, sin pasar por la pantalla
static std::mutex mm; static bool pedal = false, espera[128]; static std::atomic<int> canalIn{0}, canalPads{0};  // 0 = todos / ninguno
J(void, midi)(JNIEnv*, jclass, jint s, jint a, jint b) { std::lock_guard<std::mutex> g(mm); const int t = s & 0xf0, n = a & 127, ch = s & 15;
  if (canalPads > 0 && ch == canalPads - 1) return;   // los pads son botones: la pantalla decide que hacen
  if (canalIn > 0 && ch != canalIn - 1) return;
  if (t == 0x90 && b > 0) { espera[n] = false; manda({on_, {(float)n, b / 127.f}}); }
  else if (t == 0x80 || t == 0x90) { if (pedal) espera[n] = true; else manda({off_, {(float)n}}); }
  else if (t == 0xe0) manda({bend_, {std::clamp(((b << 7 | a) - 8192) / 8191.f, -1.f, 1.f)}});
  else if (t == 0xb0 && a == 1) manda({wheel_, {b / 127.f}});
  else if (t == 0xb0 && a == 64) { pedal = b >= 64; if (!pedal) for (int i = 0; i < 128; i++) if (espera[i]) { espera[i] = false; manda({off_, {(float)i}}); } }
  else if (t == 0xb0 && (a == 120 || a == 123)) { for (bool& x : espera) x = false; manda({alloff_, {}}); } }
J(void, reloj)(JNIEnv*, jclass, jint tipo, jlong ns) { std::lock_guard<std::mutex> g(rm.mx);
  if (tipo == 0xfa) { rm.tics = 0; rm.n = 0; return; }  // Start: vuelve al primer tiempo
  if (tipo != 0xf8) return;                              // Continue y Stop: el compas sigue con los pulsos
  if (ns <= 0) ns = ahoraNs(); rm.t[rm.w] = ns; rm.w = (rm.w + 1) % 48; rm.n = std::min(48, rm.n + 1);
  if (rm.n >= 12) { const int64_t prim = rm.t[(rm.w - rm.n + 48) % 48]; const double d = (ns - prim) / 1e9; if (d > 0) { const float b = (float)((rm.n - 1) / 24.0 / d * 60); if (b > 20 && b < 320) rm.bpm = b; } }
  rm.tics++; rm.ult = ns; }
J(jstring, cortes)(JNIEnv* e, jclass, jint lugar) { float cz[64]; const int n = ave::cortes(M().m, lugar, cz, 32); std::string s; char b[40]; for (int i = 0; i < n; i++) { snprintf(b, 40, "%s%.5f,%.5f", i ? ";" : "", cz[2 * i], cz[2 * i + 1]); s += b; } return e->NewStringUTF(s.c_str()); }
J(void, ajustesMidi)(JNIEnv*, jclass, jint canal, jint pads) { canalIn = canal; canalPads = pads; }
J(void, latencia)(JNIEnv*, jclass, jint r) { M().latencia(r); }
J(jstring, estado)(JNIEnv* e, jclass) { return e->NewStringUTF(M().estado().c_str()); }
J(void, link)(JNIEnv*, jclass, jboolean b) { if (b) { auto s = M().link.captureAppSessionState(); s.setTempo(M().bpmPropio, M().link.clock().micros()); M().link.commitAppSessionState(s); } M().link.enable(b);
  if (!b) ave::compas(M().m, -1); LOGI("link %d", (int)b); }
J(jboolean, graba)(JNIEnv* e, jclass, jstring r) { return M().grabaInicia(S_(e, r).c_str()); }
J(jlong, termina)(JNIEnv*, jclass) { return M().grabaTermina(); }
J(void, muestra)(JNIEnv* e, jclass, jint lugar, jfloatArray d, jfloat sr) { const jsize n = e->GetArrayLength(d); jfloat* p = e->GetFloatArrayElements(d, nullptr); ave::cargaMuestra(M().m, lugar, p, n, sr); e->ReleaseFloatArrayElements(d, p, JNI_ABORT); }
