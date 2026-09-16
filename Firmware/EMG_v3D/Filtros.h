#pragma once
#include <Ewma.h>
// ============================================================================
// Filtros.h - Filtros de la señal + cadena de envolvente
// ============================================================================
// Filtros EWMA (promedio móvil exponencial). El número entre paréntesis es
// "alpha": cuanto más chico, más lento/suave es el filtro (le da menos peso a
// cada muestra nueva y más peso al historial acumulado).

Ewma adcFilter2(0.05); // Promedia el TONO de reposo (yyn) sobre la envolvente. El alpha real lo
                        // fija configurarFiltros(); el 0.05 de acá es solo el valor inicial.
// CAMBIO: antes era 0.01 (~1.4s de constante de tiempo) - promediaba tanto que una tensión leve
// y breve del músculo (tono/rigidez, sin llegar a una contracción completa) quedaba diluida entre
// el resto de los 10s de reposo real y casi no se notaba en el valor final. Con 280ms de constante
// de tiempo el valor reacciona mucho más rápido a cambios reales de tono.
//
// *** CORRECCIÓN 16/09/2026: el alpha de este filtro estaba FIJO en 0.05 y configurarFiltros()
// nunca lo tocaba, aunque sí recalculaba el de los dos EWMA de la envolvente. La constante de
// tiempo de un EWMA es tau = dt / alpha, así que 0.05 daba los 280 ms que dice el comentario
// solo mientras el bucle corría a 71,4 Hz (dt = 14 ms). Desde que el muestreo pasó a 1 kHz
// (dt = 1 ms) ese mismo alpha da tau = 20 ms: CATORCE VECES más rápido de lo previsto.
//
// Con 20 ms de constante, yyn no promedia el reposo: copia la envolvente instantánea, así que
// sube con el flanco de la contracción en vez de ignorarlo. Simulado sobre la Medición06, el
// error contra el reposo real (p10 = 1267 mV) era de +200 mV (15,8%) con tau 20 ms, contra
// +43 mV (3,4%) con los 280 ms previstos.
//
// Es exactamente el bug que configurarFiltros() existe para evitar, descrito unas líneas más
// abajo para envFilter1/2, que a este filtro nunca se le aplicó. ***
const float REPOSO_TAU_MS = 280.0f; // constante de tiempo objetivo del promedio de tono
// NOTA: adcFilter1 (EWMA 0.1 sobre la señal cruda) se eliminó. No servía para nada útil: a la
// vieja tasa de muestreo de 71 Hz, un EWMA de alpha 0.1 tiene una frecuencia de corte de ~1,2 Hz
// pero con una pendiente de apenas 6 dB/octava, así que dejaba pasar buena parte del ruido de red
// aliaseado. Su función (suavizar antes de calcular el reposo) la cumple ahora la envolvente.

// ============================================================================
// CADENA DE ENVOLVENTE - el cambio central de esta versión
// ============================================================================
// PROBLEMA DIAGNOSTICADO (con las mediciones angie_Medición01/02 del 07/09/2026):
//
// La etapa analógica amplifica y rectifica, pero NO suaviza: lo que llega al
// GPIO35 es EMG rectificada "cruda", con todo su contenido de 20-450 Hz más la
// interferencia de red de 50 Hz (que al rectificarse aparece como 100 Hz).
//
// El firmware muestreaba eso a 71,4 Hz (delay(4) + delay(10) = 14 ms por
// muestra). Con Nyquist en 35,7 Hz, TODO lo que está por encima se pliega
// (aliasing) y cae dentro de la banda útil, donde ya no hay filtro que lo
// pueda sacar:
//        50 Hz (red)          -->  aparece como 21,4 Hz
//       100 Hz (red rectif.)  -->  aparece como 28,6 Hz
//       150 Hz (EMG)          -->  aparece como  7,1 Hz
//       200 Hz (EMG)          -->  aparece como 14,3 Hz
// Medido sobre angie_Medición02: el 72% de la energía de la señal está entre
// 15 y 36 Hz, con el pico máximo en 28,6 Hz. Eso NO es músculo, es la red
// eléctrica plegada por muestrear demasiado lento.
//
// SOLUCIÓN: muestrear rápido (1 kHz, arriba del doble de todo el espectro EMG)
// y armar la envolvente por software, en tres pasos:
//
//   1) Media móvil de exactamente 1 período de red (20 ms = 20 muestras a
//      1 kHz). Una media móvil de N muestras es un filtro peine: tiene ceros
//      EXACTOS en fs/N y en todos sus múltiplos, o sea en 50, 100, 150, 200...
//      Hz. De un saque elimina la interferencia de red y todos sus armónicos,
//      que es justo lo que dominaba la señal.
//   2) Dos EWMA en cascada a ~2,5 Hz cada uno. Deja pasar la forma de la
//      contracción (0,5-3 s de duración = 0,3-2 Hz) y atenúa más de 40 dB todo
//      lo que quede por encima de 20 Hz.
//   3) El resultado es "envn": la envolvente limpia, que es lo que se compara
//      contra el umbral y lo que se manda por Serial.
//
// VALIDACIÓN sobre angie_Medición01 (aplicando el paso 2 a los datos ya
// grabados): el firmware detectó 5 contracciones con duraciones erráticas
// (854, 1736, 3136 ms) sobre un apriete real de 9 contracciones. Sobre la
// envolvente aparecen las 9, rítmicas, de 590-840 ms cada una, y el conteo se
// mantiene estable en 8-9 aunque se mueva el umbral entre 1000 y 2000 mV.
// Sobre la señal cruda ese mismo barrido de umbral da entre 6 y 9: el
// resultado dependía de dónde caía el umbral, no del paciente.

// --- Muestreo ---
// FS_HZ es la frecuencia de muestreo OBJETIVO. Si el hardware no llega (analogReadMilliVolts() en
// el ESP32 no es instantáneo: incluye la conversión del ADC más la corrección por la calibración
// de fábrica del chip), el bucle corre más lento y el equipo lo informa al terminar la medición
// (ver "TASA" en ReporteSerial.ino). Si la tasa medida queda muy por debajo de esta, bajá FS_HZ a
// un valor alcanzable: es preferible muestrear a 500 Hz de verdad que decir 1000 y hacer 300.
// Todo lo demás (largo del notch, alpha del pasabajos) se recalcula solo a partir de este número.
const uint32_t FS_HZ = 1000;                        // Frecuencia de muestreo objetivo (Hz).
const uint32_t PERIODO_US = 1000000UL / FS_HZ;      // Período entre muestras (µs).

// Media móvil de 1 período de red. El LARGO NO es fijo: se ajusta en tiempo de ejecución a la
// tasa de muestreo REAL que consigue la placa (ver configurarFiltros más abajo). El buffer se
// dimensiona para el peor caso y se usa solo la parte que corresponda.
// *** POR QUÉ: el cero del filtro peine cae en (tasa real / largo). Si el largo está fijado
// para 1000 Hz (20 muestras = 20 ms = 50 Hz) pero el bucle corre a 250 Hz, esas 20 muestras
// pasan a ser 80 ms y el cero cae en 12,5 Hz: el filtro deja de cancelar la red y encima borra
// parte de la señal útil. Midiendo la tasa real y recalculando el largo, el cero queda en 50 Hz
// corra el bucle a la velocidad que corra. ***
const uint16_t NRED_MAX = 80; // alcanza hasta tasas de 4 kHz con red de 50 Hz

struct MediaMovilRed {
  uint16_t buf[NRED_MAX];
  uint16_t n = 20;   // largo efectivo en uso
  uint16_t idx = 0;
  uint32_t suma = 0;
  bool lleno = false;

  void reset() {
    for (uint16_t i = 0; i < NRED_MAX; i++) buf[i] = 0;
    idx = 0; suma = 0; lleno = false;
  }

  void setLargo(uint16_t largo) {
    if (largo < 2) largo = 2;
    if (largo > NRED_MAX) largo = NRED_MAX;
    n = largo;
    reset();
  }

  // Siembra el buffer con un valor, para que el filtro arranque en ese nivel
  // en vez de arrancar desde cero y tardar un período de red en llegar.
  void sembrar(uint16_t v) {
    for (uint16_t i = 0; i < n; i++) buf[i] = v;
    idx = 0; suma = (uint32_t)v * n; lleno = true;
  }

  uint16_t filtrar(uint16_t v) {
    suma -= buf[idx];
    buf[idx] = v;
    suma += v;
    idx++;
    if (idx >= n) { idx = 0; lleno = true; }
    uint16_t m = lleno ? n : idx;
    return (uint16_t)(suma / (m ? m : 1));
  }
};

MediaMovilRed notchRed;

// --- Pasabajos de envolvente: dos EWMA en cascada ---
// alpha = 1 - exp(-2*PI*fc*dt), que para valores chicos se aproxima muy bien por 2*PI*fc*dt.
// *** CLAVE: alpha depende del INTERVALO REAL entre muestras, no del nominal. La constante de
// tiempo del filtro es tau = dt / alpha, así que un alpha calculado para dt = 1 ms aplicado a un
// bucle que corre a 4 ms por muestra da un tau CUATRO VECES más grande: el corte baja de 4 Hz a
// 1 Hz y el retardo de la envolvente pasa de ~90 ms a ~360 ms. Ese era el motivo de que la
// contracción apareciera tarde en pantalla. Por eso alpha se fija en configurarFiltros(), con el
// dt medido de verdad. ***
//
// ENV_FC_HZ se subió de 2,5 a 4 Hz. Verificado sobre angie_Medición01: entre 1,5 y 5 Hz la
// detección da exactamente el mismo resultado (misma cantidad de contracciones, misma duración
// media), así que el corte más alto no cuesta nada en calidad y baja el retardo de la cadena de
// 137 ms a 89 ms. Bajarlo suaviza más pero agrega retardo; subirlo por encima de ~6 Hz empieza a
// dejar pasar ondulación de la señal rectificada.
const float ENV_FC_HZ = 4.0f;

Ewma envFilter1(0.0157f); // el alpha real lo fija configurarFiltros()
Ewma envFilter2(0.0157f);

// Estado medido en tiempo de ejecución, para diagnóstico y para el reporte final.
float dtRealMs = 1.0f;    // intervalo real entre muestras, medido durante la estabilización
float alphaReal = 0.0157f;

// Ajusta el notch y el pasabajos al intervalo real entre muestras (en ms).
// Se llama una vez por medición, después de medir la tasa que consigue la placa.
void configurarFiltros(float dtMs) {
  if (dtMs <= 0.0f) dtMs = 1.0f;
  dtRealMs = dtMs;

  // Largo del notch = un período de red completo, redondeado a muestras enteras.
  float periodoRedMs = 1000.0f / (float)frecuenciaRedHz;
  uint16_t largo = (uint16_t)(periodoRedMs / dtMs + 0.5f);
  notchRed.setLargo(largo);

  // alpha para que el corte quede en ENV_FC_HZ con ESTE intervalo entre muestras.
  float a = 2.0f * 3.14159265f * ENV_FC_HZ * dtMs / 1000.0f;
  if (a > 0.9f) a = 0.9f;       // techo: con dt muy grande el filtro deja de filtrar
  if (a < 0.0005f) a = 0.0005f;
  alphaReal = a;
  envFilter1.alpha = a;
  envFilter2.alpha = a;
  envFilter1.reset();
  envFilter2.reset();

  // Mismo ajuste para el promedio de tono de reposo. tau = dt / alpha, así que para que la
  // constante de tiempo quede en REPOSO_TAU_MS corra el bucle a la velocidad que corra:
  float aReposo = dtMs / REPOSO_TAU_MS;
  if (aReposo > 0.9f) aReposo = 0.9f;
  if (aReposo < 0.0005f) aReposo = 0.0005f;
  adcFilter2.alpha = aReposo;
  adcFilter2.reset();
}

// Cuánto dura la fase de medición de la tasa, al principio de la estabilización.
const unsigned long medirTasaMs = 500;

// Toma una muestra del ADC y la pasa por toda la cadena. Devuelve la
// envolvente. Es la única función que lee el ADC durante calibración y
// medición, así que ambas ven exactamente la misma señal procesada.
int filtrarEnvolvente(int lecturaCruda) {
  uint16_t sinRed = notchRed.filtrar((uint16_t)lecturaCruda);
  float e1 = envFilter1.filter((float)sinRed);
  float e2 = envFilter2.filter(e1);
  return (int)e2;
}
