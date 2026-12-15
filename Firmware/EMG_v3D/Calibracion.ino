// ============================================================================
// Calibracion.ino - Calibración del umbral de contracción
// ============================================================================
// Determina, al principio de cada medición, el umbral que separa "hay
// contracción" de "no hay contracción".
//
// *** EL PROTOCOLO: durante los 2s de LED VERDE el paciente hace UNA
// CONTRACCIÓN DE REFERENCIA. No es una ventana de reposo. Esa contracción es
// la calibración: de ella sale la escala contra la que se mide todo el resto
// de la medición. ***
//
// CAMBIO 16/09/2026: el cálculo era media + k*desvío de la ventana, una fórmula
// pensada para ruido alrededor de UN nivel. Con dos niveles adentro (el reposo
// y la contracción de referencia) el desvío deja de medir ruido y pasa a medir
// la distancia entre ambos, y el umbral se va cuatro veces esa distancia por
// encima del punto medio. Sobre Medición06 dio 2942 mV contra un máximo de
// señal de 2616: 0 contracciones detectadas sobre 15 reales. El detalle del
// diagnóstico está en Config.h, arriba de percentilReposo.
//
// Ahora se estiman los dos niveles por separado, con percentiles sobre un
// histograma, y el umbral se pone a una fracción de la amplitud entre ambos.

// --- Histograma de la ventana de calibración ---
// 128 bins de 32 mV cubren 0-4096 mV, todo el rango posible del ADC con
// ADC_11db. Son 256 bytes, contra los ~4 KB que costaría guardar las ~2000
// muestras crudas para ordenarlas. La resolución de 32 mV es de sobra: la
// meseta donde el conteo de contracciones es estable mide ~900 mV de ancho.
const uint16_t HIST_BINS = 128;
const uint16_t HIST_MV_POR_BIN = 32;
uint16_t histCalib[HIST_BINS];

// Percentil p (0..1) leído del histograma. Devuelve el centro del bin donde
// cae la muestra que deja p*total muestras por debajo.
int percentilHistograma(long total, float p) {
  if (total <= 0) return 0;
  long objetivo = (long)(p * (float)total);
  if (objetivo < 1) objetivo = 1;
  long acumulado = 0;
  for (uint16_t i = 0; i < HIST_BINS; i++) {
    acumulado += histCalib[i];
    if (acumulado >= objetivo) {
      return (int)i * HIST_MV_POR_BIN + HIST_MV_POR_BIN / 2;
    }
  }
  return (int)(HIST_BINS - 1) * HIST_MV_POR_BIN;
}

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
  // si se calculara la estadística mientras todavía están subiendo, el resultado saldría
  // deformado por ese transitorio y no por la señal del paciente.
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

  // "Calibrar: Verde" - a partir de acá el paciente hace la contracción de referencia.
  ledCalibrando();

  // --- Ventana de calibración: reposo + contracción de referencia ---
  // Se arma el histograma de la ENVOLVENTE (la misma señal que después se compara contra el
  // umbral, así que umbral y señal quedan en la misma escala). En paralelo se cuentan las
  // muestras CRUDAS pegadas al techo del amplificador, para el chequeo de electrodos de abajo.
  for (uint16_t i = 0; i < HIST_BINS; i++) histCalib[i] = 0;
  long n = 0;
  long nSaturadas = 0;

  unsigned long long tmr2 = millis();
  while ((millis() - tmr2) < caltime) {
    int crudo = analogReadMilliVolts(pinSenal);
    if (crudo >= adcTecho) nSaturadas++;
    int aux = filtrarEnvolvente(crudo);

    int bin = aux / HIST_MV_POR_BIN;
    if (bin < 0) bin = 0;
    if (bin >= (int)HIST_BINS) bin = HIST_BINS - 1;
    histCalib[bin]++;
    n++;

    esperarProximaMuestra();
  }

  // --- Los dos niveles, y la amplitud entre ellos ---
  // p10: el reposo. Las contracciones no lo mueven porque son minoría de las muestras de la
  //      ventana (una contracción de ~300 ms sobre 2000 ms es el 15%).
  // p98: el pico de la contracción de referencia. Va tan arriba justamente porque la contracción
  //      es breve: las muestras realmente cerca del pico son un subconjunto chico de ese 15%.
  reposoCalib = (float)percentilHistograma(n, percentilReposo);
  picoCalib = percentilHistograma(n, percentilPico);
  amplitudCalib = picoCalib - (int)reposoCalib;

  // Los dos umbrales, como fracción de la amplitud de ESTE paciente. Es lo que hace que el
  // equipo se autoajuste entre una persona sana (contracciones grandes y parejas) y una con
  // Parkinson (más chicas y deformadas) sin cambiar ninguna constante.
  thresh = (int)(reposoCalib + fraccionUmbralApertura * (float)amplitudCalib);
  threshClose = reposoCalib + fraccionUmbralCierre * (float)amplitudCalib;

  // Hasta acá llega el flanco de una contracción. Por debajo de este nivel se considera que el
  // músculo está realmente abajo, y solo ahí se actualiza el promedio de tono (ver Config.h).
  threshPie = reposoCalib + fraccionPieReposo * (float)amplitudCalib;

  calib = false;

  // --- Chequeos, ANTES de gastar 10s midiendo ---
  // a) Amplitud insuficiente: no hubo contracción de referencia. O el paciente no apretó durante
  //    el verde, o el electrodo no está tomando señal. Sin una referencia válida el umbral es un
  //    número inventado y la medición entera no sirve.
  bool amplitudOk = (amplitudCalib >= amplitudMinimaCalib);

  // b) Saturación / mal contacto. Ver el diagnóstico en Config.h. Los dos síntomas son
  //    independientes y cualquiera alcanza para descartar la medición.
  //    NOTA: "reposoCalib <= reposoMaximoAceptable" recién ahora es un chequeo correcto. Antes
  //    reposoCalib era la MEDIA de toda la ventana, que con la contracción de referencia adentro
  //    daba ~1704 mV contra un límite de 1700: el equipo estaba al borde de reportar
  //    "ERROR SATURACION" por una calibración perfectamente sana, y con una contracción de
  //    referencia un poco más fuerte lo habría hecho. Ahora reposoCalib es el p10, o sea el
  //    reposo de verdad, y el límite vuelve a significar lo que dice.
  float fraccionSaturada = (n > 0) ? (float)nSaturadas / (float)n : 0.0f;
  bool senalOk = (fraccionSaturada <= fraccionSaturacionMax) && (reposoCalib <= reposoMaximoAceptable);

  calibOk = amplitudOk && senalOk;

  // --- Diagnóstico de calibración por Serial (no forma parte del protocolo) ---
  // Línea de texto sin comas y no numérica: el parser de la webapp la clasifica como UNKNOWN y
  // la descarta, igual que la línea TASA de ReporteSerial.ino. Sirve para ver en un monitor
  // serie qué vio la calibración y poder ajustar fraccionUmbralApertura contra datos reales.
  Serial.println();
  Serial.print("CALIB reposo=");
  Serial.print((int)reposoCalib);
  Serial.print("mV pico=");
  Serial.print(picoCalib);
  Serial.print("mV amplitud=");
  Serial.print(amplitudCalib);
  Serial.print("mV thresh=");
  Serial.print(thresh);
  Serial.print("mV close=");
  Serial.print((int)threshClose);
  Serial.print("mV muestras=");
  Serial.print(n);
  Serial.print(" saturadas=");
  Serial.print((int)(fraccionSaturada * 100));
  Serial.println("pct");

  if (!amplitudOk) {
    Serial.println();
    Serial.print("ERROR SIN REFERENCIA amplitud=");
    Serial.print(amplitudCalib);
    Serial.print("mV minimo=");
    Serial.print(amplitudMinimaCalib);
    Serial.println("mV hay que contraer durante el verde");
    ledErrorElectrodo();
    return;
  }

  if (!senalOk) {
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
