// ============================================================================
// Calibracion.ino - Calibración del umbral de contracción
// ============================================================================
// Determina, al principio de cada medición, el umbral que separa "hay
// contracción" de "no hay contracción", a partir de la media y el desvío
// estándar de la señal en reposo (ver CAMBIO en Config.h: antes se usaba el
// rango min/max, que era sensible a outliers).

void calibrarUmbral() {
  // "Estabilizando: Rojo" - espera para que se cargue el capacitor de
  // acoplamiento AC de la 2da etapa (amplificador no inversor) antes de
  // calibrar. Diagnosticado con osciloscopio: sin esta espera, la
  // calibración se ejecuta sobre una señal todavía distorsionada por el
  // transitorio de carga.
  ledEstabilizando();
  delay(5000); // Espera de estabilización antes de calibrar (~5s).

  // "Calibrar: Verde"
  ledCalibrando();
  delay(200);

  unsigned long long tmr2 = millis();
  int aux;

  // Media y varianza en una sola pasada (algoritmo de Welford), sin guardar
  // las muestras en un arreglo: en 2s de calibración, sin delay() entre
  // lecturas, se toman varios miles de muestras. Welford es numéricamente
  // estable (evita la cancelación catastrófica de sumar x² y restar el
  // cuadrado de la suma, que con miles de muestras puede perder precisión).
  float mediaReposo = 0;
  float m2 = 0; // acumulador de (x - media) * (x - media_nueva), usado para la varianza
  long n = 0;

  while ((millis() - tmr2) < caltime) { // Durante 2s, muestrea la señal en reposo.
    aux = analogReadMilliVolts(pinSenal);
    n++;
    float delta = aux - mediaReposo;
    mediaReposo += delta / n;
    float delta2 = aux - mediaReposo;
    m2 += delta * delta2;
  }

  float desvioReposo = (n > 1) ? sqrt(m2 / (n - 1)) : 0;

  thresh = mediaReposo + calibSigmaK * desvioReposo; // valor umbral contracción
  threshClose = thresh * closeThreshFraction; // umbral de cierre (histéresis), ver detección de contracciones
  calib = false;

  ledApagado();
}
