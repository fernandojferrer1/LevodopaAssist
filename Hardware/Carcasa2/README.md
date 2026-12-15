# Carcasa 3D — LevodopaAssist, PCB 2

Caja de dos piezas para la placa nueva: base y tapa. Todo el
modelo es código: `carcasa.py` define la geometría con variables nombradas y
exporta los STL/STEP. Para corregir un calce después de una impresión de
prueba se cambia un número y se vuelve a correr.

**Revisión 1 (2026-10-26).** Cotas tomadas del Gerber y del modelo 3D de
EasyEDA del 2026-10-26. **Caja exterior: 91,4 × 109,5 × 32,4 mm.**

> **Antes de imprimir hay que confirmar la altura del USB del NodeMCU.** El
> módulo no viene en el modelo 3D. Ver «Lo que falta confirmar».

```bash
cd Hardware/Carcasa2 && python carcasa.py && python verificar.py && python render.py
```

| Script | Qué hace |
|---|---|
| `carcasa.py` | Genera los STL y STEP de las dos piezas |
| `verificar.py` | Cruza las piezas con el PCB, con cada componente y entre sí, y mide las interferencias (todo tiene que dar ~0) |
| `render.py` | Dibuja `vistas.png` |
| `extraer_componentes.py` | Lee el OBJ de EasyEDA y escribe `componentes.py` con la caja de cada componente. Hay que volver a correrlo si cambia la placa |

En esta PC, los scripts terminan con un *segmentation fault* **después** de
terminar su trabajo. Pasa con cualquier script que importe CadQuery, también
en la carcasa anterior: es el cierre de la librería y los archivos quedan bien
escritos.

---

## De dónde salen las cotas

Origen en la esquina inferior izquierda del PCB, mirando la placa desde arriba
con el pulsador arriba a la izquierda y el jack abajo a la derecha.

| Elemento | Fuente | Cota |
|---|---|---|
| Contorno | Gerber | **83,24 × 101,30 mm** |
| Agujeros de montaje | Gerber | 3 × Ø3,0 (M3) en (4,06; 2,62) · (3,94; 98,64) · (80,14; 98,64). La esquina inferior derecha no tiene agujero porque ahí está el jack |
| Jack CN2 | Gerber + 3D | La boca Ø5 sobresale 0,82 mm del canto derecho. Eje en Y 8,1, a 2,5 mm sobre la placa |
| Pulsador U3 | Gerber | Huella contra el canto izquierdo, centrada en Y 92,41. En el modelo 3D es un pulsador vertical, pero se monta uno lateral (ver «El diseño») |
| LED2 Ø5,8 | 3D | (14,14; 82,40), punta a 8,7 mm sobre la placa |
| Capacitores | 3D | 11,5 mm sobre la placa |
| Patas bajo la placa | 3D | 1,9 mm |
| NodeMCU | Gerber | Tiras de pines en Y 70,07 y 92,93, de X 34,4 a 80,1. El USB queda contra el canto derecho, en Y 81,5 |
| SW1 | Gerber | Huella en X 67,3–81,3 · Y 45,8–54,3 |

El NodeMCU y SW1 **no vienen en el modelo 3D**. Para el NodeMCU sobre zócalos
hembra se usaron alturas típicas:

| Variable | Valor | Qué es |
|---|---|---|
| `HDR_H` | 8,5 | Zócalo hembra |
| `PIN_SPACER` | 2,5 | Separador plástico de los pines macho del módulo |
| `ESP_T` + `ESP_SHIELD` | 1,6 + 3,2 | Placa del módulo y blindaje del ESP32 |

Con esos valores, el módulo llega a **15,8 mm sobre la placa** y el centro del
USB queda a **14,1 mm**. Es lo más alto de la placa.

---

## El diseño

Es el mismo lenguaje que la carcasa del PCB 1: esquinas blandas, chaflán
inferior, ranura de sombra en la junta, panel hundido en la tapa, bahías
alrededor de los conectores y tornillos al ras. Lo que cambia viene de la
placa:

| Cambio | Por qué |
|---|---|
| **Los tornillos de la tapa pasan por el PCB** | La placa ocupa casi todo el interior y no queda lugar para torres al costado. Cada tornillo entra por la tapa, baja por un poste que apoya sobre el PCB, cruza el agujero y rosca en el pilote de la base. Son 3 tornillos que sujetan las tres cosas |
| Apoyo y prensor en la esquina del jack | Esa esquina no tiene agujero. Un apoyo abajo y un poste arriba la sostienen, así la placa no se flexiona cuando se enchufa la ficha |
| Esquinas R6,6 (antes R10) | Con 1,5 mm de holgura, un radio interno mayor de ~4,5 choca con la esquina del PCB |
| **Pulsador por la pared izquierda** | Igual que en el PCB 1: un switch lateral que acciona por el canto de la placa. Hueco de 8 × 4 mm (más 0,6 de holgura) a la altura de la placa, centrado en la huella de U3, dentro de una bahía |
| Chimenea del LED | El LED queda 12 mm por debajo de la tapa. Un tubo baja desde la ventana hasta 0,8 mm de la punta del LED: lleva la luz hasta la tapa y no deja ver el interior |
| Panel hundido arriba a la izquierda | Agrupa el LED y el tornillo de esa esquina |
| USB y jack en la pared derecha | Los dos salen por el mismo canto de la placa |

**Por qué sobra aire arriba del NodeMCU (5,4 mm).** El hueco del USB llega a
20,7 mm de altura, y la pared necesita unos 2 mm de material por encima para
no quedar como un puente frágil. Si al medir resulta que el USB está más
bajo, se puede bajar `HEADROOM` y la caja pierde altura.

### Aberturas

| Abertura | Medida | Nota |
|---|---|---|
| Jack | 11 × 11, esquinas R2,5 | La boca del jack queda 3,3 mm adentro de la cara exterior, así que el cuerpo de la ficha entra en la abertura. Pasa una ficha recta o acodada de hasta ~10,5 mm |
| USB | 13 × 10 | Pasa el cuerpo de un cable micro-USB común |
| Pulsador | 8,6 × 4,6, pared izquierda | Del canto del PCB a la cara exterior hay 4,1 mm |
| LED | Ventana Ø6 | |

---

## Tornillos

**3 tornillos M3 × 30**, autorroscantes o de máquina. Los pilotos de Ø2,6 de
los pilotes atraviesan el piso, así que la punta nunca toca fondo. La cabeza
(Ø5,5) entra en una caja de Ø6,2 × 1,6 y queda al ras.

---

## Qué imprimir

| Pieza | Volumen sólido | Orientación |
|---|---|---|
| `carcasa_base.stl` | 50,7 cm³ | Apoyada sobre el piso, con la boca hacia arriba |
| `carcasa_tapa.stl` | 31,2 cm³ | Apoyada sobre su cara exterior, con los postes hacia arriba |

Material **PETG**, con capa de 0,2 mm, 3 perímetros y 25 % de relleno.
Ninguna pieza necesita soportes: los huecos de la pared derecha son puentes
de 11 a 13 mm, y el del pulsador, de 8,6 mm.

---

## Armado

1. Apoyá el PCB sobre los 3 pilotes y el apoyo de la base, con el jack y el
   USB contra la pared derecha y el pulsador frente a su hueco de la pared
   izquierda.
2. Apoyá la tapa.
3. Poné los 3 tornillos de 30 mm desde arriba y ajustalos en cruz, sin
   pasarte de fuerza.

---

## Lo que falta confirmar

**La altura del USB del NodeMCU.** Es el único dato que no sale de los
archivos. Con la placa armada, hay que medir desde la cara de arriba del PCB
hasta el centro del conector USB. Se asumieron 14,1 mm. El cuerpo del cable
tiene que entrar en la abertura, y uno común mide ~11 × 7 mm. Con 10 mm de
alto, la abertura tolera ±1,5 mm: si la medida da entre 12,6 y 15,6 mm, el
cable entra igual. Si da fuera de ese rango, hay que cambiar `HDR_H` o
`PIN_SPACER` y volver a correr el script.

**Las patas bajo la placa.** En el modelo 3D asoman 1,9 mm y los pilotes dejan
4,0 mm. Si al soldar quedan más largas, hay que cortarlas o subir `STAND_H`.

**El pulsador lateral.** Se repitió el hueco de 8 × 4 mm del PCB 1, a la
altura de la placa y centrado en la huella de U3 (Y 92,41). Si el switch que
se monta es otro, o su actuador queda más alto, se cambian `BTN_W`, `BTN_H` o
`BTN_Z0`. El actuador tiene que asomar del canto lo suficiente para que el
dedo lo alcance a través de 4,1 mm de pared y holgura.

**SW1.** Como no tiene modelo 3D, se le reservaron 10 mm de altura, que
alcanzan para un deslizante con palanca. Está bastante por debajo de la tapa.
