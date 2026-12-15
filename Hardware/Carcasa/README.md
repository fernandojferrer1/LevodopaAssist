# Carcasa 3D — LevodopaAssist

Caja de dos piezas para transportar el PCB con seguridad. Todo el modelo es
código: `carcasa.py` define la geometría con variables nombradas y exporta los
STL/STEP. Para corregir un calce después de una impresión de prueba se cambia
un número y se vuelve a correr — no hace falta abrir ningún CAD.

**Revisión 3 — sobre el Gerber `Gerber_LevodopaAssist_PCB_LevodopaAssist_2026-09-07.zip`.**

**Caja exterior: 176,8 × 65,6 × 41,2 mm.**

```bash
cd Hardware/Carcasa && python carcasa.py && python verificar.py && python render.py
```

| Script | Qué hace |
|---|---|
| `carcasa.py` | Genera los STL y STEP de las dos piezas |
| `verificar.py` | Cruza los sólidos y mide interferencias (debe dar todo ~0) |
| `render.py` | Dibuja `vistas.png` con las tres vistas, sin visor 3D |
| `visor.html` | Visor 3D interactivo; se abre con doble clic en Chrome o Edge |

---

## Qué cambió respecto de la revisión 1

| # | Cambio | Consecuencia en el diseño |
|---|---|---|
| a | El PCB nuevo trae **4 agujeros de montaje** Ø3,032 | La placa se atornilla sobre pilotes. **Desaparecen los rieles, los topes laterales y los prensores de la tapa** — ya no hacen falta |
| b | Los electrodos entran por un **jack de 3,5 mm** con ficha acodada | El hueco izquierdo pasa de 10 a **30 mm** para que la ficha entre adentro |
| c | SW1 queda encerrado, siempre encendido | Se eliminó la ranura de la pared izquierda |
| d | El pulsador es un **switch lateral** montado en el canto | Hueco rectangular en la pared +Y, a la altura de la placa. **Desaparecen el vástago y su tubo guía** |

La revisión 1 era bastante más compleja: sin agujeros de montaje había que
sujetar la placa por el borde y presionarla desde la tapa. Los 4 agujeros
nuevos eliminan todo eso.

---

## El diseño (revisión 3)

La revisión 2 era una caja correcta pero era una caja. La 3 le aplica el
lenguaje formal de un instrumento clínico portátil **sin tocar una sola cota
funcional**: son todas operaciones sobre la cáscara, y `verificar.py` sigue
dando limpio en los nueve cruces.

| Recurso | Variable | Qué hace |
|---|---|---|
| Esquinas blandas en planta, R10 | `R_OUT` | Es lo que más cambia la silueta. El radio interno se deriva como `R_OUT − WALL`, así la pared queda de espesor constante en las esquinas |
| Chaflán inferior de 2 mm | `CH_BOT` | Despega la caja de la mesa: deja de leerse como un ladrillo apoyado |
| Ranura de sombra en la junta | `CH_PART` | El mismo chaflán de 1 mm en el canto alto de la base y en el bajo de la tapa. Al cerrar forman una V: una línea de sombra deliberada en vez de una costura a tope |
| Bisel del canto superior | `CH_TOP` | Suaviza el perímetro de la tapa |
| Panel hundido en la tapa | `PANEL_*` | Agrupa la marca grabada y el LED en un solo elemento, en vez de dos agujeros sueltos |
| Bahías de conectores | `BAHIA_*` | Rebaje de 1,2 mm alrededor del USB y del pulsador, con esquinas redondeadas |
| Avellanado de la salida de cable | — | Cono de Ø10 a Ø14 hacia afuera; además protege el cable del canto vivo |
| Tornillos al ras | `CBORE_*` | Caja de Ø6,2 × 1,6 para que las cabezas no sobresalgan |
| Marca grabada | `MARCA*` | `LevodopaAssist` en hueco de 0,6 mm sobre el fondo del panel |

**Por qué el panel y no un canal de estado.** El primer intento fue un canal
longitudinal centrado en el LED. No funciona: el LED está a 9 mm del canto de
la tapa, así que cualquier recorte centrado en él queda pegado al borde y se
lee como un error de dibujo, no como una decisión. El panel se corre hacia el
centro (Y 36 a 56,8) y deja al LED cerca de su borde superior, que es
exactamente cómo se resuelve en los equipos reales.

Todo esto sigue imprimiéndose sin soportes. El chaflán inferior es un voladizo
a 45°, que cualquier impresora hace; el panel y la marca, con la tapa apoyada
sobre su cara exterior, se imprimen como islas contra la cama y salen nítidos.

Si algo no te cierra, es una variable: bajá `R_OUT` a 5 para esquinas más
duras, subí `PANEL_DEEP` para que el panel marque más, o poné `MARCA = ""` si
preferís la tapa lisa.

---

## De dónde salen las cotas

Las medidas **no están estimadas**: salen de los Gerber.
Conversión de coordenadas: local = Gerber − (9,144 ; −7,493).

- Contorno (`BoardOutlineLayer`): **131,572 × 56,388 mm**.
- Agujeros de montaje (`Drill_NPTH_Through.DRL`, Ø3,032):
  **(2,667 ; 53,721) · (2,794 ; 2,667) · (129,286 ; 2,794) · (129,413 ; 53,721)**

| Elemento | Posición (local al PCB) | Abertura |
|---|---|---|
| CN2, jack de electrodos | eje en Y 9,652 (pegs en X 3,521 y 10,521) | Salida de cable Ø10, pared izquierda |
| U3, pulsador | X 95,504 · Y 50,419 | Hueco 8 × 4 en la pared +Y |
| LED2 RGB Ø5,8 | X 85,090 · Y 51,943 | Ventana Ø7 en la tapa |
| U4, USB del NodeMCU | centro X 113,920, extremo −Y | Abertura 16 × 13, pared inferior |
| SW1 | terminales en X 9,017 | **sin abertura** |

### Por qué los pilotes son Ø6,4

Es el máximo que entra. Con Ø7,0 el pilote de la esquina inferior derecha
toca el pin de esquina del módulo ESP32, que está a 3,32 mm del centro del
agujero de montaje. Con Ø6,4 los cuatro quedan libres de patas soldadas.

---

## Alturas: está sobredimensionada a propósito

El componente más alto es **C5** (1000 µF, cuerpo Ø8), que ronda los 16 mm.
El modelo reserva **26 mm libres sobre la placa** — unos 10 mm de más — porque
se imprime en un servicio externo y conviene que sobre altura antes que
quedarse corto.

| Variable | Valor | Qué es |
|---|---|---|
| `COMP_TOP` | 26,0 | Altura libre sobre la cara superior del PCB |
| `LEAD_BOT` | 5,5 | Espacio bajo la placa para las patas soldadas |
| `GAP_L` | 30,0 | Hueco izquierdo, para la ficha acodada (que ocupa 20) |
| `GAP_R` | 10,0 | Hueco derecho, aloja las torres de la tapa |
| `GAP_Y` | 2,0 | Holgura arriba y abajo del PCB |
| `WALL` `FLOOR` | 2,6 | Espesores de pared y piso |
| `LIDT` | 3,0 | Espesor de tapa: 3,0 y no 2,6 porque el canto lleva dos chaflanes |

---

## Tornillos

Son dos juegos distintos, los dos M3.

| Dónde | Cantidad | Agujero en la carcasa | Nota |
|---|---|---|---|
| Placa a los pilotes | 4 | Ø2,6 · 7 mm de profundidad | Autorroscante. Quedan 1,6 mm de material por debajo |
| Tapa a la base | 4 | Ø2,6 en las torres, Ø3,4 de paso en la tapa | Autorroscante de 16 mm. La tapa lleva caja de Ø6,2 × 1,6 para que la cabeza quede al ras |

Si preferís otro sistema para la placa, es cambiar un número en `carcasa.py`:
`STAND_PILOT = 3.2` para tornillo pasante con tuerca, o `STAND_PILOT = 4.0`
con `STAND_DEEP = 6.0` para inserto térmico M3.

**Ojo con el tornillo de la esquina (129,3 ; 2,8):** una cabeza M3 estándar de
Ø5,5 se pisa 0,26 mm con el borde del módulo ESP32. Usá cabeza chica (Ø ≤ 5,0)
o avellanada en esa esquina. `verificar.py` lo reporta.

---

## Qué imprimir

| Pieza | Cantidad | Volumen sólido |
|---|---|---|
| `carcasa_base.stl` | 1 | 76,2 cm³ |
| `carcasa_tapa.stl` | 1 | 31,4 cm³ |

El volumen es el del sólido macizo; con 25 % de relleno el material real ronda
la mitad.

### Parámetros para el servicio

- **Material: PETG.** Más tenaz que el PLA y no se deforma en un auto al sol.
  Si te ofrecen **MJF / SLS en PA12 (nylon)**, es mejor todavía.
- Altura de capa 0,2 mm · 3 perímetros · 25 % de relleno.
- **Sin soportes**, si se orienta así:
  - **Base**: apoyada sobre el piso, con la boca hacia arriba.
  - **Tapa**: apoyada sobre su cara exterior, con el labio hacia arriba.
- Las aberturas de pared son puentes de 8 a 16 mm: cualquier impresora los
  hace sin problema.

---

## Armado

1. Pasá los extremos del cable de electrodos **desde adentro hacia afuera**
   por el agujero Ø10 de la pared izquierda. El agujero pasa los electrodos de
   a uno, no la ficha: la ficha queda adentro.
2. Enchufá la ficha acodada en el jack CN2. Tiene 30 mm de hueco para acomodarse.
3. Apoyá el PCB sobre los 4 pilotes y atornillalo con los 4 tornillos cortos.
4. Verificá que el conector USB quede centrado en la abertura de la pared
   inferior y que el pulsador lateral coincida con el hueco de la pared +Y.
5. Apoyá la tapa y ajustá los 4 tornillos largos en cruz, sin pasarte de fuerza.

---

## Lo que falta confirmar

**La posición del hueco del pulsador.** Es lo único del diseño que no sale de
un archivo. En el Gerber, U3 figura como un pulsador de 2 pads en
(95,504 ; 50,419), pero el switch que se montó es lateral y va en el canto, así
que el hueco se ubicó en la **pared +Y, centrado en X = 95,504**, midiendo
8 × 4 mm (leído como 0,8 × 0,4 cm).

Si el switch quedó en otro X, o sobre otro canto, se cambia `BTN_X` (y el bloque
que corta la pared) en `carcasa.py` y se regenera. La profundidad del hueco,
del canto del PCB a la cara exterior, es de 4,6 mm.
