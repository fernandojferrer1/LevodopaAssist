# ============================================================================
# verificar.py - Chequeo de interferencias de la carcasa con la placa armada
# ============================================================================
# Cruza cada pieza con los volumenes medidos sobre la foto (placa_real.py), con
# los componentes del modelo de EasyEDA y con lo que se enchufa. Informa el
# volumen de choque (tiene que dar 0) y la distancia minima.
#
#   python verificar.py                 todo
#   python verificar.py base|tapa|cierre   una parte (se pueden correr a la par)
# ============================================================================
import sys
import carcasa as C
import placa_real as P
from componentes import COMPONENTES

ok_total = True


def check(nombre, pieza, obst, minimo=0.0):
    global ok_total
    a, b = pieza.val(), obst.val()
    v = a.intersect(b).Volume()
    d = 0.0 if v > 0.01 else a.distance(b)
    ok = v < 0.05 and d >= minimo - 1e-6
    ok_total &= ok
    print("  [%s] %-46s choque %7.2f mm3   luz %5.2f mm"
          % ("OK " if ok else "MAL", nombre, v, d), flush=True)


def pila(xy, cils):
    s = None
    for r, z0, z1 in cils:
        c = C.cyl(*xy, z0, z1, 2 * r)
        s = c if s is None else s.union(c)
    return s


def obstaculos():
    pcb = C.blk(0, C.PCB_W, 0, C.PCB_H, 0, C.PCB_T)
    for x, y in C.MOUNT + [C.PERNO]:
        pcb = pcb.cut(C.cyl(x, y, -1, 3, 3.0))
    yield "PCB", pcb, 0
    yield "pulsador, medido a mano", pila(P.BTN_XY, P.BTN_CIL), 0.5
    yield "pulsador, segun Gerber", pila(P.BTN_XY_GERBER, P.BTN_CIL), 0.5
    yield "LED, medido a mano", pila(P.LED_XY, [P.LED_CIL]), 0.4
    yield "LED, segun Gerber", pila(P.LED_XY_GERBER, [P.LED_CIL]), 0.4
    yield "NodeMCU", C.blk(*P.ESP).union(C.blk(*P.ESP_LATA)), 0.5
    yield "conector USB-C", C.blk(*P.USB), 0.4
    yield "SW1 con palanca", C.blk(*P.SW1).union(C.blk(*P.SW1_PAL)), 0.5
    yield "cable USB-C enchufado", C.blk(*P.CABLE_USB), 0.5
    ficha = C.cylx(P.FICHA_Y, P.FICHA_Z, *P.FICHA_X, 2 * P.FICHA_R)
    brazo = (C.cq.Workplane("XZ").circle(P.BRAZO_R).extrude(40)
             .translate((P.BRAZO_X, P.FICHA_Y, P.FICHA_Z)))
    yield "ficha acodada de electrodos", ficha.union(brazo), 0.5
    # el resto del modelo de EasyEDA; los capacitores, a su altura real
    s = None
    for n, (x0, x1, y0, y1, z0, z1) in COMPONENTES:
        if n in ("pulsador", "LED"):
            continue
        if "capacitor" in n:
            x0, x1, y0, y1, z1 = x0 - 1, x1 + 1, y0 - 1, y1 + 1, P.CAP_TOP
        b = C.blk(x0, x1, y0, y1, min(z0, -3.0), z1)   # patas de 3 mm
        s = b if s is None else s.add(b)
    yield "resto de los componentes", C.cq.Workplane(
        C.cq.Compound.makeCompound(s.vals())), 0.5


def piezas(que):
    # la marca grabada no toca nada y hace mucho mas lento el calculo
    pieza = C.build_base() if que == "base" else C.build_lid(marca=False)
    print(que.upper())
    for n, o, m in obstaculos():
        check(que + " / " + n, pieza, o, m)
    if que == "base":
        # la placa baja derecho: lo que sobresale del canto no puede engancharse
        for n, c in [("boca del jack", (82, 84.06, 5.0, 11.2, 1.6, 40)),
                     ("conector USB-C", (*P.USB[:5], 40)),
                     ("pulsador", (-3.5, 2, 86.8, 99.4, 4, 40))]:
            check("bajar la placa / " + n, pieza, C.blk(*c), 0.4)


def cierre():
    print("CIERRE")
    check("base / tapa", C.build_base(), C.build_lid(marca=False))
    zc = C.TOP - C.CBORE_DEEP
    print("  tornillo M3x30: punta en Z %.1f, piso exterior en Z %.1f, rosca %.1f mm"
          % (zc - 30, C.OZ0, 0 - (zc - 30)))
    sup = C.TOP - C.PANEL_DEEP
    print("  sobre el panel: capuchon %.1f, borde inferior del capuchon %.1f, LED %.1f mm"
          % (P.BTN_CIL[-1][2] - sup, P.BTN_CIL[-1][1] - sup, P.LED_CIL[2] - sup))
    print("  tuerca a la cara interna de la tapa %.1f mm" % (C.IZ1 - P.BTN_CIL[1][2]))


if __name__ == "__main__":
    for q in (sys.argv[1:] or ["base", "tapa", "cierre"]):
        cierre() if q == "cierre" else piezas(q)
    print("RESULTADO:", "limpio" if ok_total else "HAY PROBLEMAS", flush=True)
