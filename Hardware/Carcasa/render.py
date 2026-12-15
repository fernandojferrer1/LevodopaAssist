# ============================================================================
# render.py - Vistas sombreadas de las piezas, para revisarlas sin abrir un CAD
# ============================================================================
# Lee los STL que genera carcasa.py y los dibuja con proyeccion ortografica y
# sombreado simple (algoritmo del pintor). No hace falta ningun visor 3D.
#
#   python render.py
# ============================================================================

import os
import struct
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.collections import PolyCollection

HERE = os.path.dirname(os.path.abspath(__file__))


def leer_stl(ruta):
    """Devuelve (n_triangulos, 3, 3) con los vertices. Soporta STL binario."""
    with open(ruta, "rb") as f:
        f.read(80)
        n = struct.unpack("<I", f.read(4))[0]
        data = np.frombuffer(f.read(n * 50), dtype=np.uint8)
    data = data.reshape(n, 50)
    v = data[:, 12:48].copy().view("<f4").reshape(n, 3, 3)
    return np.asarray(v, dtype=float)


def camara(azim_deg, elev_deg):
    """Base ortonormal (derecha, arriba, hacia_el_ojo) para la vista pedida."""
    a, e = np.radians(azim_deg), np.radians(elev_deg)
    ojo = np.array([np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)])
    der = np.cross(np.array([0.0, 0.0, 1.0]), ojo)
    der /= np.linalg.norm(der)
    arr = np.cross(ojo, der)
    return der, arr, ojo


def caja(x0, x1, y0, y1, z0, z1):
    """Malla de un prisma recto, para representar el PCB en el despiece."""
    v = np.array([[x0, y0, z0], [x1, y0, z0], [x1, y1, z0], [x0, y1, z0],
                  [x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]])
    f = [(0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7), (0, 1, 5), (0, 5, 4),
         (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7)]
    return v[np.array(f)]


def subdividir(tris, maxlen=6.0, pasos=5):
    """Parte los triangulos grandes en cuatro hasta que ninguno supere maxlen.

    El dibujo usa el algoritmo del pintor (ordenar por profundidad y pintar de
    atras hacia adelante). Ese metodo falla cuando un triangulo es mucho mas
    grande que los demas: una cara plana entera se ordena por su centroide y
    termina tapando -o dejando ver- cosas que no corresponden. Igualando el
    tamano de los triangulos el orden se vuelve fiable.
    """
    for _ in range(pasos):
        e = np.stack([np.linalg.norm(tris[:, 1] - tris[:, 0], axis=1),
                      np.linalg.norm(tris[:, 2] - tris[:, 1], axis=1),
                      np.linalg.norm(tris[:, 0] - tris[:, 2], axis=1)],
                     axis=1).max(axis=1)
        grandes = e > maxlen
        if not grandes.any():
            break
        T = tris[grandes]
        a, b, c = T[:, 0], T[:, 1], T[:, 2]
        ab, bc, ca = (a + b) / 2, (b + c) / 2, (c + a) / 2
        tris = np.concatenate([
            tris[~grandes],
            np.stack([a, ab, ca], axis=1),
            np.stack([ab, b, bc], axis=1),
            np.stack([ca, bc, c], axis=1),
            np.stack([ab, bc, ca], axis=1)])
    return tris


def dibujar(ax, piezas, azim, elev):
    """piezas: lista de (triangulos, color RGB). Se ordenan todas juntas."""
    der, arr, ojo = camara(azim, elev)

    piezas = [(subdividir(t), c) for t, c in piezas]
    tris = np.concatenate([p[0] for p in piezas])
    base_col = np.concatenate([np.repeat(np.array(p[1])[None, :], len(p[0]), 0)
                               for p in piezas])

    # normales y descarte de caras que miran para el otro lado
    n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    ln = np.linalg.norm(n, axis=1)
    ok = ln > 1e-12
    tris, n, ln, base_col = tris[ok], n[ok], ln[ok], base_col[ok]
    n = n / ln[:, None]
    visible = (n @ ojo) > 0
    tris, n, base_col = tris[visible], n[visible], base_col[visible]

    # luz principal desde arriba a la izquierda del observador, mas relleno
    luz = ojo * 0.55 + arr * 0.55 - der * 0.35
    luz /= np.linalg.norm(luz)
    relleno = ojo * 0.8 - arr * 0.3
    relleno /= np.linalg.norm(relleno)
    intens = (np.clip(n @ luz, 0, 1) * 0.48
              + np.clip(n @ relleno, 0, 1) * 0.22 + 0.40)
    caras = base_col * intens[:, None]

    # proyeccion ortografica y orden por profundidad
    xy = np.stack([tris @ der, tris @ arr], axis=-1)
    prof = (tris.mean(axis=1)) @ ojo
    orden = np.argsort(prof)

    # El borde va del mismo color que la cara: cierra las costuras de
    # antialiasing entre poligonos sin dibujar la malla. Los cantos reales
    # aparecen igual, por el cambio de sombreado entre caras.
    col = np.clip(caras[orden], 0, 1)
    pc = PolyCollection(xy[orden], facecolors=col, edgecolors=col,
                        linewidths=0.3)
    ax.add_collection(pc)
    ax.set_xlim(xy[..., 0].min() - 3, xy[..., 0].max() + 3)
    ax.set_ylim(xy[..., 1].min() - 3, xy[..., 1].max() + 3)
    ax.set_aspect("equal")
    ax.axis("off")


GRIS  = (0.66, 0.71, 0.78)
VERDE = (0.20, 0.52, 0.32)
NARAN = (0.85, 0.50, 0.18)

if __name__ == "__main__":
    import carcasa as C

    base = leer_stl(os.path.join(HERE, "carcasa_base.stl"))
    tapa = leer_stl(os.path.join(HERE, "carcasa_tapa.stl"))
    pcb = caja(0, C.PCB_W, 0, C.PCB_H, 0, C.PCB_T)
    # volumen que ocupa la ficha acodada, para ver el espacio reservado
    ficha = caja(C.JACK_X - C.JACK_LEN, C.JACK_X, C.JACK_Y - C.JACK_W / 2, C.JACK_Y + C.JACK_W / 2,
                 C.PCB_T, C.PCB_T + C.JACK_TALL)
    print(f"base {len(base)} tri / tapa {len(tapa)} tri")

    fig, axes = plt.subplots(4, 1, figsize=(15, 22), facecolor="white")

    # cerrada y en angulo bajo: es donde se lee la silueta y la junta
    dibujar(axes[0], [(base, GRIS), (tapa, GRIS)], -118, 17)
    axes[0].set_title("Cerrada - esquinas de R10, chaflan inferior y ranura "
                      "de sombra en la junta",
                      fontsize=14, weight="bold", color="#222", pad=6)

    # tapa desde arriba: canal de estado, LED y marca grabada
    dibujar(axes[1], [(tapa, GRIS)], -100, 62)
    axes[1].set_title("Tapa desde arriba - panel hundido con la marca grabada "
                      "y el LED, y tornillos al ras",
                      fontsize=14, weight="bold", color="#222", pad=6)

    dibujar(axes[2], [(base, GRIS)], -122, 34)
    axes[2].set_title("Base - 4 pilotes para el PCB, torres de tapa, salida "
                      "de cable avellanada y bahias de USB y pulsador",
                      fontsize=14, weight="bold", color="#222", pad=6)

    # despiece: la tapa levantada y el PCB a media altura
    dz_pcb, dz_tapa = 34.0, 78.0
    dibujar(axes[3], [
        (base, GRIS),
        (pcb + np.array([0, 0, dz_pcb]), VERDE),
        (ficha + np.array([0, 0, dz_pcb]), NARAN),
        (tapa + np.array([0, 0, dz_tapa]), GRIS),
    ], -122, 26)
    axes[3].set_title("Despiece - el PCB (verde) se atornilla sobre los "
                      "pilotes; en naranja, el espacio de la ficha acodada",
                      fontsize=14, weight="bold", color="#222", pad=6)

    fig.tight_layout()
    out = os.path.join(HERE, "vistas.png")
    fig.savefig(out, dpi=110, facecolor="white", bbox_inches="tight")
    print("->", out)
