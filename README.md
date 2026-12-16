# LevodopaAssist

Dispositivo de electromiografía de superficie (sEMG) para medir la respuesta a la
levodopa en pacientes con Parkinson. Una placa con ESP32 mide la actividad muscular y
la manda por USB a una app web que guarda las mediciones y compara antes/después de la
medicación.

Todo el proyecto vive en este repo: **https://github.com/fernandojferrer1/LevodopaAssist**
Carpeta local: `C:\Users\Fer Ferrer\LevodopaAssist`

## Mapa

| Carpeta | Qué hay |
|---|---|
| [`Firmware/`](Firmware/README.md) | Sketches de Arduino para la ESP32. **`Firmware/EMG_v3D/` es el que está en la placa.** El README de la carpeta explica cada versión y el protocolo. |
| `Hardware/` | Esquemático, BOM, Gerbers de la PCB y PDFs de la primera fabricación. El Gerber vigente es el de la PCB 2: `Gerber_LevodopaAssist_PCB_LevodopaAssist_2_2026-12-16.zip`. |
| [`Hardware/Carcasa/`](Hardware/Carcasa/README.md) | Carcasa 3D de la placa 1, generada por código (CadQuery). |
| [`Hardware/Carcasa2/`](Hardware/Carcasa2/README.md) | Carcasa 3D de la PCB 2. |
| [`LevodopaAssist-WebApp/`](LevodopaAssist-WebApp/README.md) | App web (React + Express) en Vercel, datos en Supabase. **No mover ni renombrar**: Vercel la usa como "Root Directory". |
| `Documentos/` | **Solo local, no está en GitHub** (ver abajo). |

## Cargar el firmware en la ESP32

1. En el Arduino IDE abrir `Firmware/EMG_v3D/EMG_v3D.ino`. Las otras 7 pestañas
   (`Config.h`, `Filtros.h`, `Leds.ino`, `Boton.ino`, `Calibracion.ino`,
   `DeteccionContracciones.ino`, `ReporteSerial.ino`) se abren solas.
2. Placa ESP32, puerto COM, **Subir**.

## Correr la app web en local

Ver [`LevodopaAssist-WebApp/README.md`](LevodopaAssist-WebApp/README.md). En corto:
`cd LevodopaAssist-WebApp && npm install && npm run dev` (necesita los `.env` con las
claves de Supabase, que no están en el repo).

## Qué NO está en GitHub

El repo es **público**. Por eso estas cosas quedan solo en la carpeta local, excluidas
por `.gitignore`:

- `Documentos/`: datos de pacientes (Excel de mediciones, fotos, videos) y material de
  negocio (pitch decks, dataroom, postulaciones, guiones).
- Bases de datos (`*.db`) y archivos `.env` con claves.

Git no hace copia de seguridad de `Documentos/`. Conviene respaldarla aparte, por
ejemplo copiándola a OneDrive o a un disco externo.

## Historia

Hasta diciembre de 2026 el proyecto estaba repartido en dos copias (`C:\Users\Fer
Ferrer\LevodopaAssist` y `OneDrive\Documents\Levodopa Assist`), y firmware/hardware
tenían un git local aparte que nunca se subió. El 2026-12-15 se unió todo acá,
conservando el historial (`git log -- Firmware`). La app web vieja con SQLite
(`webapp/`) se borró porque la reemplaza `LevodopaAssist-WebApp/`; sigue disponible en
el historial.
