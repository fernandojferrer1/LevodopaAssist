# Carcasa 3D — LevodopaAssist, PCB 2

Caja de dos piezas (base y tapa) para la placa nueva. Todo el modelo es código:
para corregir un calce se cambia un número y se vuelve a correr.

**Revisión 2 (2026-12-29).** Hecha sobre el Gerber del 2026-12-16 y una foto de
la placa **armada**. **Caja exterior: 96,0 × 109,5 × 33,6 mm** (2 cm libres de la placa a la tapa); el capuchón del
pulsador asoma 4,4 mm más. La revisión 1 no sirve para esta placa (queda en el
historial de git).

![Vistas](vistas.png)

| Archivo | Qué es |
|---|---|
| `carcasa_base.stl`, `carcasa_tapa.stl` | Lo que se manda a imprimir (`.step` para editar en un CAD) |
| `carcasa.py` | Define las piezas y las exporta |
| `placa_real.py` | Medidas de la placa armada, tomadas de la foto |
| `componentes.py` | Resto de los componentes, del modelo 3D de EasyEDA (`extraer_componentes.py` lo genera) |
| `verificar.py` | Cruza las piezas con la placa, los componentes y los cables |
| `render.py` | Dibuja `vistas.png` |

```bash
cd Hardware/Carcasa2 && python carcasa.py; python verificar.py; python render.py
```

En esta PC los scripts terminan con un *segmentation fault* **después** de
terminar: es el cierre de CadQuery y los archivos quedan bien escritos. Por eso
los comandos van separados con `;` y no con `&&`.

## Qué cambió respecto de la revisión 1

| En la placa armada | En la carcasa |
|---|---|
| El pulsador es vertical, con rosca y tuerca, y sobresale ~3,5 mm del canto | Sale por la **tapa** (agujero Ø11). La caja crece 3,5 mm de ese lado |
| El LED está montado alto e inclinado, con la punta a ~21 mm de la placa | Queda ~1 mm por debajo de la superficie de la tapa (orificio ovalado de 7 × 12 mm, con embocadura cónica por dentro) |
| El NodeMCU va soldado directo, sin zócalos, y es USB-C | La abertura baja 8 mm y mide 15 × 10 |
| La ficha de electrodos es acodada y dobla a ~3,5 mm de la boca | La pared se hunde en esa esquina para que entre el codo, con el cable hacia el costado |
| Al lado del pulsador no entra la cabeza de un tornillo | Esa esquina lleva un perno guía. El tercer tornillo va en una torre junto a la pared |

SW1 queda encerrada, como en las carcasas anteriores: **hay que dejarla
encendida antes de cerrar**. Con `SW1_ACCESO = True` se abre una ranura en la
tapa para moverla con una birome.

## Medidas tomadas de la foto

La cámara se calibró con el contorno, los agujeros y la serigrafía del Gerber.
El error estimado es de ±1 mm. Alturas desde la cara de arriba de la placa:

| Elemento | Altura | Qué tolera la carcasa |
|---|---|---|
| Tuerca del pulsador | 17,8 mm | Hasta 20 mm |
| Capuchón del pulsador | 23,1 a 27,4 mm | La superficie de la tapa queda a 22,2 mm |
| Punta del LED | 21,4 mm | Si queda corto o largo, se acomoda doblando las patas |
| Eje del USB-C | 5,6 mm | ±1,5 mm |
| Capacitor más alto | 13,6 mm | Hasta 20 mm |
| Palanca de SW1 | 14,5 mm | Hasta 20 mm |

### Posición del pulsador y del LED

Medidas a mano el 2026-12-29, desde el agujero de montaje que está al lado del
pulsador. No coinciden con los pads del Gerber (el LED está inclinado sobre sus
patas), así que cada orificio cubre las dos posiciones:

| | Medido | Gerber | Orificio |
|---|---|---|---|
| Centro del pulsador | a 5,0 mm | a 6,6 mm | Redondo Ø11, centrado entre las dos |
| Centro del LED | 12,4 mm horizontal, 7,0 vertical | 16,1 y 10,3 | Óvalo de 7 mm de ancho, de una a la otra |

**Conviene confirmar dos con una regla antes de imprimir:**

1. De la placa al borde de arriba de la tuerca del pulsador: tiene que dar
   **menos de 20 mm**. Si da más, subir `FREE_Z`. La tuerca y la arandela no
   cumplen ninguna función acá y también se pueden sacar.
2. Con la ficha de electrodos enchufada, de la boca del jack al codo: tiene que
   dar **más de 2,3 mm**.

## Impresión

PETG, capa de 0,2 mm, 3 perímetros, 25 % de relleno, sin soportes.

| Pieza | Volumen sólido | Orientación |
|---|---|---|
| `carcasa_base.stl` | 58,8 cm³ | Sobre el piso, con la boca hacia arriba |
| `carcasa_tapa.stl` | 33,0 cm³ | Sobre la cara exterior, con los postes hacia arriba |

## Armado

Lleva **3 tornillos M3 × 30** (autorroscantes o de máquina).

1. Poné SW1 en encendido.
2. Bajá la placa derecha sobre la base: el agujero que está al lado del
   pulsador entra en el perno guía.
3. Apoyá la tapa pasando primero el pulsador y después el LED.
4. Poné los 3 tornillos y ajustalos de a poco, sin pasarte de fuerza.
