package mx.naturalwaves.avedemilvoces;
final class Motor {
  static { System.loadLibrary("motor"); }
  static native boolean arranca(); static native void para(); static native void envia(String s); static native String estado(); static native void link(boolean b);
  static native boolean graba(String ruta); static native long termina(); static native void midi(int s, int a, int b); static native void reloj(int tipo, long ns); static native void muestra(int lugar, float[] d, float sr); static native void ajustesMidi(int canal, int pads); static native void latencia(int rafagas); static native String cortes(int lugar);
}
