/*
  Test_Senal_GPIO35
  ------------------
  Sketch minimo para visualizar la senal analogica final del circuito
  (salida de la etapa LM324) que ingresa al pin6 del ESP32 (GPIO35 / A19 / ADC1_CH7).

  No depende de librerias externas: sirve para validar la placa antes de
  cargar el firmware definitivo (EMG_v3D).

  Uso:
    1. Subir este sketch al ESP32 (placa "NodeMCU-32S" o similar en el Arduino IDE).
    2. Abrir Herramientas > Monitor Serie o Serial Plotter, a 115200 baudios.
    3. Observar la senal en tiempo real (valores crudos 0-4095 y en milivolts).
*/

const int PIN_SENAL = 35;          // GPIO35 = A19 = ADC1_CHANNEL_7
const int INTERVALO_MS = 5;        // periodo entre muestras (~200 Hz)

// suavizado exponencial simple, solo para referencia visual (no afecta el valor crudo)
float ema = 0;
const float ALPHA = 0.2;
bool primerLectura = true;

void setup() {
  Serial.begin(115200);
  analogSetAttenuation(ADC_11db);  // rango de entrada ~0-3.3V, igual que el firmware definitivo
  pinMode(PIN_SENAL, INPUT);

  Serial.println("raw\tmV\tsuavizado_mV");
}

void loop() {
  int raw = analogRead(PIN_SENAL);            // 0-4095
  int mv  = analogReadMilliVolts(PIN_SENAL);   // milivolts calibrados por el ADC del ESP32

  if (primerLectura) {
    ema = mv;
    primerLectura = false;
  } else {
    ema = ALPHA * mv + (1 - ALPHA) * ema;
  }

  Serial.print(raw);
  Serial.print('\t');
  Serial.print(mv);
  Serial.print('\t');
  Serial.println(ema, 0);

  delay(INTERVALO_MS);
}
