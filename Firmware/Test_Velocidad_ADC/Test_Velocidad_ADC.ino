/*
  Test_Velocidad_ADC
  ------------------
  Mide cuánto tarda REALMENTE cada lectura del ADC en esta placa, y qué
  frecuencia de muestreo se puede sostener con la cadena de filtros del
  firmware corriendo encima.

  Para qué sirve: EMG_v3D apunta a muestrear a FS_HZ = 1000 Hz. Si el hardware
  no llega a esa velocidad, el bucle corre más lento que lo nominal. Este
  sketch dice si llega o no, y con qué margen, sin tener que deducirlo del
  comportamiento del equipo.

  Uso:
    1. Subir este sketch (placa "NodeMCU-32S", igual que EMG_v3D).
    2. Abrir el Monitor Serie a 115200 baudios.
    3. Anotar el valor de "SOSTENIBLE".
    4. Si SOSTENIBLE queda por debajo de 1000 Hz, bajar FS_HZ en
       Firmware/EMG_v3D/Filtros.h al múltiplo de 50 más cercano por debajo
       (500, 600, 750...). FS_HZ tiene que ser múltiplo de 50 para que el
       filtro peine siga cancelando la red exactamente.
*/

const int pinSenal = 35;
const int N = 2000; // muestras por prueba

// Réplica de la cadena de filtros de EMG_v3D, para medir el costo real del
// bucle completo y no solo el del ADC aislado.
const int NRED = 20;
uint16_t buf[NRED];
uint16_t idx = 0;
uint32_t suma = 0;
float e1 = 0, e2 = 0;
const float ALPHA = 0.0156f;

uint16_t mediaMovil(uint16_t v) {
  suma -= buf[idx];
  buf[idx] = v;
  suma += v;
  idx++;
  if (idx >= NRED) idx = 0;
  return (uint16_t)(suma / NRED);
}

void setup() {
  Serial.begin(115200);
  analogSetAttenuation(ADC_11db);
  delay(1500);

  Serial.println();
  Serial.println("=== Velocidad del ADC en esta placa ===");

  // Descarta las primeras lecturas: la primera llamada inicializa la
  // calibración del ADC y tarda bastante más que las siguientes.
  for (int i = 0; i < 50; i++) analogReadMilliVolts(pinSenal);
  for (int i = 0; i < NRED; i++) buf[i] = 0;

  // --- 1) analogRead() crudo, sin conversión a milivolts ---
  unsigned long t0 = micros();
  volatile int acc = 0;
  for (int i = 0; i < N; i++) acc += analogRead(pinSenal);
  unsigned long d1 = micros() - t0;

  // --- 2) analogReadMilliVolts(), que es lo que usa el firmware ---
  t0 = micros();
  for (int i = 0; i < N; i++) acc += analogReadMilliVolts(pinSenal);
  unsigned long d2 = micros() - t0;

  // --- 3) Lectura + cadena de filtros completa (el bucle real) ---
  t0 = micros();
  for (int i = 0; i < N; i++) {
    uint16_t v = mediaMovil((uint16_t)analogReadMilliVolts(pinSenal));
    e1 = ALPHA * ((float)v - e1) + e1;
    e2 = ALPHA * (e1 - e2) + e2;
  }
  unsigned long d3 = micros() - t0;

  float us1 = (float)d1 / N, us2 = (float)d2 / N, us3 = (float)d3 / N;

  Serial.print("analogRead()            : ");
  Serial.print(us1, 1); Serial.print(" us  -> maximo ");
  Serial.print(1000000.0 / us1, 0); Serial.println(" Hz");

  Serial.print("analogReadMilliVolts()  : ");
  Serial.print(us2, 1); Serial.print(" us  -> maximo ");
  Serial.print(1000000.0 / us2, 0); Serial.println(" Hz");

  Serial.print("lectura + filtros       : ");
  Serial.print(us3, 1); Serial.print(" us  -> maximo ");
  Serial.print(1000000.0 / us3, 0); Serial.println(" Hz");

  // Deja 25% de margen: el bucle real tambien atiende LEDs, Serial y la
  // logica de deteccion, y necesita aire para no vivir atrasado.
  long sostenible = (long)(1000000.0 / us3 * 0.75);
  Serial.println();
  Serial.print("SOSTENIBLE (con 25% de margen): ");
  Serial.print(sostenible);
  Serial.println(" Hz");

  Serial.println();
  if (sostenible >= 1000) {
    Serial.println("-> FS_HZ = 1000 esta bien. No hay que cambiar nada.");
  } else {
    long sug = (sostenible / 50) * 50; // multiplo de 50 hacia abajo
    if (sug < 250) sug = 250;
    Serial.print("-> Bajar FS_HZ en Firmware/EMG_v3D/Filtros.h a ");
    Serial.println(sug);
    Serial.println("   (tiene que ser multiplo de 50 para que el notch de red siga siendo exacto)");
  }
  Serial.println();
  Serial.println("=== fin ===");
}

void loop() {
}
