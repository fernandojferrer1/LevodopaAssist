// ============================================================================
// DeteccionContracciones.ino - Detección de contracciones durante la medición
// ============================================================================
// Se llama una vez por muestra dentro de la ventana de medición. Lee la
// señal, actualiza el valor base de reposo (yyn) y detecta inicio/pico/fin de
// cada contracción con histéresis (umbral de entrada "thresh" / umbral de
// cierre "threshClose") para no cortar una misma contracción en varios
// pedazos por una fluctuación breve de la señal.

void procesarMuestra() {
  // fn = lectura cruda nueva de este instante. Es la que se usa para detectar contracciones,
  //      trackear el pico, y la que se manda por Serial como "muestra en vivo".
  // xn  = esa MISMA lectura cruda (fn), pasada por el filtro EWMA adcFilter1.
  //       *** CORRECCIÓN: antes esta línea filtraba el "xn" del ciclo anterior en vez de la
  //       muestra nueva (`adcFilter1.filter(xn)`), por lo que el filtro nunca recibía datos
  //       frescos y quedaba prácticamente congelado cerca de su valor inicial. Ahora filtra
  //       la muestra cruda recién leída (`adcFilter1.filter(fn)`). xn es lo único que
  //       alimenta yyn (el valor base/reposo), así que esta corrección es la que hace que el
  //       valor base sea representativo de la señal real del paciente. ***
  fn = analogReadMilliVolts(pinSenal);
  xn = adcFilter1.filter(fn);
  delay(4);

  if (!contr) { // si no hay contracción, promedio el nivel base
    yyn = adcFilter2.filter(xn);
  }

  if (fn > thresh && !contr) { // arranca una contracción nueva
    timer = millis();
    con_tbtw[con_num] = millis() - timerbtw; // tiempo entre la contracción anterior y esta
    contr = true;
    belowClose = false; // arranca "limpio" el conteo de histéresis de cierre para esta contracción
    con_num++;
  }

  if (contr && (fn > peak)) { // trackeo el pico mientras dure la contracción
    peak = fn;
    peak_time[con_num - 1] = millis();
  }

  // --- Cierre de contracción con histéresis + duración mínima ---
  // ANTES: se cerraba apenas "fn" caía una sola muestra por debajo de "thresh" (el mismo
  // umbral de entrada). Una contracción EMG sostenida no es un escalón plano - fluctúa - así
  // que un solo bajón de una muestra cerraba la contracción y la siguiente subida se contaba
  // como una contracción nueva. Confirmado con datos reales: un solo apriete físico generaba
  // 3-4 contracciones contadas por este motivo.
  // AHORA: histéresis tipo "Schmitt trigger" - la contracción solo se da por terminada si la
  // señal se mantiene por debajo de "threshClose" (más bajo que "thresh") de forma continua
  // durante al menos "minBelowCloseMs". Un bajón breve que se recupera antes no cierra nada.
  if (contr && fn < threshClose) {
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
  } else if (contr && fn >= threshClose) {
    belowClose = false; // volvió a subir antes de confirmar el cierre: era solo ripple, se descarta el conteo
  }

  Serial.println(fn); // Muestra en vivo: se manda la señal cruda, una lectura por línea.
  delay(10);
}
