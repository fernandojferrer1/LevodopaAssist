#pragma once
// ============================================================================
// Config.h - Pines, constantes y estado global compartido entre bloques
// ============================================================================
// Pines físicos, constantes de calibración/detección, y las variables de
// estado que usan los demás bloques del sketch (Calibración, Detección de
// contracciones, Reporte por Serial, LEDs, Botón). Se incluye una sola vez,
// al principio de EMG_v3D.ino, para que estas variables queden declaradas
// antes que el resto del sketch (ver el comentario al principio de
// EMG_v3D.ino sobre el orden de las pestañas).

const int caltime = 2000; // Tiempo de calibración (ms), luego de la espera de estabilización.

// --- Pines de los 3 LEDs de estado (LED RGB armado con 3 salidas simples) ---
const int ledRojo = 33;
const int ledVerde = 25;
const int ledAzul = 26;

// Pin analógico donde se lee la señal EMG ya acondicionada por la etapa
// analógica (AD620 + LM324, con rectificación y suavizado). GPIO35 =
// ADC1_CH7. Importante: NO usar el alias "A19" en esta placa (NodeMCU-32S):
// en el core de Arduino ese alias apunta a GPIO26, que en este diseño es
// ledAzul (conflicto real de pines).
const int pinSenal = 35;

// --- Señal y estado de la medición en curso ---
int xn;  // Señal filtrada con adcFilter1 (EWMA) - alimenta el cálculo del valor base (yyn).
int fn;  // Señal cruda (última lectura directa del ADC, sin filtrar). Es la que se compara
         // contra el umbral para detectar contracciones, la que se usa para trackear el
         // pico, y la que se manda por Serial como "muestra en vivo".
int yyn; // Valor base / de reposo: promedio de la señal durante los instantes SIN contracción.

bool mode = true;   // true = grabando/midiendo, false = terminé de medir (dejo de tomar muestras).
bool calib = true;  // true = todavía no calibré el umbral, false = ya calibré.
bool contr = false; // true = en este instante estoy dentro de una contracción detectada.

const int size = 100; // Tamaño fijo de los arreglos de abajo. NOTA: no hay chequeo de límites - si
                       // en una medición se detectan más de 100 contracciones, se escribe fuera del
                       // arreglo. No se modifica en este cambio (queda para una revisión posterior).

int con_lth[size];   // Duración (ms) de cada contracción detectada.
int con_sth[size];   // Amplitud/fuerza (pico, en mV) de cada contracción detectada.
int con_tbtw[size];  // Tiempo (ms) entre el fin de una contracción y el inicio de la siguiente.
int con_num = 0;       // Cantidad de contracciones detectadas en la medición actual.
float con_xminuto = 0; // Contracciones por minuto, extrapolando la cantidad detectada al tiempo total.

int peak_dist[size]; // Distancia (ms) entre el pico de una contracción y el pico de la anterior.
int peak_time[size]; // Instante (millis()) en que se registró el pico de cada contracción.

int thresh; // Umbral (mV) que separa "hay contracción" de "no hay contracción". Se calcula una
            // sola vez, en la calibración, al principio de cada medición.
// CAMBIO: antes "thresh" era una fracción fija del RANGO (max-min) de la señal en reposo
// (thresh = min + (maxx-min)*threshEntryFraction). Ese cálculo es sensible a outliers: un solo
// pico de ruido durante los 2s de calibración corría el umbral para toda la medición, y
// pacientes con distinto nivel de ruido de base necesitaban una fracción distinta para lograr
// la misma sensibilidad real. Ahora "thresh" es media + calibSigmaK * desvío estándar de la
// señal de reposo (ver Calibracion.ino), un cálculo estadístico más robusto que se autoajusta
// al ruido de base de cada paciente/sesión sin tocar código. La versión anterior (min/max) queda
// guardada en Firmware/EMG_v3D_backup_2026-09-07_calibracion-minmax/ por si hace falta volver.
const float calibSigmaK = 4.0; // thresh = mediaReposo + calibSigmaK * desvioReposo. Punto de
                                // partida a ajustar con datos reales (más alto = menos sensible).

float threshClose; // Umbral de cierre (histéresis): más bajo que "thresh", se calcula junto con
                    // él en la calibración. Una contracción solo se da por terminada cuando la
                    // señal baja de ESTE umbral (no de "thresh") de forma sostenida.
const float closeThreshFraction = 0.5;     // threshClose = thresh * closeThreshFraction
const unsigned long minBelowCloseMs = 100; // tiempo mínimo (ms) por debajo de threshClose para confirmar el cierre
bool belowClose = false;           // true = la señal está actualmente por debajo de threshClose, esperando confirmar
unsigned long belowCloseStart = 0; // instante (millis()) en que la señal cruzó por debajo de threshClose

float timer;         // Instante (millis()) en que arrancó la contracción actual.
float timerbtw;      // Instante (millis()) en que terminó la última contracción (para medir el
                      // tiempo hasta que arranque la siguiente).
float timermedicion; // Duración total (ms) de la ventana de medición.

int peak;     // Valor máximo (mV) visto durante la contracción que está en curso.
int peak_max; // Valor máximo entre todos los picos de la medición completa.

int suma_peaks = 0; // Acumuladores para calcular los promedios al finalizar la medición.
int suma_lth = 0;
int suma_btw = 0;
float promedio_peaks = 0;
float promedio_lth = 0;
float promedio_btw;
