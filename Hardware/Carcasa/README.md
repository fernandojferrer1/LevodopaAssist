# Carcasa 3D — LevodopaAssist

Caja de dos piezas para transportar el PCB con seguridad. Todo el modelo es
código: `carcasa.py` define la geometría con variables nombradas y exporta los
STL/STEP. Para corregir un calce después de una impresión de prueba se cambia
un número y se vuelve a correr — no hace falta abrir ningún CAD.

**Revisión 4 (2026-09-30) — sobre la placa medida a mano: 142 × 67 mm, agujeros
a 6 mm de cada canto, LED a 20 mm de alto.** El diseño es el de la revisión 3;
solo cambian las cotas.

**Caja exterior: 187,2 × 76,2 × 35,2 mm.**

> **Pendiente antes de imprimir:** falta confirmar cuánto queda el USB hacia
> adentro del canto de la placa. Ver «Lo que falta confirmar».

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

El contorno y los agujeros están **medidos a mano sobre la placa**:

- Contorno: **142 × 67 mm**.
- Agujeros de montaje: centro a **6 mm de cada canto** →
  **(6 ; 61) · (6 ; 6) · (136 ; 6) · (136 ; 61)**
- Lo más alto: el LED, **20 mm** sobre la placa.

El USB, el LED y el pulsador también están medidos sobre la placa, desde la
esquina inferior izquierda (jack a la izquierda, USB abajo). No se usan las
cotas del Gerber: la placa real no es el Gerber corrido, cada componente da
un corrimiento distinto.

| Elemento | Posición medida | Abertura |
|---|---|---|
| USB del NodeMCU | centro en X 118, a 10 mm de alto sobre la placa | Abertura 16 × 14, pared inferior |
| LED RGB Ø5,8 | X 89,5 · Y 48 (corregido tras la impresión de prueba; antes X 83 · Y 51) | Ventana Ø7 en la tapa |
| Pulsador lateral | centro en X 101,5 | Hueco 8 × 4 en la pared +Y |
| Jack de electrodos | **no medido**: se asume al ras del canto izquierdo, eje en Y 15 | Salida de cable Ø10, pared izquierda |
| SW1 | — | **sin abertura** |

### Por qué los pilotes son Ø6,4

Viene de la placa anterior, donde era el máximo que entraba sin tocar el pin
de esquina del módulo ESP32. Con los agujeros a 6 mm del canto sobra lugar,
pero se mantiene.

---

## Alturas

Lo más alto es el **LED**, que sobresale 20 mm de la placa (medido). El modelo
reserva **20 mm libres sobre la placa más 2 mm de aire** (`HEADROOM`), así la
punta del LED queda 2 mm por debajo de la cara interna de la tapa, justo bajo
su ventana. Si querés más margen, subí `HEADROOM`.

| Variable | Valor | Qué es |
|---|---|---|
| `COMP_TOP` | 20,0 | Altura libre sobre la cara superior del PCB |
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

El tornillo de la esquina (136 ; 6) es el más cercano al módulo ESP32: una
cabeza M3 estándar de Ø5,5 queda a 2,4 mm del borde del módulo. `verificar.py` lo reporta.

---

## Qué imprimir

| Pieza | Cantidad | Volumen sólido |
|---|---|---|
| `carcasa_base.stl` | 1 | 78,0 cm³ |
| `carcasa_tapa.stl` | 1 | 37,4 cm³ |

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
2. Enchufá la ficha acodada en el jack CN2. Tiene al menos 30 mm de hueco para acomodarse.
3. Apoyá el PCB sobre los 4 pilotes y atornillalo con los 4 tornillos cortos.
4. Verificá que el conector USB quede centrado en la abertura de la pared
   inferior y que el pulsador lateral coincida con el hueco de la pared +Y.
5. Apoyá la tapa y ajustá los 4 tornillos largos en cruz, sin pasarte de fuerza.

---

## Lo que falta confirmar

**Cuánto queda el USB hacia adentro del canto.** Mirando la placa desde
arriba: ¿la boca del conector USB llega justo hasta el borde de la placa,
sobresale, o queda metida hacia adentro? Y cuántos mm. De la cara exterior de
la caja al borde de la placa hay 4,6 mm; si además el conector queda metido
más de ~4 mm, el enchufe del cable tiene que entrar por la abertura
(16 × 14 mm) para alcanzarlo, y uno grueso puede no pasar.

**El jack de electrodos.** No está medido. No es crítico: la ficha queda
adentro de la caja y por la pared solo sale el cable. Se asumió la boca del
jack al ras del canto izquierdo, que es el peor caso, y aun así la ficha de
20 mm entra en los 30 mm de hueco.

**El canto del pulsador.** El hueco está en la **pared +Y** (la opuesta al
USB), centrado en X = 101,5, midiendo 8 × 4 mm, y supone que el switch lateral
asoma por ese canto de la placa.

Si el switch quedó en otro X, o sobre otro canto, se cambia `BTN_X` (y el bloque
que corta la pared) en `carcasa.py` y se regenera. La profundidad del hueco,
del canto del PCB a la cara exterior, es de 4,6 mm.
