# ============================================================================
# placa_real.py - Volumenes de la PCB 2 tal como quedo armada
# ============================================================================
# El modelo 3D de EasyEDA (componentes.py) no coincide con la placa armada en
# lo que mas importa: pulsador, LED, NodeMCU y SW1. Estas cotas salen de una
# foto de la placa: se calibro la camara con el contorno, los agujeros y la
# serigrafia del Gerber del 2026-12-16 y se midio cada pieza sobre la imagen.
# Error estimado: +-1 mm (algo mas en lo que esta inclinado).
#
# Mismo sistema que carcasa.py: Z=0 en la cara INFERIOR del PCB, asi que
# "sobre la placa" = Z - 1,6.
# ============================================================================

PCB_T = 1.6

# --- Pulsador U3: vertical, de panel, con rosca, tuerca y arandela ----------
# Medido a mano (2026-12-29): centro a 5,0 mm del centro del agujero de montaje
# (3,94 ; 98,64), en la direccion de los pads. El Gerber lo pone a 6,6 mm; la
# tapa admite las dos posiciones.
BTN_XY        = (2.50, 93.85)
BTN_XY_GERBER = (2.03, 92.30)
BTN_CIL  = [                    # (radio, z0, z1)
    (4.5, PCB_T + 2.6,  PCB_T + 10.4),   # cuerpo negro
    (5.5, PCB_T + 10.4, PCB_T + 17.8),   # arandela y tuerca (entre vertices)
    (3.5, PCB_T + 17.8, PCB_T + 23.1),   # rosca M7 y vastago
    (3.2, PCB_T + 23.1, PCB_T + 27.4),   # capuchon rojo
]

# --- LED2: RGB de 5 mm montado alto, sobre sus patas ------------------------
# Medido a mano (2026-12-29): centro a 12,4 mm (a lo largo de Y) y 7,0 mm (a lo
# largo de X) del mismo agujero. Los pads del Gerber estan a 16,1 y 10,3: el
# LED esta inclinado sobre sus patas. Con esa inclinacion, la foto da la punta
# a 21,4 mm de la placa.
LED_XY        = (10.94, 86.24)
LED_XY_GERBER = (14.24, 82.50)
LED_CIL  = (2.9, PCB_T + 11.5, PCB_T + 21.4)

# --- NodeMCU ESP32 (HW-395, USB-C), soldado directo: SIN zocalos ------------
ESP      = (32.0, 83.5, 68.5, 94.4, PCB_T, PCB_T + 4.1)       # tira y placa
ESP_LATA = (35.0, 60.0, 70.0, 93.0, PCB_T + 4.1, PCB_T + 7.4) # blindaje
USB      = (78.0, 85.4, 77.0, 86.5, PCB_T + 4.1, PCB_T + 7.3) # conector
USB_ZC   = PCB_T + 5.6                                        # eje

# --- SW1: deslizante de panel, parada sobre sus pads ------------------------
SW1      = (61.0, 83.9, 55.3, 61.8, PCB_T, PCB_T + 8.8)       # cuerpo y brida
SW1_PAL  = (68.5, 76.5, 55.6, 61.0, PCB_T + 8.8, PCB_T + 14.5)# palanca

# --- Capacitores: el mas alto (C5) llega a 13,6 sobre la placa --------------
CAP_TOP  = PCB_T + 14.0

# --- Lo que se enchufa ------------------------------------------------------
# cable USB-C: plastico de 11 x 7, arranca en la boca del conector
CABLE_USB = (85.4, 110.0, 76.2, 87.7, USB_ZC - 3.5, USB_ZC + 3.5)
# ficha acodada de electrodos: cilindro a lo largo de X y brazo hacia -Y
FICHA_Y, FICHA_Z = 8.3, PCB_T + 2.5
FICHA_R          = 4.3
FICHA_X          = (84.1, 95.5)
BRAZO_R, BRAZO_X = 4.0, 91.5       # el brazo ocupa X 87,5..95,5
