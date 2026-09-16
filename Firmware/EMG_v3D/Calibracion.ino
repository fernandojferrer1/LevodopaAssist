// ============================================================================
// Calibracion.ino - Calibración del umbral de contracción
// ============================================================================
// Determina, al principio de cada medición, el umbral que separa "hay
// contracción" de "no hay contracción", a partir de la media y el desvío
// estándar de la ENVOLVENTE en reposo.
//
// CAMBIO: antes la estadística se calculaba sobre la señal CRUDA del ADC. Eso
// medía sobre todo el ruido de red aliaseado, no el nivel real del músculo en
// reposo: el desvío que salía de ahí era enorme (cientos de mV) y arrastraba el
// umbral con él. Ahora la calibración pasa por exactamente la misma cadena de
// filtros que la medición (ver filtrarEnvolvente en Filtros.h), así que el
// umbral y la señal que se compara contra ese umbral están en la misma escala.

void calibrarUmbral() {
  // "Estabilizando: Rojo" - espera para que se cargue el capacitor de
  // acoplamiento AC de la 2da etapa (amplificador no inversor) antes de
  // calibrar. Diagnosticado con osciloscopio: sin esta espera, la
  // calibración se ejecuta sobre una señal todavía distorsionada por el
  // transitorio de carga.
  ledEstabilizando();

  // --- Espera de estabilización analógica, con la cadena de filtros corriendo ---
  // Los 5 segundos siguen siendo necesarios por el hardware. Pero en vez de gastarlos
  // en un delay(5000) muerto, se aprovechan para hacer correr la cadena de filtros:
  // los EWMA arrancan sin valor y tardan varias constantes de tiempo en asentarse, y
  // si se calculara la estadística mientras todavía están subiendo, el desvío saldría
  // inflado por ese transitorio y no por el ruido del paciente.
  // *** CAMBIO: antes esto eran delay(5000) MÁS un segundo extra de asentamiento, o sea
  // 1 segundo más de pantalla en blanco para el operador antes de ver nada. Ahora el
  // asentamiento pasa adentro de la espera que ya existía y no cuesta tiempo. ***
  // Espera larga solo la primera vez después de encender; corta en las siguientes (ver Config.h).
  unsigned long espera = yaEstabilizo ? esperaCortaMs : esperaLargaMs;
  yaEstabilizo = true;

  // --- Fase A: medir la tasa de muestreo REAL que consigue esta placa ---
  // No se puede dar por sentado que el bucle llegue a FS_HZ: analogReadMilliVolts() tarda lo que
  // tarda, y de eso dependen tanto el largo del notch como el alpha del pasabajos. Se mide durante
  // el primer medio segundo de la espera de estabilización, que ya estaba ahí de todos modos.
  iniciarRelojMuestreo();
  unsigned long tA = millis();
  unsigned long nA = 0;
  while ((millis() - tA) < medirTasaMs) {
    analogReadMilliVolts(pinSenal);
    nA++;
    esperarProximaMuestra();
  }
  unsigned long transcurrido = millis() - tA;
  configurarFiltros(nA > 0 ? (float)transcurrido / (float)nA : 1.0f);

  // --- Fase B: asentar la cadena ya configurada, con el resto de la espera ---
  notchRed.reset();
  int primera = analogReadMilliVolts(pinSenal);
  notchRed.sembrar((uint16_t)primera);
  envFilter1.reset();
  envFilter2.reset();

  iniciarRelojMuestreo();
  unsigned long tEstab = millis();
  while ((millis() - tEstab) < (espera > medirTasaMs ? espera - medirTasaMs : 0)) {
    filtrarEnvolvente(analogReadMilliVolts(pinSenal));
    esperarProximaMuestra();
  }

  // "Calibrar: Verde"
  ledCalibrando();

  // --- Estadística del reposo, sobre la envolvente ---
  // Media y varianza en una sola pasada (algoritmo de Welford), sin guardar las
  // muestras en un arreglo. Welford es numéricamente estable (evita la
  // cancelación catastrófica de sumar x² y restar el cuadrado de la suma).
  // NOTA: ahora el muestreo va a período fijo de 1 ms, así que en los 2s de
  // calibración entran ~2000 muestras (antes eran "varios miles", a un ritmo
  // que dependía de lo que tardara cada vuelta del bucle).
  float mediaReposo = 0;
  float m2 = 0; // acumulador de (x - media) * (x - media_nueva), usado para la varianza
  long n = 0;
  long nSaturadas = 0; // muestras CRUDAS pegadas al techo de la etapa analógica

  unsigned long long tmr2 = millis();
  while ((millis() - tmr2) < caltime) { // Durante 2s, muestrea la señal en reposo.
    int crudo = analogReadMilliVolts(pinSenal);
    if (crudo >= adcTecho) nSaturadas++;
    int aux = filtrarEnvolvente(crudo);
    n++;
    float delta = aux - mediaReposo;
    mediaReposo += delta / n;
    float delta2 = aux - mediaReposo;
    m2 += delta * delta2;
    esperarProximaMuestra();
  }

  float desvioReposo = (n > 1) ? sqrt(m2 / (n - 1)) : 0;

  reposoCalib = mediaReposo;
  thresh = mediaReposo + calibSigmaK * desvioReposo; // umbral de apertura de contracción

  // Umbral de cierre: a mitad de camino entre el reposo REAL y el umbral de
  // apertura. Ver el CAMBIO documentado en Config.h: calcularlo como una
  // fracción del umbral absoluto (thresh * 0.5) daba un valor por debajo del
  // propio nivel de reposo, y entonces la contracción no se cerraba nunca.
  threshClose = reposoCalib + (thresh - reposoCalib) * closeThreshFraction;

  // --- Chequeo de saturación / mal contacto, ANTES de gastar 10s midiendo ---
  // Ver el detalle del diagnóstico en Config.h. Los dos síntomas de una etapa saturada son
  // independientes y cualquiera de los dos alcanza para descartar la medición:
  //   a) muchas muestras crudas pegadas al techo del amplificador, y
  //   b) el nivel de reposo en sí ya está corrido hacia arriba.
  float fraccionSaturada = (n > 0) ? (float)nSaturadas / (float)n : 0.0f;
  calibOk = (fraccionSaturada <= fraccionSaturacionMax) && (reposoCalib <= reposoMaximoAceptable);

  calib = false;

  if (!calibOk) {
    // Línea de texto (sin comas y no numérica): el parser de la webapp la clasifica como
    // UNKNOWN y la ignora, así que no rompe el protocolo. Sirve para ver el motivo en un
    // monitor serie mientras se prueba el equipo.
    Serial.println();
    Serial.print("ERROR SATURACION reposo=");
    Serial.print((int)reposoCalib);
    Serial.print("mV saturadas=");
    Serial.print((int)(fraccionSaturada * 100));
    Serial.println("pct revisar electrodos");
    ledErrorElectrodo(); // rojo parpadeante ~3s
    return;
  }

  ledApagado();
}
