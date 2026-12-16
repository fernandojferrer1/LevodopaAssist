// ============================================================================
// Boton.ino - Botón físico de inicio (pinBoton = GPIO19, con interrupción)
// ============================================================================

unsigned long last_button_time = 0;
volatile bool startRequested = false; // true = se presionó el pulsador; loop() lo consume y lo vuelve a poner en false.

// Rutina de interrupción del botón físico (pinBoton, flanco descendente).
// CORRECCIÓN: antes, la primera instrucción era un delay() seguido de ESP.restart()
// incondicional - CUALQUIER pulsación reiniciaba la ESP32 de inmediato, y como al arrancar
// el dispositivo calibraba y medía automáticamente, cualquier reset (incluso uno accidental,
// por ejemplo al abrir el puerto serie desde la PC/navegador, que puede togglear las líneas
// DTR/RTS y resetear la placa sola) disparaba una medición sin que nadie lo pidiera.
// Ahora la ISR NO reinicia nada: solo avisa (con un flag) que se presionó el botón, con un
// debounce simple. Es loop() el que decide qué hacer con esa señal. Nota aparte: delay()
// dentro de una ISR no es buena práctica en ESP32 - por eso también se sacó de acá.
void IRAM_ATTR isr() {
  unsigned long ahora = millis();
  if (ahora - last_button_time > 2500) { // debounce: ignora pulsaciones repetidas en <2.5s
    last_button_time = ahora;
    startRequested = true;
  }
}

void botonSetup() {
  pinMode(pinBoton, INPUT_PULLUP); // Pin del botón físico (GPIO19, ver Config.h), con pull-up interno.
  attachInterrupt(digitalPinToInterrupt(pinBoton), isr, FALLING); // isr() se dispara al presionar el botón.
}

// Bloquea hasta que se presiona el botón físico. Antes de bloquear muestra el
// LED en blanco (apagado) y descarta cualquier pulsación pendiente de un
// ciclo anterior, para no arrancar solo por un flag viejo. Esto también
// permite repetir mediciones apretando el botón, sin resetear físicamente el
// dispositivo entre una medición y la siguiente.
void esperarBoton() {
  ledApagado();
  startRequested = false;
  while (!startRequested) {
    delay(20);
  }
  startRequested = false;
}
