package mx.naturalwaves.avedemilvoces;
import android.content.Context; import android.media.midi.*; import android.os.*; import android.util.Log; import java.util.*;
/** Teclados y controladores MIDI (cable OTG o Bluetooth ya enlazado). Se conectan y desconectan solos. */
final class Midi extends MidiManager.DeviceCallback {
  interface Aviso { void evento(int s, int a, int b); void aparatos(String nombres, String nuevo); }
  final MidiManager m; final Aviso aviso; final Map<Integer, MidiDevice> abiertos = new HashMap<>(); final Map<Integer, String> nombres = new LinkedHashMap<>(); final Set<Integer> presentes = new HashSet<>();
  final Handler h = new Handler(Looper.getMainLooper());
  Midi(Context c, Aviso a) { aviso = a; m = (MidiManager) c.getSystemService(Context.MIDI_SERVICE); if (m == null) return; m.registerDeviceCallback(this, h); for (MidiDeviceInfo i : m.getDevices()) onDeviceAdded(i); }
  @Override public void onDeviceAdded(MidiDeviceInfo i) { if (i.getOutputPortCount() == 0 || !presentes.add(i.getId())) return;
    m.openDevice(i, d -> { if (d == null) { presentes.remove(i.getId()); return; } if (!presentes.contains(i.getId())) { cierra(d); return; }
      for (int k = 0; k < i.getOutputPortCount(); k++) { MidiOutputPort p = d.openOutputPort(k); if (p != null) p.connect(new Oido()); }
      Bundle b = i.getProperties(); String n = b.getString(MidiDeviceInfo.PROPERTY_PRODUCT); if (n == null || n.isEmpty()) n = b.getString(MidiDeviceInfo.PROPERTY_NAME); if (n == null || n.isEmpty()) n = "Controlador MIDI";
      abiertos.put(i.getId(), d); nombres.put(i.getId(), n); Log.i("AveMilVoces", "midi conectado"); avisa(n); }, h); }
  @Override public void onDeviceRemoved(MidiDeviceInfo i) { presentes.remove(i.getId()); MidiDevice d = abiertos.remove(i.getId()); nombres.remove(i.getId()); if (d != null) { cierra(d); Motor.midi(0xb0, 64, 0); Motor.midi(0xb0, 123, 0); avisa(null); } }
  void avisa(String nuevo) { aviso.aparatos(String.join(", ", nombres.values()), nuevo); }
  static void cierra(MidiDevice d) { try { d.close(); } catch (Exception e) { Log.w("AveMilVoces", "midi", e); } }
  void fin() { if (m != null) m.unregisterDeviceCallback(this); for (MidiDevice d : abiertos.values()) cierra(d); abiertos.clear(); }
  /** Separa los mensajes: estado repetido, reloj intercalado y sysex incluidos. */
  final class Oido extends MidiReceiver { int est = 0, n = 0, d1 = 0;
    @Override public void onSend(byte[] x, int o, int c, long t) { for (int k = o; k < o + c; k++) { int v = x[k] & 255;
      if (v >= 0xf8) { if (v == 0xf8 || v == 0xfa || v == 0xfb || v == 0xfc) Motor.reloj(v, t); continue; } if (v >= 0x80) { est = v < 0xf0 ? v : 0; n = 0; continue; } if (est == 0) continue;
      int tipo = est & 0xf0; if (tipo == 0xc0 || tipo == 0xd0) continue; if (n == 0) { d1 = v; n = 1; continue; } n = 0; Motor.midi(est, d1, v); aviso.evento(est, d1, v); } } }
}
