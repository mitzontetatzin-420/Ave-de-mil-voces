package mx.naturalwaves.avedemilvoces;
import android.Manifest; import android.app.Activity; import android.content.*; import android.content.pm.PackageManager; import android.net.Uri; import android.net.wifi.WifiManager; import android.os.*; import android.provider.MediaStore; import android.util.Base64; import android.util.Log; import android.view.*; import android.webkit.*;
import java.io.*; import java.nio.*; import java.text.SimpleDateFormat; import java.util.*;
public class MainActivity extends Activity {
  static final String CASA = "https://app.local/", TAG = "AveMilVoces"; WebView w; WifiManager.MulticastLock wifi; static boolean sonando = false; File toma; Midi midi; volatile String aparatos = "";
  PermissionRequest pidioMicro; ValueCallback<Uri[]> eligeArchivo; android.widget.FrameLayout marco; Uri ultima;
  @Override protected void onCreate(Bundle b) { super.onCreate(b); Log.i(TAG, "nace la pantalla, sonando=" + sonando);
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); setVolumeControlStream(android.media.AudioManager.STREAM_MUSIC);
    if (Build.VERSION.SDK_INT >= 28) getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
    w = new WebView(this); w.setBackgroundColor(0xff120C26); w.setOverScrollMode(View.OVER_SCROLL_NEVER); w.setHapticFeedbackEnabled(false); w.setLongClickable(false); w.setOnLongClickListener(v -> true);
    WebSettings s = w.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setDatabaseEnabled(true); s.setTextZoom(100); s.setAllowFileAccess(false); s.setAllowContentAccess(false); s.setMediaPlaybackRequiresUserGesture(false);
    w.addJavascriptInterface(new Puente(), "NW");
    w.setWebChromeClient(new WebChromeClient() {
      @Override public boolean onConsoleMessage(ConsoleMessage m) { Log.i(TAG, "pagina: " + m.message() + " @" + m.lineNumber()); return true; }
      // Microfono para grabar cantos
      @Override public void onPermissionRequest(PermissionRequest r) { runOnUiThread(() -> {
        if (!Arrays.asList(r.getResources()).contains(PermissionRequest.RESOURCE_AUDIO_CAPTURE)) { r.deny(); return; }
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) r.grant(new String[]{PermissionRequest.RESOURCE_AUDIO_CAPTURE});
        else { pidioMicro = r; requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, 7); } }); }
      // Cargar un audio del celular
      @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) { if (eligeArchivo != null) eligeArchivo.onReceiveValue(null); eligeArchivo = cb;
        Intent i = new Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("audio/*"); try { startActivityForResult(Intent.createChooser(i, "Elige un canto"), 8); } catch (Exception e) { eligeArchivo = null; return false; } return true; } });
    w.setWebViewClient(new WebViewClient() {
      @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) { String u = r.getUrl().toString(); if (!u.startsWith(CASA)) return new WebResourceResponse("text/plain", "utf-8", 403, "No", new HashMap<>(), new ByteArrayInputStream(new byte[0]));
        String f = r.getUrl().getPath().substring(1); if (f.isEmpty()) f = "index.html"; try { return new WebResourceResponse("text/html", "utf-8", getAssets().open(f)); } catch (IOException e) { return new WebResourceResponse("text/plain", "utf-8", 404, "No", new HashMap<>(), new ByteArrayInputStream(new byte[0])); } }
      @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }
      @Override public void onPageFinished(WebView v, String u) { ponBordes(); }
      @Override public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) { Log.w(TAG, "se cayo la pagina, fallo=" + d.didCrash()); if (!isFinishing()) recreate(); return true; } });
    // La pantalla ocupa todo, incluso junto a la camara; solo se le avisa a la pagina cuanto mide la muesca de cada lado
    w.setOnApplyWindowInsetsListener((v, i) -> { if (Build.VERSION.SDK_INT >= 28) { DisplayCutout c = i.getDisplayCutout(); float d = getResources().getDisplayMetrics().density;
        bordes = c == null ? "0,0,0,0" : (c.getSafeInsetLeft() / d) + "," + (c.getSafeInsetTop() / d) + "," + (c.getSafeInsetRight() / d) + "," + (c.getSafeInsetBottom() / d); ponBordes(); } return i; });
    marco = new android.widget.FrameLayout(this); marco.setBackgroundColor(0xff120C26); marco.addView(w); setContentView(marco); inmersivo();
    w.loadUrl(CASA); midi = new Midi(this, aviso);
    if (Build.VERSION.SDK_INT >= 33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, this::atras); }
  @Override public void onRequestPermissionsResult(int c, String[] p, int[] r) { if (c == 7 && pidioMicro != null) { if (r.length > 0 && r[0] == PackageManager.PERMISSION_GRANTED) pidioMicro.grant(new String[]{PermissionRequest.RESOURCE_AUDIO_CAPTURE}); else pidioMicro.deny(); pidioMicro = null; } }
  @Override protected void onActivityResult(int c, int r, Intent d) { if (c == 8 && eligeArchivo != null) { eligeArchivo.onReceiveValue(r == RESULT_OK && d != null && d.getData() != null ? new Uri[]{d.getData()} : null); eligeArchivo = null; } else super.onActivityResult(c, r, d); }
  final Midi.Aviso aviso = new Midi.Aviso() {
    public void evento(int s, int a, int b) { dile("window.midi&&midi(" + s + "," + a + "," + b + ")"); }
    public void aparatos(String n, String nuevo) { aparatos = n; dile("window.midiHay&&midiHay(" + org.json.JSONObject.quote(n) + "," + (nuevo == null ? "null" : org.json.JSONObject.quote(nuevo)) + ")"); } };
  String bordes = "0,0,0,0";
  void ponBordes() { if (w == null) return; String[] b = bordes.split(","); w.evaluateJavascript("(function(s){s.setProperty('--sa-l','" + b[0] + "px');s.setProperty('--sa-t','" + b[1] + "px');s.setProperty('--sa-r','" + b[2] + "px');s.setProperty('--sa-b','" + b[3] + "px')})(document.documentElement.style)", null); }
  void atras() { w.evaluateJavascript("window.atras&&atras()", r -> { if (!"true".equals(r)) moveTaskToBack(true); }); }
  @Override public void onBackPressed() { atras(); }
  // Pantalla completa sin barras: se pide al nacer, al volver y al recuperar el foco (no basta con el foco)
  void inmersivo() { if (w == null) return;
    if (Build.VERSION.SDK_INT >= 30) { getWindow().setDecorFitsSystemWindows(false); WindowInsetsController c = getWindow().getInsetsController();
      if (c != null) { c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars()); c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); } }
    else w.setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION); }
  @Override public void onWindowFocusChanged(boolean f) { super.onWindowFocusChanged(f); if (f) inmersivo(); }
  @Override protected void onResume() { super.onResume(); inmersivo(); }
  @Override protected void onStart() { super.onStart(); w.onResume(); if (sonando) new Thread(Motor::arranca).start(); }
  @Override protected void onStop() { super.onStop(); if (toma != null) guarda(); w.onPause(); if (sonando) Motor.para(); }
  @Override protected void onDestroy() { if (midi != null) midi.fin(); if (wifi != null && wifi.isHeld()) wifi.release(); w.destroy(); super.onDestroy(); }
  void dile(String js) { runOnUiThread(() -> w.evaluateJavascript(js, null)); }
  void guarda() { final File f = toma; toma = null; if (f == null) return; final long n = Motor.termina();
    new Thread(() -> { String nombre = "Ave de mil voces " + new SimpleDateFormat("yyyy-MM-dd HH.mm.ss", Locale.US).format(new Date()) + ".wav"; Uri u = null;
      try { if (n > 0) { if (Build.VERSION.SDK_INT >= 29) { ContentValues v = new ContentValues(); v.put(MediaStore.Audio.Media.DISPLAY_NAME, nombre); v.put(MediaStore.Audio.Media.MIME_TYPE, "audio/x-wav"); v.put(MediaStore.Audio.Media.RELATIVE_PATH, "Music/Natural Waves"); u = getContentResolver().insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, v);
          try (InputStream i = new FileInputStream(f); OutputStream o = getContentResolver().openOutputStream(u)) { copia(i, o); } }
        else { File d = new File(getExternalFilesDir(Environment.DIRECTORY_MUSIC), nombre); try (InputStream i = new FileInputStream(f); OutputStream o = new FileOutputStream(d)) { copia(i, o); } } } }
      catch (Exception e) { Log.e(TAG, "no guardo", e); dile("grabado(null)"); return; } finally { f.delete(); }
      ultima = u; dile("grabado(" + org.json.JSONObject.quote(n > 0 ? nombre : "") + "," + (u != null) + ")"); }).start(); }
  static void copia(InputStream i, OutputStream o) throws IOException { byte[] b = new byte[65536]; int n; while ((n = i.read(b)) > 0) o.write(b, 0, n); }
  class Puente {
    @JavascriptInterface public boolean arranca() { sonando = true; return Motor.arranca(); }
    @JavascriptInterface public void envia(String s) { Motor.envia(s); }
    @JavascriptInterface public String estado() { return Motor.estado(); }
    @JavascriptInterface public void link(boolean b) { if (wifi == null) { wifi = ((WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE)).createMulticastLock("link"); wifi.setReferenceCounted(false); } if (b) wifi.acquire(); else wifi.release(); Motor.link(b); }
    @JavascriptInterface public void graba(boolean b) { runOnUiThread(() -> { if (b) { File f = new File(getCacheDir(), "toma.wav"); if (Motor.graba(f.getPath())) toma = f; else dile("grabado(null)"); } else guarda(); }); }
    @JavascriptInterface public void comparte() { runOnUiThread(() -> { if (ultima == null) return; Intent i = new Intent(Intent.ACTION_SEND).setType("audio/x-wav").putExtra(Intent.EXTRA_STREAM, ultima).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); startActivity(Intent.createChooser(i, "Mandar grabación")); }); }
    @JavascriptInterface public String midiHay() { return aparatos; }
    // Un canto grabado o cargado: llega como numeros de 16 bits en base64
    @JavascriptInterface public void muestra(int lugar, String b64, float sr) { byte[] b = Base64.decode(b64, Base64.DEFAULT); ShortBuffer s = ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN).asShortBuffer(); float[] d = new float[s.remaining()]; for (int i = 0; i < d.length; i++) d[i] = s.get(i) / 32767f; Motor.muestra(lugar, d, sr); }
    @JavascriptInterface public void ajustesMidi(int canal, int pads) { Motor.ajustesMidi(canal, pads); }
    @JavascriptInterface public void latencia(int rafagas) { Motor.latencia(rafagas); }
    @JavascriptInterface public String cortes(int lugar) { return Motor.cortes(lugar); }
    @JavascriptInterface public String prueba() { return getIntent().hasExtra("prueba") ? "1" : ""; }
  }
}
