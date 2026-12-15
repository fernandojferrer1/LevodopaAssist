# ============================================================================
# carcasa.py - Carcasa 3D para el PCB de LevodopaAssist
# ============================================================================
# Revision 2026-09-30, sobre la placa medida a mano (142 x 67 mm). El circuito
# sigue siendo el del Gerber
# Gerber_LevodopaAssist_PCB_LevodopaAssist_2026-09-07.zip
#
# Modelo parametrico. Toda la geometria sale de las variables de abajo: para
# ajustar el calce despues de una impresion de prueba se cambia un numero y se
# vuelve a correr el script. No hace falta abrir ningun CAD.
#
#   python carcasa.py && python verificar.py && python render.py
#
# Sistema de coordenadas: origen en la esquina inferior izquierda del PCB, con
# Z=0 en la CARA INFERIOR del PCB. El PCB ocupa X 0..PCB_W, Y 0..PCB_H,
# Z 0..PCB_T. Todas las cotas se miden desde esa esquina, con el jack a la
# izquierda y el USB abajo.
#
# QUE CAMBIO RESPECTO DE LA REVISION 2026-09-07
#   - La placa real mide 142 x 67 mm, no los 131,6 x 56,4 del Gerber.
#   - Los agujeros de montaje estan a 6 mm de cada canto.
#   - Lo mas alto es el LED, a 20 mm: la altura libre baja de 26 a 20.
#   - USB, LED y pulsador van donde se midieron sobre la placa, no donde los
#     pone el Gerber: la placa real no es el Gerber corrido, los tres
#     corrimientos dan distinto.
#   - El USB esta a 10 mm de alto sobre la placa: su abertura sube.
#   - El diseño no cambia. El panel de la tapa crece hacia abajo para seguir
#     al LED, y la marca queda alineada con el.
#
# QUE CAMBIO RESPECTO DE LA REVISION 2026-08-04
#   - El PCB nuevo trae 4 agujeros de montaje (no habia ninguno), asi que la
#     placa se atornilla sobre pilotes. Desaparecen los rieles, los topes
#     laterales y los prensores de la tapa: ya no hacen falta.
#   - Los electrodos entran por un jack de 3,5 mm (CN2) en vez de un header.
#     La ficha acodada ocupa ~2 cm, asi que el hueco izquierdo pasa de 10 a
#     30 mm para que la ficha entre adentro de la caja.
#   - SW1 queda encerrado, siempre encendido: ya no lleva ranura.
#   - El pulsador es un switch lateral montado en el canto, no el de la
#     serigrafia. Lleva un hueco rectangular en la pared +Y, a la altura de la
#     placa, y desaparecen el vastago y su tubo guia.
# ============================================================================

import os
import cadquery as cq

# --- PCB (medido a mano sobre la placa real) -------------------------------
PCB_W, PCB_H = 142.0, 67.0       # largo x ancho
PCB_T        = 1.6               # espesor estandar de fabricacion

# Agujeros de montaje del PCB: el centro esta a 6 mm de cada canto. Sobre
# estos van los pilotes.
MOUNT_IN = 6.0
MOUNT = [(MOUNT_IN, PCB_H - MOUNT_IN), (MOUNT_IN, MOUNT_IN),
         (PCB_W - MOUNT_IN, MOUNT_IN), (PCB_W - MOUNT_IN, PCB_H - MOUNT_IN)]

# --- Alturas ---------------------------------------------------------------
# Lo mas alto es el LED, que sobresale 20 mm de la placa (medido). Con
# HEADROOM queda 2 mm por debajo de la cara interna de la tapa, justo bajo su
# ventana.
COMP_TOP  = 20.0   # altura libre sobre la cara superior del PCB
LEAD_BOT  = 5.5    # cuanto sobresalen las patas soldadas por debajo
HEADROOM  = 2.0    # aire entre lo mas alto y la cara interna de la tapa

# --- Espesores y holguras --------------------------------------------------
WALL   = 2.6
FLOOR  = 2.6
LIDT   = 3.0             # 3,0 y no 2,6: el canto lleva dos chaflanes
GAP_L  = 30.0            # hueco izquierdo: aloja la ficha acodada del jack
GAP_R  = 10.0            # hueco derecho: aloja las torres de la tapa
GAP_Y  = 2.0             # holgura arriba y abajo del PCB

# --- Diseño ----------------------------------------------------------------
# Lenguaje formal de instrumento clinico portatil. Ninguna de estas variables
# toca las cotas funcionales: son todas operaciones sobre la cascara.
#
#   R_OUT     esquinas muy blandas en planta; el radio interno se deriva de
#             este menos el espesor de pared, asi la pared queda constante
#   CH_BOT    chaflan inferior: despega la caja de la mesa visualmente
#   CH_PART   mismo chaflan en el canto alto de la base y en el bajo de la
#             tapa -> juntos forman una ranura de sombra en la junta, en vez
#             de una costura a tope
#   CH_TOP    bisel del canto superior de la tapa
#   PANEL_*   panel hundido en la tapa que agrupa marca y LED. Un canal
#             centrado en el LED no entraba: el LED esta a 9 mm del canto y
#             cualquier recorte centrado en el quedaba pegado al borde, con
#             cara de error en vez de decision. El panel se corre hacia el
#             centro y deja al LED cerca de su borde superior, que es como lo
#             resuelven los equipos reales
#   BAHIA_*   rebaje alrededor de los conectores, para que no queden como
#             agujeros crudos en una pared plana
R_OUT      = 10.0
R_IN       = R_OUT - WALL      # 7,4 -> pared constante en las esquinas
CH_BOT     = 2.0               # < FLOOR, asi no llega al piso interior
CH_PART    = 1.0
CH_TOP     = 1.4
PANEL_X0, PANEL_X1 = -18.0, PCB_W - 1.6
PANEL_Y1   = PCB_H + 0.4
PANEL_Y0   = 35.1                # fijo: no se mueve con la correccion del LED
PANEL_R    = 8.0
PANEL_DEEP = 1.0
BAHIA_DEEP = 1.2
BAHIA_R    = 3.0
CBORE_D, CBORE_DEEP = 6.2, 1.6   # tornillos de tapa al ras
MARCA      = "LevodopaAssist"
MARCA_XY   = (20.0, 51.0)        # linea original del LED, antes de corregirlo
MARCA_H    = 8.0
MARCA_DEEP = 0.6

# --- Pilotes que sostienen el PCB ------------------------------------------
# D6,4 viene de la placa anterior, donde era el maximo que entraba. Con los
# agujeros a 6 mm del canto sobra lugar, pero se mantiene.
STAND_D     = 6.4
STAND_H     = LEAD_BOT + 0.5   # altura del pilote = luz para las patas
STAND_PILOT = 2.6              # agujero piloto para tornillo M3 autorroscante
STAND_DEEP  = 7.0              # profundidad del piloto (el pedido era >= 5 mm)
# Si preferis tornillo pasante con tuerca, poner STAND_PILOT = 3.2.
# Si preferis inserto termico M3, poner STAND_PILOT = 4.0 y STAND_DEEP = 6.0.

# --- Aberturas (coordenadas locales al PCB) --------------------------------
# USB, LED y pulsador estan medidos a mano sobre la placa real.
# Jack de electrodos CN2: NO medido. Se asume la boca al ras del canto
# izquierdo, que es el peor caso para la ficha; la altura en Y no es critica,
# porque la ficha vive DENTRO de la caja y solo sale el cable, que es flexible.
JACK_X     = 0.0                     # boca del jack: de aca sale la ficha
JACK_Y     = 15.0
JACK_LEN   = 20.0                    # cuanto ocupa la ficha hacia -X
JACK_W     = 16.0                    # ancho estimado del cuerpo de la ficha
JACK_TALL  = 16.0                    # alto estimado del cuerpo de la ficha
CABLE_Y    = JACK_Y + 6.0                  # salida del cable, pared izquierda
CABLE_Z    = PCB_T + 8.0
CABLE_D    = 10.0                    # pasa el extremo de los electrodos

USB_X, USB_W   = 118.0, 16.0         # USB del NodeMCU, pared inferior (-Y)
# El conector esta a 10 mm de alto sobre la placa. La abertura cubre tanto si
# esos 10 mm son al centro como al borde superior del conector.
USB_Z0, USB_Z1 = 4.0, 18.0

# Pulsador lateral montado en el canto +Y. En el Gerber U3 figura como pulsador
# de 2 pads en (95,504 ; 50,419), pero al fabricar se uso un switch lateral, y
# el hueco va en la pared. Medida pedida: 0,8 x 0,4 cm = 8 x 4 mm.
BTN_X      = 101.5
BTN_W      = 8.0
BTN_H      = 4.0
BTN_CLR    = 0.6                     # holgura de impresion
BTN_Z0     = PCB_T - 0.5             # arranca al ras de la cara de la placa

# Corregido tras la impresion de prueba (2026-10-02): la ventana quedaba
# descentrada. Se corre 6,5 mm a la derecha (+X) y 3 mm hacia abajo (-Y)
# respecto de la medida original (83 ; 51).
LED_X, LED_Y = 83.0 + 6.5, 51.0 - 3.0   # LED RGB D5,8 -> ventana en la tapa
LED_D        = 7.0

# --- Torres de tornillo de la tapa -----------------------------------------
BOSS_D    = 7.5
CLEAR_D   = 3.4    # paso libre M3 en la tapa
PILOT_D   = 2.6    # autorroscante M3 en la torre
PILOT_DEP = 20.0

# --- Derivadas -------------------------------------------------------------
IX0, IX1 = -GAP_L, PCB_W + GAP_R
IY0, IY1 = -GAP_Y, PCB_H + GAP_Y
IZ0      = -STAND_H                         # cara superior del piso
IZ1      = PCB_T + COMP_TOP + HEADROOM      # cara interna de la tapa
OX0, OX1 = IX0 - WALL, IX1 + WALL
OY0, OY1 = IY0 - WALL, IY1 + WALL
OZ0      = IZ0 - FLOOR

# Las torres van en los huecos de X, fuera de la huella del PCB. Las de la
# izquierda quedan detras de la ficha del jack (que llega hasta JACK_X - 20).
BOSS = [(IX0 + 4.5, 2.5), (IX0 + 4.5, PCB_H - 2.5),
        (PCB_W + 4.9, 2.5), (PCB_W + 4.9, PCB_H - 2.5)]


def blk(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0,
                                  centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def rblk(x0, x1, y0, y1, z0, z1, r):
    """Prisma con las cuatro aristas verticales redondeadas."""
    s = blk(x0, x1, y0, y1, z0, z1)
    return s.edges("|Z").fillet(r) if r > 0.05 else s


def jack_keepout():
    """Volumen que ocupa la ficha acodada enchufada. Nada puede meterse aca."""
    return blk(JACK_X - JACK_LEN, JACK_X,
               JACK_Y - JACK_W / 2, JACK_Y + JACK_W / 2,
               PCB_T, PCB_T + JACK_TALL)


def bahia(cx, cz, w, h, pared):
    """Rebaje poco profundo alrededor de una abertura de pared.

    pared: 'Y0' (pared inferior) o 'Y1' (pared superior).
    Se construye como prisma con las aristas paralelas a Y redondeadas, para
    que el rebaje tenga esquinas blandas y no un corte recto.
    """
    y0, y1 = ((OY0 - 1, OY0 + BAHIA_DEEP) if pared == "Y0"
              else (OY1 - BAHIA_DEEP, OY1 + 1))
    p = blk(cx - w / 2, cx + w / 2, y0, y1, cz - h / 2, cz + h / 2)
    return p.edges("|Y").fillet(BAHIA_R)


# ============================================================================
# BASE
# ============================================================================
def build_base():
    # Cascara: esquinas blandas, chaflan abajo y chaflan en el canto alto (la
    # mitad de la ranura de sombra; la otra mitad la pone la tapa). Los
    # chaflanes se hacen sobre el solido macizo, antes de vaciarlo, para que
    # solo afecten el perfil exterior.
    outer = rblk(OX0, OX1, OY0, OY1, OZ0, IZ1, R_OUT)
    outer = outer.faces("<Z").chamfer(CH_BOT)
    outer = outer.faces(">Z").chamfer(CH_PART)
    base = outer.cut(rblk(IX0, IX1, IY0, IY1, IZ0, IZ1 + 20, R_IN))

    # pilotes: levantan el PCB por encima de las patas y lo atornillan
    for x, y in MOUNT:
        base = base.union(cyl(x, y, IZ0, 0.0, STAND_D))
        base = base.cut(cyl(x, y, -STAND_DEEP, 0.1, STAND_PILOT))

    # torres de tornillo de la tapa
    for x, y in BOSS:
        base = base.union(cyl(x, y, IZ0, IZ1, BOSS_D))
        base = base.cut(cyl(x, y, IZ1 - PILOT_DEP, IZ1 + 1, PILOT_D))

    # --- aberturas ---
    # salida del cable de electrodos, con avellanado hacia afuera
    base = base.cut(cq.Workplane("YZ").circle(CABLE_D / 2).extrude(WALL + 4)
                    .translate((OX0 - 2, CABLE_Y, CABLE_Z)))
    base = base.cut(cq.Workplane("YZ")
                    .circle(CABLE_D / 2 + 2.0).workplane(offset=2.0)
                    .circle(CABLE_D / 2).loft()
                    .translate((OX0, CABLE_Y, CABLE_Z)))

    # USB del NodeMCU (pared inferior, lado -Y), en su bahia
    usb_cz = (USB_Z0 + USB_Z1) / 2
    base = base.cut(bahia(USB_X, usb_cz, USB_W + 10, (USB_Z1 - USB_Z0) + 7, "Y0"))
    base = base.cut(blk(USB_X - USB_W / 2, USB_X + USB_W / 2,
                        OY0 - 2, IY0 + 2, USB_Z0, USB_Z1))

    # pulsador lateral (pared superior, lado +Y), en su bahia
    bw, bh = BTN_W + BTN_CLR, BTN_H + BTN_CLR
    btn_cz = BTN_Z0 + bh / 2
    base = base.cut(bahia(BTN_X, btn_cz, bw + 9, bh + 8, "Y1"))
    base = base.cut(blk(BTN_X - bw / 2, BTN_X + bw / 2,
                        IY1 - 2, OY1 + 2, BTN_Z0, BTN_Z0 + bh))
    return base


# ============================================================================
# TAPA
# ============================================================================
def build_lid():
    TOP = IZ1 + LIDT
    lid = rblk(OX0, OX1, OY0, OY1, IZ1, TOP, R_OUT)
    lid = lid.faces("<Z").chamfer(CH_PART)   # otra mitad de la ranura de sombra
    lid = lid.faces(">Z").chamfer(CH_TOP)    # bisel del canto superior

    # labio de centrado, con las esquinas siguiendo las del hueco de la base
    lip = (rblk(IX0 + 0.35, IX1 - 0.35, IY0 + 0.35, IY1 - 0.35,
                IZ1 - 1.5, IZ1, R_IN - 0.35)
           .cut(rblk(IX0 + 1.95, IX1 - 1.95, IY0 + 1.95, IY1 - 1.95,
                     IZ1 - 2, IZ1 + 1, R_IN - 1.95)))
    for x, y in BOSS:                     # el labio no pisa las torres
        lip = lip.cut(cyl(x, y, IZ1 - 2.0, IZ1, BOSS_D + 0.8))
    lid = lid.union(lip)

    # panel hundido: agrupa la marca y el LED en un solo elemento
    lid = lid.cut(rblk(PANEL_X0, PANEL_X1, PANEL_Y0, PANEL_Y1,
                       TOP - PANEL_DEEP, TOP + 1, PANEL_R))
    lid = lid.cut(cyl(LED_X, LED_Y, IZ1 - 1, TOP + 1, LED_D))

    # marca grabada, sobre el fondo del panel (MARCA = "" -> tapa lisa)
    if MARCA.strip():
        try:
            marca = (cq.Workplane("XY")
                     .text(MARCA, MARCA_H, 4.0, font="Arial",
                           halign="center", valign="center")
                     .translate((MARCA_XY[0], MARCA_XY[1],
                                 TOP - PANEL_DEEP - MARCA_DEEP)))
            lid = lid.cut(marca)
        except Exception as e:            # si falta la tipografia, seguimos
            print("  (aviso: no se pudo grabar la marca: %s)" % e)

    # tornillos al ras: paso libre mas caja para la cabeza
    for x, y in BOSS:
        lid = lid.cut(cyl(x, y, IZ1 - 3, TOP + 1, CLEAR_D))
        lid = lid.cut(cyl(x, y, TOP - CBORE_DEEP, TOP + 1, CBORE_D))
    return lid


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    for name, shape in [("carcasa_base", build_base()), ("carcasa_tapa", build_lid())]:
        cq.exporters.export(shape, os.path.join(here, name + ".stl"))
        cq.exporters.export(shape, os.path.join(here, name + ".step"))
        bb = shape.val().BoundingBox()
        print("%-14s %7.2f x %7.2f x %7.2f mm   %6.1f cm3"
              % (name, bb.xlen, bb.ylen, bb.zlen, shape.val().Volume() / 1000))

    print()
    print("Caja exterior            : %.1f x %.1f x %.1f mm"
          % (OX1 - OX0, OY1 - OY0, IZ1 + LIDT - OZ0))
    print("Libre sobre el PCB       : %.1f mm" % COMP_TOP)
    print("Libre bajo el PCB        : %.1f mm" % STAND_H)
    print("Hueco para la ficha      : %.1f mm (la ficha ocupa %.1f)"
          % (GAP_L + JACK_X, JACK_LEN))
    print("USB: del canto de la placa a la cara exterior : %.1f mm"
          % (GAP_Y + WALL))
