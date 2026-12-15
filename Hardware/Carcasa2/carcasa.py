# ============================================================================
# carcasa.py - Carcasa 3D para el PCB 2 de LevodopaAssist
# ============================================================================
# Revision 2026-10-26, sobre el Gerber y el modelo 3D de EasyEDA
#   Gerber_LevodopaAssist_PCB_LevodopaAssist_2_2026-10-26.zip
#   OBJ_PCB_LevodopaAssist_2_2026-10-26.zip
# Todas las cotas salen de esos archivos, salvo el NodeMCU y SW1, que no
# vienen en el modelo 3D (ver mas abajo).
#
# Modelo parametrico. Toda la geometria sale de las variables de abajo: para
# ajustar el calce despues de una impresion de prueba se cambia un numero y se
# vuelve a correr el script. No hace falta abrir ningun CAD.
#
#   python carcasa.py && python verificar.py && python render.py
#
# Sistema de coordenadas: origen en la esquina inferior izquierda del PCB,
# mirando la placa desde arriba con el pulsador arriba a la izquierda y el
# jack abajo a la derecha. Z=0 en la CARA INFERIOR del PCB. El PCB ocupa
# X 0..PCB_W, Y 0..PCB_H, Z 0..PCB_T. Las cotas del Gerber se pasan a este
# sistema restando la esquina del contorno (3,683 ; -45,296).
#
# QUE CAMBIO RESPECTO DE LA CARCASA DEL PCB 1 (Hardware/Carcasa)
#   - Placa nueva de 83,2 x 101,3 mm con 3 agujeros M3 (no 4 M2).
#   - Los tornillos de la tapa pasan por los agujeros del PCB y roscan en los
#     pilotes de la base: un solo juego de 3 tornillos sujeta tapa, placa y
#     base. No queda lugar para torres al costado de la placa.
#   - USB y jack salen los dos por la pared derecha.
#   - El pulsador sale por la pared izquierda, como en el PCB 1.
# ============================================================================

import os
import cadquery as cq

# --- PCB (Gerber) -----------------------------------------------------------
PCB_W, PCB_H = 83.236, 101.303   # contorno del Gerber
PCB_T        = 1.6

# Agujeros de montaje D3,0 (M3). Son 3: la esquina inferior derecha la ocupa
# el jack.
MOUNT = [(4.064, 2.624), (3.937, 98.636), (80.137, 98.636)]

# --- NodeMCU ESP32 (no viene en el modelo 3D) -------------------------------
# Tiras de pines del Gerber: filas en Y 70,07 y 92,93, de X 34,38 a 80,10.
# Va sobre zocalos hembra. Las alturas son las tipicas de esos componentes y
# hay que confirmarlas sobre la placa armada: de ellas depende el hueco del
# USB.
ESP_X0, ESP_X1 = 33.8, 81.8          # contorno de la serigrafia
ESP_Y0, ESP_Y1 = 69.3, 94.3
HDR_ROWS   = (70.071, 92.931)
HDR_X0, HDR_X1 = 33.1, 81.4
HDR_H      = 8.5                     # zocalo hembra
PIN_SPACER = 2.5                     # separador plastico de los pines macho
ESP_T      = 1.6                     # placa del modulo
ESP_SHIELD = 3.2                     # blindaje del ESP32-WROOM
ESP_Z0     = PCB_T + HDR_H + PIN_SPACER          # cara inferior del modulo
ESP_TOP    = ESP_Z0 + ESP_T + ESP_SHIELD          # lo mas alto de la placa

# --- SW1 (no viene en el modelo 3D) -----------------------------------------
# Queda encerrado, siempre encendido. Solo se reserva su volumen.
SW1_BOX = (67.3, 81.3, 45.8, 54.3)   # serigrafia
SW1_TOP = PCB_T + 10.0               # estimado: cuerpo mas palanca

# --- Alturas ----------------------------------------------------------------
# Lo mas alto es el NodeMCU: ESP_TOP queda a 15,8 mm sobre la placa. Los
# capacitores llegan a 11,5. El aire sobre el modulo es grande porque la pared
# tiene que pasar por arriba del hueco del USB (ver USB_Z1).
COMP_TOP  = ESP_TOP - PCB_T + 0.2    # altura libre sobre la cara superior
LEAD_BOT  = 1.9                      # patas bajo la placa, segun el modelo 3D
HEADROOM  = 5.2                      # aire entre lo mas alto y la tapa

# --- Espesores y holguras ---------------------------------------------------
WALL   = 2.6
FLOOR  = 2.6
LIDT   = 3.0                 # 3,0 y no 2,6: el canto lleva dos chaflanes
GAP_X0 = 1.5                 # izquierda: el pulsador asoma 0,75 del canto
GAP_X1 = 1.5                 # derecha: el jack asoma 0,82 del canto
GAP_Y  = 1.5                 # arriba y abajo

# --- Diseño -----------------------------------------------------------------
# El mismo lenguaje que la carcasa del PCB 1: esquinas blandas, chaflan
# inferior, ranura de sombra en la junta, panel hundido en la tapa y bahias
# alrededor de los conectores. El radio interno ya no puede ser grande: con
# 1,5 mm de holgura, la esquina del PCB choca contra un radio mayor de ~4,5.
R_IN       = 4.0
R_OUT      = R_IN + WALL         # pared de espesor constante en las esquinas
CH_BOT     = 2.0                 # < FLOOR, asi no llega al piso interior
CH_PART    = 1.0
CH_TOP     = 1.4
# panel hundido arriba a la izquierda: agrupa el LED y un tornillo
PANEL_X0, PANEL_X1 = -1.6, 20.0
PANEL_Y0, PANEL_Y1 = 76.0, 102.2
PANEL_R    = 4.0
PANEL_DEEP = 1.0
BAHIA_DEEP = 1.2
BAHIA_R    = 3.0
CBORE_D, CBORE_DEEP = 6.2, 1.6   # tornillos al ras
MARCA      = "LevodopaAssist"
MARCA_XY   = (41.1, 40.0)
MARCA_H    = 7.5
MARCA_DEEP = 0.6

# --- Pilotes de la base y postes de la tapa ---------------------------------
# Cada tornillo M3 entra por la tapa, pasa por un poste de la tapa que apoya
# sobre el PCB, cruza el agujero del PCB y rosca en el pilote de la base.
STAND_D     = 6.4
STAND_H     = LEAD_BOT + 2.1     # altura del pilote = luz bajo la placa
STAND_PILOT = 2.6                # piloto para M3 autorroscante (pasante)
POST_D      = 6.0                # poste de la tapa
CLEAR_D     = 3.4                # paso libre M3
# Esquina inferior derecha, sin agujero: un apoyo debajo y un prensor arriba
# para que la placa no flexione al enchufar el jack.
APOYO_XY    = (80.5, 2.3)
APOYO_D     = 4.5

# --- Aberturas --------------------------------------------------------------
# Jack de electrodos CN2: la ficha se enchufa desde afuera. La boca del jack
# (D5) sobresale 0,82 mm del canto y queda 0,68 mm adentro de la pared, asi
# que el cuerpo de la ficha tiene que meterse en la abertura: 11 x 11 alcanza
# para una ficha recta o acodada comun.
JACK_Y     = 8.1
JACK_Z     = PCB_T + 2.5             # eje, segun el modelo 3D
JACK_SZ    = 11.0
JACK_R     = 2.5

# USB del NodeMCU, pared derecha. Centrado en las tiras de pines y a 1,5 mm
# sobre la placa del modulo.
USB_Y      = (HDR_ROWS[0] + HDR_ROWS[1]) / 2
USB_ZC     = ESP_Z0 + ESP_T + 1.5
USB_W, USB_HT = 13.0, 10.0
USB_Z0, USB_Z1 = USB_ZC - USB_HT / 2, USB_ZC + USB_HT / 2

# LED2 D5,8 (modelo 3D). Ventana en la tapa con una chimenea que baja hasta
# casi la punta del LED: lleva la luz a la tapa y tapa la vista del interior.
LED_X, LED_Y = 14.14, 82.40
LED_TOP      = 10.30                 # punta del LED (Z absoluto)
LED_WIN      = 6.0
LED_TUBE_ID, LED_TUBE_OD = 6.6, 8.6

# Pulsador U3. En el modelo 3D es vertical (cuerpo de 5,3 x 8,2 que asoma
# 0,75 mm del canto izquierdo), pero se monta un switch lateral que acciona
# por el canto, como en el PCB 1: lleva un hueco en la pared izquierda, a la
# altura de la placa, centrado en la huella. Medida del PCB 1: 8 x 4 mm.
BTN_Y      = 92.41
BTN_BODY   = (-0.75, 5.10, 88.30, 96.80, PCB_T, PCB_T + 8.9)   # reserva
BTN_W      = 8.0
BTN_H      = 4.0
BTN_CLR    = 0.6                     # holgura de impresion
BTN_Z0     = PCB_T - 0.5             # arranca al ras de la cara de la placa

# --- Derivadas --------------------------------------------------------------
IX0, IX1 = -GAP_X0, PCB_W + GAP_X1
IY0, IY1 = -GAP_Y, PCB_H + GAP_Y
IZ0      = -STAND_H                         # cara superior del piso
IZ1      = PCB_T + COMP_TOP + HEADROOM      # cara interna de la tapa
OX0, OX1 = IX0 - WALL, IX1 + WALL
OY0, OY1 = IY0 - WALL, IY1 + WALL
OZ0      = IZ0 - FLOOR
TOP      = IZ1 + LIDT


def blk(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0,
                                  centered=False).translate((x0, y0, z0))


def cyl(x, y, z0, z1, d):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def rblk(x0, x1, y0, y1, z0, z1, r):
    """Prisma con las cuatro aristas verticales redondeadas."""
    s = blk(x0, x1, y0, y1, z0, z1)
    return s.edges("|Z").fillet(r) if r > 0.05 else s


def abertura_x(cy, cz, w, h, r, x0, x1):
    """Prisma que atraviesa una pared lateral (izquierda o derecha), con las
    aristas paralelas a X redondeadas."""
    p = blk(x0, x1, cy - w / 2, cy + w / 2, cz - h / 2, cz + h / 2)
    return p.edges("|X").fillet(r)


def bahia(cy, cz, w, h, pared="X1"):
    """Rebaje poco profundo alrededor de una abertura de pared lateral."""
    x0, x1 = ((OX1 - BAHIA_DEEP, OX1 + 1) if pared == "X1"
              else (OX0 - 1, OX0 + BAHIA_DEEP))
    return abertura_x(cy, cz, w, h, BAHIA_R, x0, x1)


# ============================================================================
# BASE
# ============================================================================
def build_base():
    # Cascara: los chaflanes se hacen sobre el solido macizo, antes de
    # vaciarlo, para que solo afecten el perfil exterior.
    outer = rblk(OX0, OX1, OY0, OY1, OZ0, IZ1, R_OUT)
    outer = outer.faces("<Z").chamfer(CH_BOT)
    outer = outer.faces(">Z").chamfer(CH_PART)
    base = outer.cut(rblk(IX0, IX1, IY0, IY1, IZ0, IZ1 + 20, R_IN))

    # pilotes: levantan el PCB por encima de las patas; el tornillo de la
    # tapa rosca aca. El piloto atraviesa el piso.
    for x, y in MOUNT:
        base = base.union(cyl(x, y, IZ0, 0.0, STAND_D))
        base = base.cut(cyl(x, y, OZ0 - 1, 0.1, STAND_PILOT))
    base = base.union(cyl(*APOYO_XY, IZ0, 0.0, APOYO_D))

    # --- aberturas de la pared derecha, cada una en su bahia ---
    base = base.cut(bahia(JACK_Y, JACK_Z, JACK_SZ + 8, JACK_SZ + 8))
    base = base.cut(abertura_x(JACK_Y, JACK_Z, JACK_SZ, JACK_SZ, JACK_R,
                               IX1 - 1, OX1 + 1))
    base = base.cut(bahia(USB_Y, USB_ZC, USB_W + 8, USB_HT + 2.5))
    base = base.cut(abertura_x(USB_Y, USB_ZC, USB_W, USB_HT, 2.0,
                               IX1 - 1, OX1 + 1))

    # pulsador lateral, pared izquierda. La bahia es mas angosta que las de
    # la derecha porque el hueco queda cerca de la esquina redondeada.
    bw, bh = BTN_W + BTN_CLR, BTN_H + BTN_CLR
    btn_cz = BTN_Z0 + bh / 2
    base = base.cut(bahia(BTN_Y, btn_cz, bw + 4, bh + 6, "X0"))
    base = base.cut(abertura_x(BTN_Y, btn_cz, bw, bh, 1.0, OX0 - 1, IX0 + 1))
    return base


# ============================================================================
# TAPA
# ============================================================================
def build_lid():
    lid = rblk(OX0, OX1, OY0, OY1, IZ1, TOP, R_OUT)
    lid = lid.faces("<Z").chamfer(CH_PART)   # otra mitad de la ranura de sombra
    lid = lid.faces(">Z").chamfer(CH_TOP)    # bisel del canto superior

    # labio de centrado, con las esquinas siguiendo las del hueco de la base
    lid = lid.union(
        rblk(IX0 + 0.35, IX1 - 0.35, IY0 + 0.35, IY1 - 0.35,
             IZ1 - 1.5, IZ1, R_IN - 0.35)
        .cut(rblk(IX0 + 1.95, IX1 - 1.95, IY0 + 1.95, IY1 - 1.95,
                  IZ1 - 2, IZ1 + 1, R_IN - 1.95)))

    # postes que bajan hasta el PCB alrededor de cada tornillo
    for x, y in MOUNT:
        lid = lid.union(cyl(x, y, PCB_T, IZ1, POST_D))
    # El poste de arriba a la izquierda tiene el pulsador al lado: por debajo
    # de la altura del cuerpo pierde la parte que lo tocaria.
    x0, x1, y0, y1, z0, z1 = BTN_BODY
    lid = lid.cut(blk(x0 - 0.4, x1 + 0.4, y0 - 0.4, y1 + 0.4, z0 - 1, z1 + 0.8))
    lid = lid.union(cyl(*APOYO_XY, PCB_T, IZ1, APOYO_D))      # prensor

    # chimenea del LED
    lid = lid.union(cyl(LED_X, LED_Y, LED_TOP + 0.8, IZ1, LED_TUBE_OD))
    # nada de lo que baja de la tapa puede invadir la pared de la base
    interior = rblk(IX0 + 0.35, IX1 - 0.35, IY0 + 0.35, IY1 - 0.35,
                    IZ0, IZ1 + 0.01, R_IN - 0.35)
    lid = lid.cut(blk(OX0 - 1, OX1 + 1, OY0 - 1, OY1 + 1, IZ0, IZ1 - 0.01)
                  .cut(interior))

    # panel hundido: agrupa el LED y el tornillo de esa esquina
    lid = lid.cut(rblk(PANEL_X0, PANEL_X1, PANEL_Y0, PANEL_Y1,
                       TOP - PANEL_DEEP, TOP + 1, PANEL_R))
    lid = lid.cut(cyl(LED_X, LED_Y, IZ1 - 1, TOP + 1, LED_WIN))
    lid = lid.cut(cyl(LED_X, LED_Y, LED_TOP, IZ1 - 0.6, LED_TUBE_ID))

    # marca grabada (MARCA = "" -> tapa lisa)
    if MARCA.strip():
        try:
            marca = (cq.Workplane("XY")
                     .text(MARCA, MARCA_H, 4.0, font="Arial",
                           halign="center", valign="center")
                     .translate((MARCA_XY[0], MARCA_XY[1], TOP - MARCA_DEEP)))
            lid = lid.cut(marca)
        except Exception as e:            # si falta la tipografia, seguimos
            print("  (aviso: no se pudo grabar la marca: %s)" % e)

    # tornillos al ras: paso libre por el poste mas caja para la cabeza
    for x, y in MOUNT:
        cara = TOP - PANEL_DEEP if PANEL_X0 < x < PANEL_X1 and PANEL_Y0 < y < PANEL_Y1 else TOP
        lid = lid.cut(cyl(x, y, PCB_T - 1, TOP + 1, CLEAR_D))
        lid = lid.cut(cyl(x, y, cara - CBORE_DEEP, TOP + 1, CBORE_D))
    return lid


# Tornillo: de la caja de la cabeza hasta 0,5 mm antes de la cara inferior.
def largo_tornillo():
    return (TOP - CBORE_DEEP) - (OZ0 + 0.5)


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
          % (OX1 - OX0, OY1 - OY0, TOP - OZ0))
    print("Libre sobre el PCB       : %.1f mm" % (IZ1 - PCB_T))
    print("Libre bajo el PCB        : %.1f mm" % STAND_H)
    print("Tornillos M3             : 3, largo maximo %.1f mm" % largo_tornillo())
    print("Pulsador: del canto del PCB a la cara exterior : %.1f mm"
          % (GAP_X0 + WALL))
