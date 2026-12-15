# ============================================================================
# extraer_componentes.py - Cajas de los componentes a partir del OBJ de EasyEDA
# ============================================================================
# Lee el modelo 3D exportado por EasyEDA, separa la malla en piezas conexas y
# escribe componentes.py con la caja envolvente de cada componente, ya en el
# sistema de coordenadas de carcasa.py (mm, origen en la esquina inferior
# izquierda del PCB, Z=0 en la cara inferior). verificar.py y render.py usan
# esas cajas para chequear que nada de la carcasa toque un componente.
#
#   python extraer_componentes.py OBJ_PCB_LevodopaAssist_2.obj
#
# El OBJ viene en unidades de 10 mil (0,254 mm). La escala en X e Y se ajusta
# para que el contorno del modelo coincida con el del Gerber (83,236 x
# 101,303 mm). En Z la cara superior de la placa del modelo esta en 10.
# ============================================================================

import os
import sys
import numpy as np

PCB_W, PCB_H, PCB_T = 83.236, 101.303, 1.6
Z_TOP_OBJ = 10.0          # cara superior de la placa en el OBJ
U = 0.254                 # mm por unidad en Z


def leer(ruta):
    V, F = [], []
    for l in open(ruta):
        if l.startswith("v "):
            V.append([float(t) for t in l.split()[1:4]])
        elif l.startswith("f "):
            F.append([int(t.split("/")[0]) - 1 for t in l.split()[1:]])
    return np.array(V), F


def piezas(V, F):
    """Agrupa los vertices en piezas conexas (union-find sobre las caras)."""
    p = list(range(len(V)))

    def raiz(a):
        while p[a] != a:
            p[a] = p[p[a]]
            a = p[a]
        return a
    for f in F:
        r = raiz(f[0])
        for v in f[1:]:
            q = raiz(v)
            if q != r:
                p[q] = r
    grupos = {}
    for i in range(len(V)):
        grupos.setdefault(raiz(i), []).append(i)
    return [V[g] for g in grupos.values()]


def contiene(a, b, tol=1.0):
    """True si la planta de b cae dentro de la de a, con tolerancia."""
    return (b[0] >= a[0] - tol and b[1] <= a[1] + tol
            and b[2] >= a[2] - tol and b[3] <= a[3] + tol)


def nombre(c):
    x0, x1, y0, y1, z0, z1 = c
    dx, dy, alto = x1 - x0, y1 - y0, z1 - PCB_T
    if alto > 10 and abs(dx - dy) < 1:
        return "capacitor electrolitico"
    if alto > 10:
        return "pulsador"
    if alto > 8:
        return "LED"
    if x1 > PCB_W:
        return "jack CN2"
    if alto > 3.5:
        return "integrado DIP"
    return "diodo" if max(dx, dy) < 10 else "resistencia"


if __name__ == "__main__":
    V, F = leer(sys.argv[1])
    todas = piezas(V, F)
    # la placa es la pieza mas grande en planta y plana
    placa = max(todas, key=lambda b: np.ptp(b[:, 0]) * np.ptp(b[:, 1]))
    x0, y0 = placa[:, 0].min(), placa[:, 1].min()
    sx = PCB_W / np.ptp(placa[:, 0])
    sy = PCB_H / np.ptp(placa[:, 1])

    cajas = []
    for b in todas:
        if b is placa or len(b) < 8:
            continue
        c = [(b[:, 0].min() - x0) * sx, (b[:, 0].max() - x0) * sx,
             (b[:, 1].min() - y0) * sy, (b[:, 1].max() - y0) * sy,
             (b[:, 2].min() - Z_TOP_OBJ) * U + PCB_T,
             (b[:, 2].max() - Z_TOP_OBJ) * U + PCB_T]
        cajas.append(c)

    # las patas y el capuchon vienen como piezas sueltas: se funden con el
    # cuerpo del componente dentro del cual caen en planta
    cambio = True
    while cambio:
        cambio = False
        for i in range(len(cajas)):
            for j in range(i + 1, len(cajas)):
                if contiene(cajas[i], cajas[j]) or contiene(cajas[j], cajas[i]):
                    a, b = cajas[i], cajas.pop(j)
                    cajas[i] = [min(a[0], b[0]), max(a[1], b[1]),
                                min(a[2], b[2]), max(a[3], b[3]),
                                min(a[4], b[4]), max(a[5], b[5])]
                    cambio = True
                    break
            if cambio:
                break

    cajas.sort(key=lambda c: (-c[5], c[0]))
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "componentes.py")
    with open(out, "w", encoding="utf-8") as f:
        f.write("# Generado por extraer_componentes.py a partir de %s\n"
                % os.path.basename(sys.argv[1]))
        f.write("# Cajas envolventes (x0, x1, y0, y1, z0, z1) en mm, en el "
                "sistema de carcasa.py.\n")
        f.write("# El NodeMCU y SW1 no vienen en el modelo 3D: estan en "
                "carcasa.py.\n\nCOMPONENTES = [\n")
        for c in cajas:
            f.write("    (%-26s (%7.2f, %7.2f, %7.2f, %7.2f, %6.2f, %6.2f)),\n"
                    % ('"%s",' % nombre(c), *c))
        f.write("]\n")
    print("%d componentes -> %s" % (len(cajas), out))
