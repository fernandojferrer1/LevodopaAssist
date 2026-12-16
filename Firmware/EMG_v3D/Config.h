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

// --- Pin del pulsador de inicio (conector U3 de la PCB, el otro terminal va a GND) ---
// GPIO19 en la PCB 2 (Gerber 2026-12-16). Las placas anteriores lo tenían en GPIO32.
const int pinBoton = 19;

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
// *** CAMBIO IMPORTANTE (16/09/2026): el umbral ya NO se calcula como media + k*desvío. ***
//
// PROBLEMA DIAGNOSTICADO sobre Fernando José Ferrer_Medición06: el equipo fijó el umbral en
// 2942 mV cuando el máximo que alcanza la señal es 2616 mV. Detectó 0 contracciones sobre 15
// perfectamente marcadas.
//
// La causa es un desacople entre el protocolo real y lo que suponía el código. Durante los 2s
// de calibración el paciente HACE UNA CONTRACCIÓN DE REFERENCIA - esa es la calibración. Pero
// "media + k*desvío" está pensada para una ventana de una sola cosa: ruido alrededor de un
// nivel. Con dos niveles adentro (reposo y contracción) se confunde de forma predecible:
//   - la media cae ENTRE el reposo y el pico, en un valor que la señal casi no visita;
//   - el desvío ya no mide ruido, mide la DISTANCIA reposo-pico (485 mV medidos);
//   - el umbral termina a cuatro veces la altura de la contracción por encima del punto medio.
// Lo perverso es que cuanto MÁS marcada sale la contracción de referencia, más se dispara el
// umbral: la fórmula castiga justo lo que se hace bien.
//
// SOLUCIÓN: anclar el umbral a la AMPLITUD de la contracción de referencia, no al ruido. En vez
// de una pregunta ("¿cuánto se dispersa esto?") se hacen dos, por percentiles:
//   reposo = p10 de la ventana  (las contracciones no lo mueven: son minoría de las muestras)
//   pico   = p98 de la ventana  (el nivel que alcanza la contracción de referencia)
//   thresh = reposo + fraccionUmbralApertura * (pico - reposo)
//
// Sobre la ventana equivalente de Medición06 (reposo 1252, pico 2515) da 1631 mV, bien adentro
// de la meseta donde el conteo es estable: cualquier umbral entre 1450 y 2375 mV devuelve las
// mismas 15 contracciones.
//
// POR QUÉ ESTO SIRVE PARA LAS DOS POBLACIONES: el umbral pasa a ser una fracción de la amplitud
// DE CADA PERSONA. Un sano con 1263 mV de amplitud queda con umbral 1631; un paciente con la
// mitad de fuerza (600 mV sobre un reposo de 1300) queda con 1480. Misma sensibilidad relativa,
// sin tocar ninguna constante por paciente.
//
// Se descartaron dos alternativas, verificadas sobre los datos:
//   - mediana + MAD: las contracciones ocupan ~40% de la ventana de medición, cerca del 50%
//     donde la mediana se rompe. Dio un sigma robusto de 445 mV, PEOR que el original.
//   - mínimo/máximo: son una sola muestra cada uno, un pico suelto arruina la referencia.
// La versión con media+sigma queda en Firmware/EMG_v3D_backup_2026-09-07_calibracion-minmax/
// y en el historial de git por si hace falta volver.

// Percentiles que se usan sobre la ventana de calibración. El pico va en 98 y no en 95 porque
// la contracción de referencia es UNA sola y breve (~300 ms sobre 2000 ms de ventana = 15%), y
// las muestras que están realmente cerca del pico son un subconjunto todavía más chico de eso:
// con p95 el estimador se queda por debajo del pico real y el umbral sale bajo. Si alguna vez
// se cambia el protocolo a una contracción sostenida o a varias seguidas, p95 alcanza y sobra.
const float percentilReposo = 0.10f;
const float percentilPico = 0.98f;

// Umbral de apertura como fracción de la amplitud de referencia. 0,30 es deliberadamente bajo:
// si el paciente decrementa hasta el 40% de su amplitud inicial, esas contracciones débiles
// SIGUEN cruzando el umbral y quedan registradas. Con 0,50 se perderían, y perder las
// contracciones decrementadas es perder justo el dato clínico que se busca medir.
const float fraccionUmbralApertura = 0.30f;

// Amplitud mínima (mV) que tiene que haber entre el reposo y el pico para dar la calibración por
// válida. Si no se llega, es que no hubo contracción de referencia (el paciente no apretó, o el
// electrodo está mal): se avisa por LED en vez de gastar 10s midiendo con un umbral inventado.
const int amplitudMinimaCalib = 300;

float threshClose; // Umbral de cierre (histéresis): más bajo que "thresh", se calcula junto con
                    // él en la calibración. Una contracción solo se da por terminada cuando la
                    // señal baja de ESTE umbral (no de "thresh") de forma sostenida.
float reposoCalib; // Nivel de reposo de la envolvente (p10 de la ventana de calibración). Se guarda
                    // porque los dos umbrales se calculan RELATIVOS a él (ver abajo).
int picoCalib;     // Nivel de la contracción de referencia (p98 de la ventana de calibración).
int amplitudCalib; // picoCalib - reposoCalib: la amplitud de contracción de ESTE paciente, en esta
                    // sesión, con estos electrodos puestos en este lugar. Es la escala contra la
                    // que se miden los dos umbrales, y la que hace que el equipo se autoajuste
                    // entre una persona sana y una con Parkinson sin tocar constantes.
// CAMBIO: antes el umbral de cierre era una fracción del umbral absoluto (thresh * 0.5). Eso
// asume que el reposo de la señal está en 0 mV, y no lo está: en angie_Medición01 el reposo de la
// envolvente está en ~650 mV. Con thresh = 1200, el viejo cálculo daba threshClose = 600, o sea
// POR DEBAJO del propio nivel de reposo: la señal nunca llegaba a bajar tanto y la contracción no
// se cerraba nunca (o se cerraba recién en el bajón más profundo, varios segundos después). Ahora
// el umbral de cierre se pone a mitad de camino entre el reposo real y el umbral de apertura, que
// es lo que hace la histéresis independiente de dónde esté parada la línea de base. Verificado
// sobre los datos: con este cambio el conteo de contracciones se mantiene en 8-9 para cualquier
// umbral entre 1000 y 2000 mV, en vez de depender de dónde caiga.
// CAMBIO 16/09/2026: el umbral de cierre pasa a calcularse como fracción de la AMPLITUD de
// referencia, igual que el de apertura, en vez de como fracción del umbral de apertura. El
// resultado numérico es casi el mismo (la mitad de camino entre reposo y apertura), pero ahora
// los dos umbrales cuelgan de la misma escala, así que mover fraccionUmbralApertura no arrastra
// la histéresis a un lugar imprevisto.
const float fraccionUmbralCierre = 0.15f;  // threshClose = reposoCalib + fraccionUmbralCierre * amplitudCalib

// --- Umbral de "pie": hasta dónde llega la contracción por abajo ---
// El promedio de tono de reposo (yyn) se actualizaba en todo instante en que no había una
// contracción ABIERTA, o sea con la condición "!contr". El problema es que una contracción no
// empieza cuando cruza el umbral: empieza antes, cuando el músculo arranca a subir, y tampoco
// termina cuando baja del umbral de cierre. Todo el flanco de subida previo y todo el de bajada
// posterior caen bajo "!contr" y entraban al promedio, empujándolo hacia arriba.
//
// MEDIDO sobre Medición06: el equipo reportó 1386 mV de reposo cuando el reposo real (p10) era
// 1267. Son 119 mV de más, un 9,4% inflado, y se propagaba a la relación pico/base (1,89 contra
// 2,06 real).
//
// Ahora yyn solo se actualiza cuando la señal está por debajo de este umbral, o sea cuando el
// músculo está de verdad abajo y no en el flanco de una contracción. Simulado sobre Medición06,
// con el alpha ya corregido, el error baja de 43 mV (3,4%) a 12 mV (1,0%).
//
// El valor es poco sensible: entre 0,05 y 0,30 el resultado se mueve de 1270 a 1310 mV. Se eligió
// 0,10 porque deja bien afuera los flancos sin recortar tanto como para quedarse sin muestras.
const float fraccionPieReposo = 0.10f;
float threshPie; // = reposoCalib + fraccionPieReposo * amplitudCalib (se calcula en la calibración)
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
