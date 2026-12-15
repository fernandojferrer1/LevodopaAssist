// ============================================================================
// DeteccionContracciones.ino - Detección de contracciones durante la medición
// ============================================================================
// Se llama una vez por muestra dentro de la ventana de medición. Lee la
// señal, la pasa por la cadena de envolvente (ver Filtros.h), actualiza el
// valor base de reposo (yyn) y detecta inicio/pico/fin de cada contracción con
// histéresis (umbral de entrada "thresh" / umbral de cierre "threshClose")
// para no cortar una misma contracción en varios pedazos por una fluctuación
// breve de la señal.

// Instante (µs) en que corresponde tomar la próxima muestra. Se usa para
// mantener el período de muestreo fijo (ver esperarProximaMuestra).
unsigned long proximaMuestraUs = 0;
unsigned long proximoReporteMs = 0;

// Contadores para medir la tasa de muestreo REAL alcanzada durante la medición.
// Se reportan al final (ver ReporteSerial.ino) para poder verificar que el bucle
// llega a FS_HZ y no está corriendo mucho más lento.
unsigned long muestrasTomadas = 0;
unsigned long atrasosMuestreo = 0;

// Arranca (o reinicia) el reloj de muestreo. Se llama antes de cada bucle que
// vaya a tomar muestras, para que la primera no llegue tarde.
void iniciarRelojMuestreo() {
  proximaMuestraUs = micros();
  proximoReporteMs = millis();
  muestrasTomadas = 0;
  atrasosMuestreo = 0;
}

// Espera hasta que toque la próxima muestra, manteniendo el período FIJO en
// PERIODO_US (1 ms).
// *** CAMBIO CENTRAL: antes el ritmo de muestreo lo daban un delay(4) y un
// delay(10) sueltos dentro de esta función, o sea 14 ms entre muestras =
// 71,4 Hz. Eso es MUY lento para EMG: con Nyquist en 35,7 Hz, la interferencia
// de red de 50 Hz se plegaba a 21,4 Hz y su segundo armónico de 100 Hz a
// 28,6 Hz, ambos metidos adentro de la banda útil, donde ningún filtro
// posterior los puede separar de la señal del músculo. Medido sobre
// angie_Medición02: el 72% de la energía estaba entre 15 y 36 Hz, con el pico
// en 28,6 Hz. Muestreando a 1 kHz esas frecuencias caen donde realmente están
// y el notch de red + el pasabajos de Filtros.h las eliminan. ***
// Además, un delay() fijo no garantiza período constante (no compensa lo que
// tardan analogReadMilliVolts, los filtros y el Serial.println), y un período
// que varía le agrega ruido propio a cualquier filtro digital.
void esperarProximaMuestra() {
  muestrasTomadas++;
  proximaMuestraUs += PERIODO_US;
  long falta = (long)(proximaMuestraUs - micros());
  if (falta > 0) {
    delayMicroseconds(falta);
  } else {
    // Se pasó del período: el ciclo tardó más que PERIODO_US. Se resincroniza para
    // no arrastrar el atraso y quedar corriendo siempre atrás del reloj, y se cuenta
    // el atraso para poder informarlo al final. Si "atrasosMuestreo" queda cerca de
    // "muestrasTomadas", el bucle NO está llegando a FS_HZ y hay que bajarla.
    atrasosMuestreo++;
    proximaMuestraUs = micros();
  }
}

void procesarMuestra() {
  // fn   = lectura cruda nueva de este instante.
  // envn = esa lectura pasada por la cadena de envolvente (notch de red de 20 ms
  //        + doble EWMA a 2,5 Hz). Es la señal sobre la que se decide todo.
  fn = analogReadMilliVolts(pinSenal);
  envn = filtrarEnvolvente(fn);

  // TONO de reposo: promedio de la envolvente en los instantes en que el músculo está de verdad
  // abajo. La condición NO es solo "!contr": el flanco de subida antes de cruzar el umbral y el
  // de bajada después de cerrarse también caen bajo "!contr", y son parte de la contracción.
  // Hay que exigir además que la señal esté por debajo de threshPie (ver Config.h).
  if (!contr && envn < threshPie) {
    yyn = adcFilter2.filter(envn);
  }

  if (envn > thresh && !contr) { // arranca una contracción nueva
    timer = millis();
    con_tbtw[con_num] = millis() - timerbtw; // tiempo entre la contracción anterior y esta
    contr = true;
    belowClose = false; // arranca "limpio" el conteo de histéresis de cierre para esta contracción
    con_num++;
  }

  if (contr && (envn > peak)) { // trackeo el pico mientras dure la contracción
    peak = envn;
    peak_time[con_num - 1] = millis();
  }

  // --- Cierre de contracción con histéresis + duración mínima ---
  // La histéresis (abrir en "thresh", cerrar recién por debajo de "threshClose"
  // y de forma sostenida) ya estaba y se mantiene. Lo que cambió es sobre QUÉ
  // señal se aplica: antes sobre la cruda, ahora sobre la envolvente. La
  // histéresis fue en su momento un parche para el ruido de la cruda (un solo
  // apriete se contaba 3-4 veces); sobre la envolvente sigue siendo útil, pero
  // ya no está tapando un problema de señal.
  if (contr && envn < threshClose) {
    if (!belowClose) {
      belowClose = true;
      belowCloseStart = millis(); // primer instante en que bajó del umbral de cierre
    } else if ((millis() - belowCloseStart) >= minBelowCloseMs) {
      // se mantuvo por debajo del umbral de cierre el tiempo mínimo: contracción confirmada como terminada
      contr = false;
      belowClose = false;
      timerbtw = belowCloseStart; // inicio timer para el tiempo entre contracciones (desde que realmente bajó, no desde que se confirmó)
      con_lth[con_num - 1] = belowCloseStart - timer; // duración real de la contracción, sin el retraso de confirmación
      con_sth[con_num - 1] = peak;
      peak = 0;
      peak_dist[con_num] = peak_time[con_num] - peak_time[con_num - 1]; // distancia entre este pico y el anterior
    }
  } else if (contr && envn >= threshClose) {
    belowClose = false; // volvió a subir antes de confirmar el cierre: era solo ripple, se descarta el conteo
  }

  // --- Muestra en vivo por Serial, agendada por TIEMPO ---
  // Se muestrea a FS_HZ pero se reporta una muestra cada intervaloReporteMs (14 ms
  // = 71,4 Hz), la misma tasa que la versión anterior: la webapp sigue recibiendo
  // ~715 puntos por medición de 10 s y no hace falta tocarla. Mandar las 1000
  // muestras/s tampoco tendría sentido: la envolvente no tiene contenido arriba de
  // ~3 Hz, así que 71 Hz la describe de sobra.
  //
  // El agendado va por millis() y NO por conteo de muestras (ver el CAMBIO explicado
  // en Config.h): así la tasa de reporte queda fija en 71,4 Hz aunque el bucle de
  // muestreo corra más lento que FS_HZ. Es lo que evita que un bucle lento se
  // traduzca en una señal que llega a cuentagotas a la pantalla.
  unsigned long ahora = millis();
  if ((long)(ahora - proximoReporteMs) >= 0) {
    proximoReporteMs += intervaloReporteMs;
    // Si se acumuló mucho atraso (el bucle se colgó un rato), se resincroniza en vez
    // de mandar una ráfaga de muestras juntas para "ponerse al día".
    if ((long)(ahora - proximoReporteMs) > (long)intervaloReporteMs) {
      proximoReporteMs = ahora + intervaloReporteMs;
    }
    Serial.println(reportarCruda ? fn : envn);
  }

  esperarProximaMuestra();
}
