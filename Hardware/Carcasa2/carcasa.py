# ============================================================================
# carcasa.py - Carcasa 3D para la PCB 2 de LevodopaAssist
# ============================================================================
# Revision 2 (2026-12-29), sobre el Gerber del 2026-12-16 y una foto de la
# placa ARMADA (ver placa_real.py).
#
#   python carcasa.py          genera los STL y STEP
#   python verificar.py        chequea interferencias
#   python render.py           dibuja vistas.png
#
# Sistema de coordenadas: origen en la esquina inferior izquierda del PCB del
# Gerber (se resta 3,683 ; -45,296). Z=0 en la CARA INFERIOR del PCB.
#   X = 0         canto del pulsador      X = 83,2    canto del jack y el USB
#   Y = 0         canto del lado del jack Y = 101,3   canto del lado del USB
#
# QUE CAMBIO RESPECTO DE LA REVISION 1
#   - El pulsador es vertical y de panel: sale por la TAPA. Sobra del canto de
#     la placa, asi que la caja crece de ese lado (GAP_X0).
#   - El LED va alto y asoma por la tapa: ya no hace falta la chimenea.
#   - El NodeMCU esta soldado directo, sin zocalos: el USB baja 8 mm.
#   - Al lado del pulsador no entra un tornillo: esa esquina lleva un perno
#     guia y la tapa se atornilla en una torre junto a la pared.
#   - La pared se hunde en la esquina del jack para el codo de la ficha.
# ============================================================================

import math
import os
import sys
import cadquery as cq
import placa_real as P

# --- PCB (Gerber) -----------------------------------------------------------
PCB_W, PCB_H = 83.236, 101.303
PCB_T        = P.PCB_T
MOUNT = [(4.064, 2.624), (80.137, 98.636)]   # agujeros con tornillo pasante
PERNO = (3.937, 98.636)                      # agujero junto al pulsador

# --- Espesores y holguras ---------------------------------------------------
WALL   = 2.6
FLOOR  = 3.0
LIDT   = 3.0
GAP_X0 = 5.0      # la tuerca del pulsador sobresale ~3,5 mm del canto
GAP_X1 = 2.6      # el USB-C sobresale ~2 mm del canto
GAP_Y  = 1.5
STAND_H = 6.0     # luz bajo la placa: patas soldadas a mano
# Altura libre sobre la placa: 2 cm, pedido el 2026-12-29. La tapa pasa por encima
# de la tuerca (17,8) y por debajo del capuchon (23,1).
FREE_Z  = 20.0

# --- Terminacion ------------------------------------------------------------
R_IN, CH_BOT, CH_PART, CH_TOP = 4.0, 2.0, 1.0, 1.2
R_OUT      = R_IN + WALL
MARCA      = "LevodopaAssist"
MARCA_XY   = (43.0, 48.0)
MARCA_H    = 9.0
MARCA_DEEP = 0.6
# panel hundido que agrupa pulsador y LED
PANEL      = (-4.6, 20.5, 77.0, 101.5)
PANEL_R, PANEL_DEEP = 4.0, 0.8

# --- Pulsador y LED (tapa) --------------------------------------------------
# Los dos orificios cubren la posicion medida a mano y la del Gerber.
BTN_HOLE = 11.0   # redondo, centrado entre las dos; capuchon 6,4 y rosca 7
BTN_C    = tuple((a + b) / 2 for a, b in zip(P.BTN_XY, P.BTN_XY_GERBER))
LED_HOLE = 7.0    # ancho del ovalo que va de una posicion a la otra
LED_CONO = 9.0    # embocadura interior, guia el LED al cerrar

# --- Tornillos: 3 x M3 x 30 -------------------------------------------------
PILOT, CLEAR = 2.6, 3.4
CBORE_D, CBORE_DEEP = 6.2, 2.4
STAND_D  = 7.0
POST_D, POST_D2, POST_Z = 6.0, 9.0, 12.0     # fino abajo, ancho arriba
TORRE_XY = (-3.0, 70.0)
TORRE_D  = 5.6
APOYO_XY, APOYO_D = (80.5, 2.3), 4.5         # esquina del jack, sin agujero
JUEGO_Z  = 0.15   # los postes no llegan a tocar: la tapa asienta en la base

# --- Aberturas --------------------------------------------------------------
JACK_Y, JACK_Z = 8.3, P.FICHA_Z
JACK_SZ, JACK_R = 12.0, 3.0
# Rebaje de la esquina del jack: el codo de la ficha arranca a ~3,5 mm de la
# boca, asi que la pared exterior no puede pasar de X = JACK_X1.
JACK_X1  = 86.3   # cara exterior en el rebaje
JACK_X0  = 84.9   # cara interior en el rebaje
JACK_YM  = 16.5   # hasta donde llega el rebaje
JACK_ZR  = (-4.0, 12.0)

USB_Y    = 81.8
USB_W, USB_H = 15.0, 10.0

# SW1 queda encerrada (y encendida), igual que en las carcasas anteriores.
# Con True se abre una ranura en la tapa para moverla con una birome.
SW1_ACCESO = False
SW1_RANURA = (64.0, 81.0, 54.3, 62.3)

# --- Derivadas --------------------------------------------------------------
IX0, IX1 = -GAP_X0, PCB_W + GAP_X1
IY0, IY1 = -GAP_Y, PCB_H + GAP_Y
IZ0, IZ1 = -STAND_H, PCB_T + FREE_Z
OX0, OX1 = IX0 - WALL, IX1 + WALL
OY0, OY1 = IY0 - WALL, IY1 + WALL
OZ0, TOP = IZ0 - FLOOR, IZ1 + LIDT


def blk(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0,
                                  centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def cylx(y, z, x0, x1, d):
    return (cq.Workplane("YZ").circle(d / 2).extrude(x1 - x0)
            .translate((x0, y, z)))


def rblk(x0, x1, y0, y1, z0, z1, r):
    return blk(x0, x1, y0, y1, z0, z1).edges("|Z").fillet(r)


def ventana(cy, cz, w, h, r, x0, x1):
    return blk(x0, x1, cy - w / 2, cy + w / 2,
               cz - h / 2, cz + h / 2).edges("|X").fillet(r)


def ovalo(p, q, z, h, d, taper=0):
    """Prisma ovalado de ancho d que cubre los puntos p y q."""
    dx, dy = q[0] - p[0], q[1] - p[1]
    return (cq.Workplane("XY").slot2D(math.hypot(dx, dy) + d, d)
            .extrude(h, taper=taper)
            .rotate((0, 0, 0), (0, 0, 1), math.degrees(math.atan2(dy, dx)))
            .translate(((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, z)))


# ============================================================================
def build_base():
    outer = rblk(OX0, OX1, OY0, OY1, OZ0, IZ1, R_OUT)
    outer = outer.faces("<Z").chamfer(CH_BOT)
    outer = outer.faces(">Z").chamfer(CH_PART)
    hueco = rblk(IX0, IX1, IY0, IY1, IZ0, IZ1 + 20, R_IN)
    # la pared del jack se corre hacia adentro (hasta debajo del labio)
    hueco = hueco.cut(blk(JACK_X0, IX1 + 1, IY0 - 1, JACK_YM + 1.6,
                          IZ0 - 1, IZ1 - 2.0))
    # torre del tornillo junto a la pared izquierda, unida a ella
    tx, ty = TORRE_XY
    hueco = hueco.cut(cyl(tx, ty, IZ0 - 1, IZ1 + 21, TORRE_D)
                      .union(blk(IX0 - 1, tx, ty - TORRE_D / 2, ty + TORRE_D / 2,
                                 IZ0 - 1, IZ1 + 21)))
    base = outer.cut(hueco)

    for x, y in MOUNT:
        base = base.union(cyl(x, y, IZ0, 0, STAND_D))
        base = base.cut(cyl(x, y, OZ0 - 1, 0.1, PILOT))
    # torre: paso libre arriba y piloto abajo, para usar el mismo tornillo
    base = base.cut(cyl(tx, ty, OZ0 - 1, IZ1 + 1, PILOT))
    base = base.cut(cyl(tx, ty, 0, IZ1 + 1, CLEAR))
    # perno guia junto al pulsador (apoyo angosto: hay un pad a 4,3 mm)
    base = base.union(cyl(*PERNO, IZ0, 0, 5.4))
    base = base.union(cyl(*PERNO, -0.5, PCB_T + 1.2, 2.6))
    base = base.union(cyl(*APOYO_XY, IZ0, 0, APOYO_D))

    # esquina del jack: rebaje abierto hacia el costado por donde sale el cable
    base = base.cut(blk(JACK_X1, OX1 + 5, OY0 - 5, JACK_YM, *JACK_ZR)
                    .edges("|X").fillet(3.0))
    base = base.cut(ventana(JACK_Y, JACK_Z, JACK_SZ, JACK_SZ, JACK_R,
                            JACK_X0 - 1, OX1 + 1))
    base = base.cut(ventana(USB_Y, P.USB_ZC, USB_W, USB_H, 2.5,
                            IX1 - 1, OX1 + 1))
    return base


# ============================================================================
def build_lid(marca=True):
    lid = rblk(OX0, OX1, OY0, OY1, IZ1, TOP, R_OUT)
    lid = lid.faces("<Z").chamfer(CH_PART)
    lid = lid.faces(">Z").chamfer(CH_TOP)

    # labio de centrado, abierto en la torre y en el pulsador
    c = 0.35
    labio = (rblk(IX0 + c, IX1 - c, IY0 + c, IY1 - c, IZ1 - 1.5, IZ1, R_IN - c)
             .cut(rblk(IX0 + c + 1.6, IX1 - c - 1.6, IY0 + c + 1.6,
                       IY1 - c - 1.6, IZ1 - 2, IZ1 + 1, R_IN - c - 1.6)))
    tx, ty = TORRE_XY
    labio = labio.cut(blk(IX0 - 1, tx + TORRE_D / 2 + 0.5, ty - TORRE_D / 2 - 0.5,
                          ty + TORRE_D / 2 + 0.5, IZ1 - 3, IZ1))
    btn = (P.BTN_XY, P.BTN_XY_GERBER)
    labio = labio.cut(ovalo(*btn, IZ1 - 3, 3, 13.6))
    lid = lid.union(labio)

    # postes de los dos tornillos que cruzan la placa
    z0 = PCB_T + JUEGO_Z
    for x, y in MOUNT:
        post = cyl(x, y, z0, IZ1 + 0.5, POST_D).union(
            cyl(x, y, POST_Z, IZ1 + 0.5, POST_D2))
        lid = lid.union(post.intersect(
            blk(IX0 + c, IX1 - c, IY0 + c, IY1 - c, z0, IZ1 + 0.5)))
    lid = lid.union(cyl(*APOYO_XY, z0, IZ1 + 0.5, APOYO_D))
    # prensor de la esquina del pulsador: rodea el cuerpo y pisa la placa
    prensor = (blk(-0.5, 10.0, 95.4, IY1 - c, z0, IZ1 + 0.5)
               .cut(ovalo(*btn, 0, IZ1 + 2, 13.0))
               .cut(cyl(*PERNO, 0, PCB_T + 1.8, CLEAR)))
    lid = lid.union(prensor)

    # panel, pulsador y LED
    x0, x1, y0, y1 = PANEL
    lid = lid.cut(rblk(x0, x1, y0, y1, TOP - PANEL_DEEP, TOP + 1, PANEL_R))
    lid = lid.cut(cyl(*BTN_C, IZ1 - 1, TOP + 1, BTN_HOLE))
    led = (P.LED_XY, P.LED_XY_GERBER)
    lid = lid.cut(ovalo(*led, IZ1 - 1, LIDT + 2, LED_HOLE))
    lid = lid.cut(ovalo(*led, IZ1, (LED_CONO - LED_HOLE) / 2, LED_CONO, 45))
    if SW1_ACCESO:
        lid = lid.cut(rblk(*SW1_RANURA, IZ1 - 1, TOP + 1, 2.5))

    for x, y in MOUNT + [TORRE_XY]:
        lid = lid.cut(cyl(x, y, 0, TOP + 1, CLEAR))
        lid = lid.cut(cyl(x, y, TOP - CBORE_DEEP, TOP + 1, CBORE_D))

    # marca: se lee con los conectores hacia el usuario
    if marca and MARCA:
        t = (cq.Workplane("XY").text(MARCA, MARCA_H, 2.0, font="Arial",
                                     halign="center", valign="center")
             .rotate((0, 0, 0), (0, 0, 1), 90)
             .translate((*MARCA_XY, TOP - MARCA_DEEP)))
        lid = lid.cut(t)
    return lid


def exportar(nombre):
    s = {"base": build_base, "tapa": build_lid}[nombre]()
    here = os.path.dirname(os.path.abspath(__file__))
    ruta = os.path.join(here, "carcasa_" + nombre)
    cq.exporters.export(s, ruta + ".stl", tolerance=0.02, angularTolerance=0.15)
    cq.exporters.export(s, ruta + ".step")
    v = s.val()
    bb = v.BoundingBox()
    print("%-5s %.1f x %.1f x %.1f mm  %.1f cm3  solidos=%d valido=%s"
          % (nombre, bb.xlen, bb.ylen, bb.zlen, v.Volume() / 1000,
             len(s.solids().vals()), v.isValid()), flush=True)


if __name__ == "__main__":
    for n in (sys.argv[1:] or ["base", "tapa"]):      # se puede pedir una sola
        exportar(n)
    print("Caja exterior %.1f x %.1f x %.1f mm  (el capuchon asoma %.1f)"
          % (OX1 - OX0, OY1 - OY0, TOP - OZ0, P.BTN_CIL[-1][2] - TOP), flush=True)
