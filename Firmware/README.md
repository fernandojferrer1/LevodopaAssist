# Firmware LevodopaAssist

Cada carpeta es un sketch de Arduino independiente. Para abrir uno, en el IDE
se abre el `.ino` que tiene el MISMO nombre que su carpeta; el resto de los
`.ino` y `.h` aparecen como pestanas.

## Cual esta en la placa

A fecha 16/09/2026 la ESP32 esta corriendo
**`EMG_v3D_backup_2026-09-07_pre-envolvente/EMG_v3D/`**, no `EMG_v3D/`.

Verificado sobre los CSV exportados, no por la fecha de los archivos:

- Intervalo entre muestras reportadas: 14,0 ms (71,44 Hz)
- Salto medio entre muestras consecutivas: 425 mV
  (la cadena de envolvente de v3D daria ~70 mV)
- Pico espectral en 21,4 Hz = red de 50 Hz plegada por aliasing
  (Nyquist queda en 35,7 Hz)

## Las carpetas

| Carpeta | Que es |
|---|---|
| `EMG_v3D/` | Version actual en desarrollo. Muestrea a 1 kHz, filtro peine en 50 Hz y doble EWMA a 4 Hz, reporta la envolvente a 71,4 Hz. **Todavia no se flasheo.** |
| `EMG_v3D_backup_2026-09-07_pre-envolvente/EMG_v3D/` | **El que esta en la placa.** Muestrea y reporta la senal cruda a 71,4 Hz (`delay(4)` + `delay(10)`). Es el rollback si v3D no funciona. |
| `EMG_v3D_backup_2026-09-07_calibracion-minmax/` | Intermedia. Umbral calculado como fraccion del rango min/max del reposo, antes de pasar a media + k*desvio. |
| `Test_Velocidad_ADC/` | Mide cuantas lecturas por segundo consigue `analogReadMilliVolts()` en esta placa. Correr antes de fijar `FS_HZ` en `Filtros.h`. |
| `Test_Senal_GPIO35/` | Lectura cruda del GPIO35 para verificar la etapa analogica con osciloscopio. |

## Como verificar cual quedo flasheado

Monitor Serie a 115200, hacer una medicion y mirar el final:

- **v3D** imprime `TASA objetivo=1000Hz real=... muestras=... atrasos=...`
- El firmware viejo no imprime nada de eso.

Si `real` queda muy por debajo de 1000, bajar `FS_HZ` en `Filtros.h` a un valor
alcanzable: es preferible muestrear a 500 Hz de verdad que declarar 1000 y hacer
300.

## Historial

El proyecto esta bajo git desde el 16/09/2026. Las carpetas `_backup_` son
anteriores a eso y se conservan como estan. De aca en adelante conviene usar
ramas o tags en vez de copiar carpetas.
