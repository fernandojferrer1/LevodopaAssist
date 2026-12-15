// ============================================================================
// Calibracion.ino - Calibración del umbral de contracción
// ============================================================================
// Determina, al principio de cada medición, el umbral que separa "hay
// contracción" de "no hay contracción", a partir del rango (mínimo/máximo)
// de la señal en reposo.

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
  int min = 4098; // Arranca en un valor más alto que cualquier lectura posible (máx. real ~3300mV),
                  // para que la primera comparación "aux<min" siempre lo actualice.
  int maxx = 0;   // CORRECCIÓN: antes arrancaba sin inicializar. Con un valor de memoria
                  // indeterminado (podía ser cualquier cosa, incluso mayor a cualquier lectura
                  // real), la primera comparación "maxx<aux" podía no actualizarlo, dejando
                  // "maxx" en basura y arruinando el cálculo de "thresh" de esa medición.
                  // Arranca en 0 (menor que cualquier lectura real), así la primera muestra
                  // siempre lo actualiza correctamente.
  int aux;

  while ((millis() - tmr2) < caltime) { // Durante 2s, toma el mínimo y el máximo de la señal en reposo.
    aux = analogReadMilliVolts(pinSenal);
    if (maxx < aux) {
      maxx = aux;
    }
    if (aux < min) {
      min = aux;
    }
  }

  thresh = min + (maxx - min) * threshEntryFraction; // valor umbral contracción
  // CAMBIO: antes era una fracción fija de 0.3 (30%) escrita directo en el código. Ahora es la
  // constante "threshEntryFraction" (0.5 = 50%), para poder subir/bajar la sensibilidad de
  // entrada más fácilmente a medida que se prueba con distintos pacientes.
  threshClose = thresh * closeThreshFraction; // umbral de cierre (histéresis), ver detección de contracciones
  calib = false;

  ledApagado();
}
