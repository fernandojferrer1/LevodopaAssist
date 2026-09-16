// ============================================================================
// ReporteSerial.ino - Reporte de resultados por Serial (protocolo hacia la PC)
// ============================================================================
// IMPORTANTE: el formato exacto de estas líneas (separadores, cantidad de
// campos, orden) es el protocolo que usa el software de la PC (ver
// webapp/frontend/src/serial/parser.ts) para reconocer el detalle de cada
// contracción y la línea de resumen final. No cambiar el formato acá sin
// actualizar también el parser del lado de la PC.

void finalizarMedicion() {
  timermedicion = -timermedicion + millis(); // tiempo total que estuvo en el bucle de medición
  digitalWrite(2, LOW); // dejó de grabar
  ledApagado();

  peak_max = con_sth[0];
  suma_peaks = 0;
  suma_lth = 0;
  suma_btw = 0;

  int a, b, c;

  // Recorre todas las contracciones detectadas: las manda por Serial (formato
  // ",amplitud,duracion", una por línea) y de paso acumula las sumas para
  // sacar los promedios de la medición completa.
  for (int j = 0; j <= con_num - 1; j++) {
    a = con_sth[j];  // amplitud del pico
    b = con_lth[j];  // duración de la contracción
    c = con_tbtw[j]; // tiempo entre contracciones

    suma_peaks += a;
    suma_lth += b;
    suma_btw += c;

    if (con_sth[j] > peak_max) {
      peak_max = con_sth[j];
    }

    Serial.println();
    Serial.print(",");
    Serial.print(a);
    Serial.print(",");
    Serial.print(b);
    delay(10);
  }

  if (con_num != 0) {
    promedio_btw = suma_btw / con_num;
    promedio_lth = suma_lth / con_num;
    promedio_peaks = suma_peaks / con_num;
    con_xminuto = 60000 * con_num / timermedicion; // contracciones/min, extrapolando a 1 minuto
  } else {
    promedio_btw = 0;
    promedio_lth = 0;
    promedio_peaks = 0;
    con_xminuto = 0;
  }

  // Línea resumen final: 3 campos vacíos + 9 valores numéricos, separados por
  // coma. Es la línea que el software de la PC usa como marca de "fin de
  // medición" (con_num, timermedicion, con_xminuto, peak_max, promedio_peaks,
  // yyn, promedio_lth, promedio_btw, thresh).
  Serial.println();
  Serial.print(",");
  Serial.print(",");
  Serial.print(",");
  Serial.print(con_num);
  Serial.print(",");
  Serial.print(timermedicion);
  Serial.print(",");
  Serial.print(con_xminuto);
  Serial.print(",");
  Serial.print(peak_max);
  Serial.print(",");
  Serial.print(promedio_peaks);
  Serial.print(",");
  Serial.print(yyn);
  Serial.print(",");
  Serial.print(promedio_lth);
  Serial.print(",");
  Serial.print(promedio_btw);
  Serial.print(",");
  Serial.println(thresh);

  // --- Diagnóstico de temporizado (no forma parte del protocolo) ---
  // Línea de texto sin comas y no numérica: el parser de la webapp la clasifica como
  // UNKNOWN y la descarta, así que no rompe nada. Sirve para verificar en un monitor
  // serie que el bucle está llegando de verdad a FS_HZ. Si "real" queda muy por debajo
  // de FS_HZ, o "atrasos" es una fracción alta de las muestras, hay que bajar FS_HZ en
  // Filtros.h a un valor que el hardware sí alcance.
  unsigned long hz = (timermedicion > 0) ? (muestrasTomadas * 1000UL / (unsigned long)timermedicion) : 0;
  Serial.println();
  Serial.print("TASA objetivo=");
  Serial.print(FS_HZ);
  Serial.print("Hz real=");
  Serial.print(hz);
  Serial.print("Hz muestras=");
  Serial.print(muestrasTomadas);
  Serial.print(" atrasos=");
  Serial.print(atrasosMuestreo);
  Serial.print(" dt=");
  Serial.print(dtRealMs, 2);
  Serial.print("ms notch=");
  Serial.print(notchRed.n);
  Serial.print(" alpha=");
  Serial.print(alphaReal, 4);
  Serial.print(" retardo~");
  Serial.print((int)(2.0f * dtRealMs / alphaReal + (notchRed.n - 1) * dtRealMs / 2.0f));
  Serial.println("ms");

  mode = false;
}
