# LevodopaAssist: notas para Claude

Leé primero `README.md` (mapa del repo) y `Firmware/README.md` (qué firmware está en la placa).

## Reglas

- **El repo de GitHub es público.** Nunca commitear datos de pacientes (mediciones, nombres,
  documentos, fotos, Excel), bases `*.db`, `.env`, ni material de negocio. Todo eso va en
  `Documentos/`, que está en `.gitignore`. Antes de commitear archivos nuevos que no sean código
  o diseño técnico, preguntar.
- `LevodopaAssist-WebApp/` es el Root Directory de Vercel: no moverla ni renombrarla.
- El firmware vigente es `Firmware/EMG_v3D/`, separado en bloques (un `.ino`/`.h` por proceso).
  Los `EMG_v3D_backup_*` son solo referencia.
- Hay una sola copia del proyecto: esta carpeta (`C:\Users\Fer Ferrer\LevodopaAssist`). No crear
  copias en OneDrive ni en Documents.
- `.gitattributes` marca pdf/stl/step/zip/imágenes como binarios. Respetarlo al agregar tipos nuevos.
