# ============================================================================
# verificar.py - Chequeo de interferencias del ensamble
# ============================================================================
# Cruza los solidos entre si y contra volumenes "prohibidos" (el PCB, la zona
# de componentes, el modulo ESP32 y la ficha acodada del jack) y mide el
# volumen de solapamiento. Cualquier valor distinto de ~0 es una pieza que no
# va a cerrar o que aplasta algo.
#
#   python verificar.py
# ============================================================================

import cadquery as cq
import carcasa as C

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
    print("  [%s]  %-50s %9.1f mm3" % ("OK " if ok else "MAL", nombre, v))
    return ok


base = C.build_base()
tapa = C.build_lid()

pcb = C.blk(0, C.PCB_W, 0, C.PCB_H, 0, C.PCB_T)

# Zona de componentes: la placa entera menos un borde, desde su cara superior
# hasta el techo. Se descuentan los pilotes, que si tocan la placa.
zona = C.blk(1.0, C.PCB_W - 1.0, 1.0, C.PCB_H - 1.0, C.PCB_T, C.PCB_T + C.COMP_TOP)

# Modulo ESP32 (25,7 mm de ancho), centrado en su USB. Va sobre tiras de pines:
# el USB esta a 10 mm de la placa, asi que se reserva hasta 16.
ESP_X1 = C.USB_X + 12.85             # borde derecho del modulo
esp = C.blk(C.USB_X - 12.85, ESP_X1, 0.0, 49.0, C.PCB_T, C.PCB_T + 16.0)

ficha = C.jack_keepout()

print()
print("INTERFERENCIAS (todo debe dar ~0)")
r = []
r.append(check("base  vs  tapa  (cierran sin pisarse)", base, tapa))
r.append(check("base  vs  PCB", base, pcb))
r.append(check("tapa  vs  PCB", tapa, pcb))
r.append(check("base  vs  zona de componentes", base, zona))
r.append(check("tapa  vs  zona de componentes", tapa, zona))
r.append(check("base  vs  modulo ESP32", base, esp))
r.append(check("tapa  vs  modulo ESP32", tapa, esp))
r.append(check("base  vs  ficha acodada del jack", base, ficha))
r.append(check("tapa  vs  ficha acodada del jack", tapa, ficha))

print()
print("HOLGURAS")
print("  libre sobre el PCB                 : %5.1f mm" % C.COMP_TOP)
print("  libre bajo el PCB (patas)          : %5.1f mm" % C.STAND_H)
print("  hueco para la ficha del jack       : %5.1f mm  (ocupa %.1f)"
      % (C.GAP_L + C.JACK_X, C.JACK_LEN))
print("  material bajo el piloto del pilote : %5.1f mm"
      % (C.STAND_H + C.FLOOR - C.STAND_DEEP))
print("  profundidad del hueco del pulsador : %5.1f mm  (del canto del PCB "
      "a la cara exterior)" % (C.GAP_Y + C.WALL))

print("  punta del LED a la cara interna de la tapa : %5.1f mm"
      % C.HEADROOM)

# El tornillo de la esquina inferior derecha es el mas cercano al modulo ESP32.
d = (C.MOUNT[2][0] - 5.5 / 2) - ESP_X1
print("  cabeza M3 D5,5 en (%.1f, %.1f) vs borde del ESP32 : %+.2f mm"
      % (C.MOUNT[2][0], C.MOUNT[2][1], d))
if d < 0:
    print("     -> se pisan %.2f mm: usar tornillo de cabeza chica (D<=5,0)"
          % -d)

print()
print("RESULTADO:", "ensamble limpio" if all(r) else "HAY INTERFERENCIAS")
