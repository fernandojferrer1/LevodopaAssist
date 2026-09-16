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

// --- Espera de estabilización analógica ---
// Los 5 segundos originales son para que se cargue el capacitor de acoplamiento AC de la 2da
// etapa (1 µF contra 1 MΩ = 1 s de constante de tiempo, así que 5 s son 5 τ ≈ 99 % cargado).
// Diagnosticado con osciloscopio en su momento.
// CAMBIO: ese transitorio ocurre al ENCENDER el equipo, no en cada medición. Una vez cargado el
// capacitor, las mediciones siguientes de la misma sesión no lo descargan. Antes se esperaban
// 5 s en cada una: haciendo 8-9 mediciones seguidas, eso son casi 45 segundos de reloj mirando
// un LED rojo sin necesidad. Ahora la espera larga se hace solo la primera vez después de
// encender, y las siguientes usan una espera corta (que igual hace falta: deja pasar el
// movimiento del brazo al reacomodarse y termina de asentar los filtros).
// Si al sacar mediciones seguidas notás que la primera contracción sale rara, subí
// esperaCortaMs o volvé a poner las dos esperas en 5000.
const unsigned long esperaLargaMs = 5000; // primera medición después de encender
const unsigned long esperaCortaMs = 2000; // mediciones siguientes de la misma sesión
bool yaEstabilizo = false;                 // false = todavía no se hizo la espera larga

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

// Diagnóstico: en true, por Serial se manda la lectura CRUDA del ADC en vez de la envolvente.
// Sirve para volver a ver exactamente lo que veía la versión anterior del firmware y comparar
// una medición contra otra sin recompilar dos sketches distintos. En uso normal va en false.
const bool reportarCruda = false;

// Cada cuántos MILISEGUNDOS se manda una muestra por Serial. 14 ms = 71,4 muestras por segundo:
// exactamente la misma tasa que reportaba la versión anterior, así que la webapp recibe la misma
// cantidad de puntos por medición (~715 en 10 s) y no hay que tocarla. Muestrear rápido y reportar
// lento es lo que permite filtrar bien: el filtrado ocurre a FS_HZ, donde la señal todavía no está
// aliaseada.
// *** CORRECCIÓN IMPORTANTE: antes esto era una decimación por CONTEO ("mandá 1 de cada 14
// muestras"). Eso ataba la tasa de reporte a la tasa REAL del bucle, que no necesariamente es la
// nominal: si analogReadMilliVolts() y los filtros no llegan a completarse en 1 ms, el bucle corre
// más lento y la tasa de reporte cae en la misma proporción. Con el bucle a 200 Hz en vez de 1000,
// se mandaba una muestra cada 70 ms (14 Hz) y la medición de 10 s entregaba ~140 puntos en vez de
// 715: la señal aparecía en la webapp lentísima y entrecortada. Ahora el reporte se agenda por
// TIEMPO, así que da 71,4 Hz siempre, corra el bucle a la velocidad que corra. ***
const unsigned long intervaloReporteMs = 14;

// Frecuencia de la red eléctrica del lugar. Define el largo del filtro peine que la elimina
// (ver NRED en Filtros.h). En Argentina son 50 Hz.
const int frecuenciaRedHz = 50;

// --- Guarda de saturación / mal contacto del electrodo ---
// DIAGNOSTICADO en angie_Medición02 (07/09/2026): el 21,8% de las muestras estaban pegadas al
// techo de la etapa analógica (>=2800 mV), la mediana en 2526 mV y el mínimo en 873 mV. O sea:
// el amplificador estaba saturado contra el riel durante toda la medición. Cuando eso pasa NO
// HAY información de músculo que rescatar - ningún filtro la puede recuperar, porque nunca
// llegó a entrar. El contraste pico/reposo de esa medición es 1,06 (en una medición sana es
// ~3,4). Se toma 10s de medición, se guarda, se exporta, y recién ahí se descubre que no sirve.
// Con estos chequeos el equipo lo detecta ANTES de medir, durante la calibración, y avisa.
const int adcTecho = 2800;                  // mV a partir de los cuales se considera "pegado al techo".
const float fraccionSaturacionMax = 0.05;   // >5% de las muestras de calibración en el techo = mal contacto.
const int reposoMaximoAceptable = 1700;     // mV. Un reposo por encima de esto significa que la etapa
                                             // está corrida contra el riel (en una medición sana el reposo
                                             // de la envolvente da ~700 mV).
bool calibOk = true; // false = la calibración detectó saturación y la medición no debe arrancar.

// --- Señal y estado de la medición en curso ---
int fn;   // Señal cruda: última lectura directa del ADC, sin filtrar. Ya NO se usa para detectar
          // ni para reportar; queda solo como entrada de la cadena de envolvente y para
          // diagnóstico (ver reportarCruda más abajo).
int envn; // ENVOLVENTE: la señal cruda pasada por notch de red + doble EWMA (ver Filtros.h).
          // *** Es la señal de trabajo de todo el firmware: es la que se compara contra el
          // umbral, la que se usa para trackear el pico, y la que se manda por Serial. ***
          // CAMBIO: antes todo eso se hacía sobre "fn", una única lectura cruda del ADC. Con la
          // etapa analógica sin suavizado, dos muestras consecutivas se diferenciaban en 488 mV
          // promedio (medido sobre angie_Medición01, con picos de 2061 mV de salto). Comparar un
          // valor así contra un umbral fijo es tirar una moneda: un pico suelto de ruido abría una
          // contracción y un bajón suelto la cerraba. De ahí venían las duraciones absurdas del
          // reporte (854 ms, 1736 ms y 3136 ms para aprietes que en realidad fueron todos de
          // ~600-800 ms) y el subconteo (5 contracciones detectadas sobre 9 reales).
int yyn;  // Valor base / de reposo: promedio de la ENVOLVENTE durante los instantes SIN contracción.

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
const float calibSigmaK = 4.0; // thresh = mediaReposo + calibSigmaK * desvioReposo, calculado
                                // ahora sobre la ENVOLVENTE (no sobre la cruda). Sobre la
                                // envolvente de angie_Medición01 el reposo da media 775 mV y
                                // desvío 176 mV, así que k=4 deja el umbral en ~1480 mV, bien
                                // dentro de la zona estable (1000-2000 mV) verificada en los
                                // datos. Más alto = menos sensible.

float threshClose; // Umbral de cierre (histéresis): más bajo que "thresh", se calcula junto con
                    // él en la calibración. Una contracción solo se da por terminada cuando la
                    // señal baja de ESTE umbral (no de "thresh") de forma sostenida.
float reposoCalib; // Nivel medio de la envolvente en reposo, medido en la calibración. Se guarda
                    // porque el umbral de cierre se calcula RELATIVO a él (ver abajo).
// CAMBIO: antes el umbral de cierre era una fracción del umbral absoluto (thresh * 0.5). Eso
// asume que el reposo de la señal está en 0 mV, y no lo está: en angie_Medición01 el reposo de la
// envolvente está en ~650 mV. Con thresh = 1200, el viejo cálculo daba threshClose = 600, o sea
// POR DEBAJO del propio nivel de reposo: la señal nunca llegaba a bajar tanto y la contracción no
// se cerraba nunca (o se cerraba recién en el bajón más profundo, varios segundos después). Ahora
// el umbral de cierre se pone a mitad de camino entre el reposo real y el umbral de apertura, que
// es lo que hace la histéresis independiente de dónde esté parada la línea de base. Verificado
// sobre los datos: con este cambio el conteo de contracciones se mantiene en 8-9 para cualquier
// umbral entre 1000 y 2000 mV, en vez de depender de dónde caiga.
const float closeThreshFraction = 0.5;     // threshClose = reposoCalib + (thresh - reposoCalib) * closeThreshFraction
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
