// ============================================================================
// EMG_v3D.ino - Firmware de medición EMG (LevodopaAssist)
// ============================================================================
// Firmware separado en bloques, uno por cada proceso del dispositivo (ver las
// demás pestañas del sketch, en la misma carpeta):
//   Config.h                    - pines, constantes y estado global
//   Filtros.h                   - cadena de filtrado y envolvente de la señal
//   Leds.ino                    - indicación visual de estado (LED RGB)
//   Boton.ino                   - botón físico de inicio (interrupción + debounce)
//   Calibracion.ino             - calibración del umbral de contracción
//   DeteccionContracciones.ino  - detección de contracciones durante la medición
//   ReporteSerial.ino           - reporte de resultados por el puerto Serial
//
// Config.h y Filtros.h se incluyen acá arriba (como headers, no como pestañas
// .ino) para garantizar que sus variables globales queden declaradas ANTES
// que el resto del sketch: el Arduino IDE concatena siempre este archivo
// primero (por tener el mismo nombre que la carpeta del sketch), así que
// cualquier variable global que necesiten setup()/loop() tiene que llegar acá
// por un #include explícito, y no depender del orden alfabético de las otras
// pestañas .ino (esas sí pueden estar en cualquier orden: solo definen
// funciones, y el IDE genera sus prototipos automáticamente).
//
// Se quitó todo lo relacionado a Bluetooth (objeto BluetoothSerial, nombre
// de dispositivo BT, y el pin 15 que iba a ser su indicador visual): no se
// usa, nunca se llegó a llamar SerialBT.begin(), así que no había
// transmisión inalámbrica real. Todo el envío de datos a la PC es por el
// puerto Serial USB (ver Serial.begin() más abajo).

#include "Config.h"
#include "Filtros.h"

void setup() {
  Serial.begin(115200);           // Puerto Serie USB - por acá se manda todo a la PC.
  analogSetAttenuation(ADC_11db); // Rango de entrada del ADC ~0-3.3V (máximo, 4095 cuentas).
  pinMode(2, OUTPUT);              // Indicador de grabación (LED de la placa).
  ledsSetup();
  botonSetup();
}

void loop() {
  // --- Bloqueo: no arranca nada hasta que se presione el pulsador físico ---
  // Esto es lo que evita el arranque automático: antes, la sola acción de resetear la ESP32
  // (por ejemplo porque el navegador/PC togglea las líneas DTR/RTS al abrir el puerto serie,
  // algo que puede pasar sin que vos lo pidas) hacía que el dispositivo calibrara y empezara
  // a medir solo. Ahora, cualquier reset (accidental o no) cae acá y se queda esperando sin
  // hacer nada - con los LEDs en blanco, igual que el estado "apagado" - hasta que se
  // presiona el botón de verdad. Recién ahí arranca la calibración y la medición de abajo.
  // Como beneficio adicional, esto permite repetir mediciones apretando el botón sin
  // necesidad de resetear físicamente el dispositivo entre una y otra.
  esperarBoton();

  // Cada ciclo que arranca por botón se recalibra desde cero - igual que antes se
  // recalibraba en cada reinicio físico.
  calib = true;
  mode = true;

  if (calib) {
    calibrarUmbral();
  }

  // Si la calibración detectó la etapa analógica saturada, no se mide: se vuelve a esperar el
  // botón. Medir en ese estado da 10s de señal sin información de músculo (ver el diagnóstico
  // de angie_Medición02 en Config.h) y el problema recién se descubre después de exportar.
  // Mejor avisar en el momento, con el paciente todavía conectado, para recolocar el electrodo.
  if (!calibOk) {
    return;
  }

  // --- Siembra inicial de la señal antes de arrancar el bucle de medición ---
  // La cadena de envolvente (notch de red + doble EWMA) ya viene asentada de la calibración,
  // que muestrea 3s seguidos con esos mismos filtros, así que acá solo hace falta tomar una
  // muestra para dejar "envn" con un valor real. El promedio de reposo (yyn) se siembra con el
  // nivel que ya midió la calibración, en vez de arrancar en cero y tardar ~300ms en llegar.
  fn = analogReadMilliVolts(pinSenal);
  envn = filtrarEnvolvente(fn);
  adcFilter2.reset();
  yyn = adcFilter2.filter(reposoCalib);

  peak = 0;
  con_num = 0;         // pongo el valor del pico y del número de contracciones en cero
  timerbtw = millis(); // para que el tiempo entre la primer contracción sea 0
  // CORRECCIÓN: "contr" y "belowClose" no se reseteaban acá, solo se declaraban en false una
  // vez al principio del programa. Si una medición terminaba por el timeout de 10s (o el corte
  // por 8s sin nueva contracción) justo mientras "contr" seguía en true, la SIGUIENTE medición
  // arrancaba ya "adentro" de una contracción fantasma: no detectaba el inicio real de la
  // próxima contracción hasta que la histéresis de cierre la diera por terminada sola.
  contr = false;
  belowClose = false;

  bool data = false;
  int tiempoTotalMedicion = 10000; // inicia y termina la medición solo en 10s, sin variable externa.
  unsigned long long timerxx = millis();
  timermedicion = millis();

  // Arranca el reloj de muestreo de período fijo (1 ms). A partir de acá procesarMuestra() se
  // autorregula sola: toma la muestra, filtra, decide, y espera lo que falte para completar el
  // milisegundo. Ver esperarProximaMuestra() en DeteccionContracciones.ino.
  iniciarRelojMuestreo();

  // Mientras "mode" sea verdadero, sigo tomando muestras: cantidad de
  // contracciones, su duración, la distancia entre picos y el valor base
  // cuando no hay contracción (ver DeteccionContracciones.ino).
  while (((millis() - timerxx) < tiempoTotalMedicion) && mode) {
    digitalWrite(2, HIGH); // arranca la medición
    ledGrabando();

    procesarMuestra();
    data = true;

    if (con_tbtw[con_num] > 8000) { // más de 8s sin que arranque una nueva contracción: corto antes de los 10s nominales
      mode = false;
    }
  }

  if (data) {
    finalizarMedicion();
  }
}
