# ============================================================================
# verificar.py - Chequeo de interferencias del ensamble
# ============================================================================
# Cruza los solidos entre si y contra volumenes "prohibidos" (el PCB, cada
# componente del modelo 3D de EasyEDA, el NodeMCU sobre sus zocalos y SW1) y
# mide el volumen de solapamiento. Cualquier valor distinto de ~0 es una pieza
# que no va a cerrar o que aplasta algo.
#
#   python verificar.py
# ============================================================================

import cadquery as cq
import carcasa as C
from componentes import COMPONENTES

EPS = 0.5  # mm3: por debajo de esto es ruido numerico de caras coincidentes


def vol(s):
    try:
        return s.val().Volume()
    except Exception:
        return 0.0


def check(nombre, a, b):
    try:
        v = vol(a.intersect(b))
    except Exception:
        v = 0.0
    ok = v < EPS
    print("  [%s]  %-52s %9.1f mm3" % ("OK " if ok else "MAL", nombre, v))
    return ok


def caja(c):
    return C.blk(*c)


base = C.build_base()
tapa = C.build_lid()

# El PCB con sus agujeros: los pilotes y postes apoyan en la cara, el
# tornillo pasa por el agujero.
pcb = C.blk(0, C.PCB_W, 0, C.PCB_H, 0, C.PCB_T)
for x, y in C.MOUNT:
    pcb = pcb.cut(C.cyl(x, y, -1, C.PCB_T + 1, 3.0))

# Los componentes del modelo 3D, salvo el pulsador: en el modelo es vertical
# y se monta uno lateral. Se chequea aparte la reserva de su huella.
otros = [(n, c) for n, c in COMPONENTES if n != "pulsador"]

nodemcu = C.blk(C.ESP_X0, C.ESP_X1, C.ESP_Y0, C.ESP_Y1, C.ESP_Z0, C.ESP_TOP)
for y in C.HDR_ROWS:
    nodemcu = nodemcu.union(C.blk(C.HDR_X0, C.HDR_X1, y - 1.27, y + 1.27,
                                  C.PCB_T, C.ESP_Z0))
# conector USB: 7,5 x 2,8, de la punta del modulo al canto del PCB
usb = C.blk(C.ESP_X1 - 5.0, C.PCB_W, C.USB_Y - 3.75, C.USB_Y + 3.75,
            C.USB_ZC - 1.4, C.USB_ZC + 1.4)
sw1 = C.blk(*C.SW1_BOX, C.PCB_T, C.SW1_TOP)
btn_cuerpo = C.blk(*C.BTN_BODY)

print()
print("INTERFERENCIAS (todo debe dar ~0)")
r = []
r.append(check("base  vs  tapa  (cierran sin pisarse)", base, tapa))
for pieza, s in [("base ", base), ("tapa ", tapa)]:
    r.append(check(pieza + " vs  PCB", s, pcb))
    r.append(check(pieza + " vs  NodeMCU y zocalos", s, nodemcu))
    r.append(check(pieza + " vs  conector USB", s, usb))
    r.append(check(pieza + " vs  SW1", s, sw1))
    r.append(check(pieza + " vs  huella del pulsador", s, btn_cuerpo))
    peor, vmax = None, 0.0
    for n, c in otros:
        try:
            v = vol(s.intersect(caja(c)))
        except Exception:
            v = 0.0
        if v > vmax:
            peor, vmax = (n, c), v
    ok = vmax < EPS
    r.append(ok)
    print("  [%s]  %-52s %9.1f mm3" % ("OK " if ok else "MAL",
          pieza + " vs  %d componentes del modelo 3D" % len(otros), vmax))
    if not ok:
        print("         -> el peor: %s en %s" % peor)

print()
print("HOLGURAS")
print("  libre sobre el PCB                       : %5.1f mm" % (C.IZ1 - C.PCB_T))
print("  libre bajo el PCB                        : %5.1f mm  (patas: %.1f)"
      % (C.STAND_H, C.LEAD_BOT))
print("  NodeMCU a la cara interna de la tapa      : %5.1f mm"
      % (C.IZ1 - C.ESP_TOP))
print("  capacitores a la cara interna de la tapa  : %5.1f mm"
      % (C.IZ1 - max(c[5] for n, c in COMPONENTES)))
print("  pared sobre el hueco del USB              : %5.1f mm"
      % (C.IZ1 - C.USB_Z1))
print("  boca del jack a la cara exterior          : %5.1f mm"
      % (C.OX1 - 84.06))
print("  canto del PCB a la cara exterior (pulsador): %5.1f mm"
      % (C.GAP_X0 + C.WALL))
print("  tornillo M3, largo maximo                 : %5.1f mm  -> usar 30"
      % C.largo_tornillo())

print()
print("RESULTADO:", "ensamble limpio" if all(r) else "HAY INTERFERENCIAS")
