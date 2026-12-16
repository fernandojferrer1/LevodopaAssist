# Firmware LevodopaAssist

Cada carpeta es un sketch de Arduino independiente. Para abrir uno, en el IDE
se abre el `.ino` que tiene el MISMO nombre que su carpeta; el resto de los
`.ino` y `.h` aparecen como pestanas.

## Cual esta en la placa

Desde el 16/09/2026 la ESP32 corre **`EMG_v3D/`**. Verificado sobre
Fernando Jose Ferrer_Medicion06, comparado contra Medicion05 (firmware viejo):

| | Medicion05 (crudo) | Medicion06 (envolvente) |
|---|---|---|
| Salto entre muestras | 425 mV | **52 mV** |
| Energia en 15-36 Hz (red plegada) | 15,7 % | **0,0 %** |
| Muestras saturadas (>=2800 mV) | 8,0 % | **0** |
| Dispersion entre picos | 39 mV | **217 mV** |

La ultima fila es la importante: antes las contracciones picaban todas dentro
de 39 mV porque el amplificador estaba contra el riel, asi que el decremento de
amplitud (metrica clinica central) era imposible de medir. Ahora hay variacion
real.

**Las mediciones anteriores al 16/09/2026 no son comparables con las nuevas.**
Una integra senal cruda rectificada con ruido de red y la otra una envolvente
filtrada. El backend las rechaza explicitamente (ver contractionDetection.ts,
motivo `senal_sin_envolvente`) en vez de producir numeros que parecen validos.

**Pulsador de inicio.** Desde el 16/12/2026 se lee en el **GPIO19**, que es
donde lo cablea la PCB 2 (Gerber 2026-12-16, conector U3). Las placas
anteriores lo tenian en el GPIO32: para cargar el firmware en una de esas,
cambiar `pinBoton` a 32 en `Config.h`.

## Las carpetas

| Carpeta | Que es |
|---|---|
| `EMG_v3D/` | **El que esta en la placa.** Muestrea a 1 kHz, filtro peine en 50 Hz y doble EWMA a 4 Hz, reporta la envolvente a 71,4 Hz. Umbral anclado a la amplitud de la contraccion de referencia (ver abajo). |
| `EMG_v3D_backup_2026-09-07_pre-envolvente/EMG_v3D/` | Rollback. Muestrea y reporta la senal cruda a 71,4 Hz (`delay(4)` + `delay(10)`). Es lo que hubo hasta el 16/09/2026. |
| `EMG_v3D_backup_2026-09-07_calibracion-minmax/` | Intermedia. Umbral calculado como fraccion del rango min/max del reposo, antes de pasar a media + k*desvio. |
| `EMG_v3D_backup_2026-08-20_un-solo-archivo/EMG_v3D/` | Version original en un solo `.ino` (agosto 2026), antes de separarla en bloques. Usa Bluetooth y las librerias `Ewma`. Solo como referencia historica. |
| `Test_Velocidad_ADC/` | Mide cuantas lecturas por segundo consigue `analogReadMilliVolts()` en esta placa. Correr antes de fijar `FS_HZ` en `Filtros.h`. |
| `Test_Senal_GPIO35/` | Lectura cruda del GPIO35 para verificar la etapa analogica con osciloscopio. |

## El protocolo de medicion

Durante los 2 s de **LED VERDE el paciente hace UNA CONTRACCION DE REFERENCIA**.
No es una ventana de reposo. De esa contraccion sale la escala contra la que se
mide el resto: el umbral se fija en el 30 % de la altura entre el reposo (p10) y
el pico (p98) de esa ventana.

Eso es lo que hace que el mismo equipo sirva para una persona sana y para una
con Parkinson sin tocar constantes: el umbral es siempre una fraccion de la
amplitud de esa persona. El 30 % es bajo a proposito, para que las contracciones
decrementadas sigan cruzandolo y el decremento quede medido en vez de perderse.

Hasta el 16/09/2026 el firmware calculaba `media + 4*desvio` suponiendo que esa
ventana era reposo. Con dos niveles adentro el desvio deja de medir ruido y pasa
a medir la distancia reposo-pico, asi que el umbral se iba cuatro veces esa
distancia hacia arriba: en Medicion06 quedo en 2942 mV contra un maximo de senal
de 2616 mV, y detecto 0 contracciones sobre 15 reales. Lo perverso era que
cuanto mas marcada saliera la contraccion de referencia, mas alto se iba el
umbral.

## Como verificar cual quedo flasheado

Monitor Serie a 115200, hacer una medicion y mirar el final:

- **v3D** imprime dos lineas de diagnostico:
  - `CALIB reposo=... pico=... amplitud=... thresh=... close=...` al terminar de
    calibrar. Si `amplitud` es chica (<300 mV) no hubo contraccion de referencia.
  - `TASA objetivo=1000Hz real=... muestras=... atrasos=...` al terminar de medir.
- El firmware viejo no imprime nada de eso.

Si `real` queda muy por debajo de 1000, bajar `FS_HZ` en `Filtros.h` a un valor
alcanzable: es preferible muestrear a 500 Hz de verdad que declarar 1000 y hacer
300.

## Historial

El proyecto esta bajo git desde el 16/09/2026. Las carpetas `_backup_` son
anteriores a eso y se conservan como estan. De aca en adelante conviene usar
ramas o tags en vez de copiar carpetas.
