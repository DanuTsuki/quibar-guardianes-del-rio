"""Genera T_Pack_FamiliaPeces.png: meta del nivel 2 (devolver el pez a su familia).
Uso: python gen_icono_familia_peces.py  -> deja el PNG junto a este script (253x313, como T_Pack_Tarro)."""
import math, os
from PIL import Image, ImageDraw, ImageFilter

S = 4                      # supermuestreo
W, H = 253, 313
img = Image.new("RGBA", (W*S, H*S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
CONTORNO = (52, 30, 16, 255)

def pez(cx, cy, L, cuerpo, vientre, aleta, mirar=-1):
    """Pez caricatura de largo L centrado en (cx, cy); mirar=-1 mira a la izquierda."""
    cx, cy, L = cx*S, cy*S, L*S
    h = L*0.62
    o = max(3, int(L*0.06))
    # cola
    tx = cx - mirar*L*0.42
    cola = [(tx, cy), (tx - mirar*L*0.34, cy - h*0.55), (tx - mirar*L*0.26, cy), (tx - mirar*L*0.34, cy + h*0.55)]
    d.polygon(cola, fill=CONTORNO)
    ci = [(tx + mirar*o*0.3, cy), (tx - mirar*(L*0.34 - o*1.1), cy - h*0.55 + o*1.3), (tx - mirar*(L*0.26 - o*0.4), cy), (tx - mirar*(L*0.34 - o*1.1), cy + h*0.55 - o*1.3)]
    d.polygon(ci, fill=aleta)
    # aleta dorsal
    dx = cx + mirar*L*0.02
    dors = [(dx - L*0.2, cy - h*0.38), (dx + mirar*L*0.02 - L*0.02, cy - h*0.78), (dx + L*0.2, cy - h*0.36)]
    d.polygon(dors, fill=CONTORNO)
    dors_i = [(dx - L*0.2 + o*1.4, cy - h*0.4), (dx - L*0.02, cy - h*0.78 + o*1.5), (dx + L*0.2 - o*1.4, cy - h*0.38)]
    d.polygon(dors_i, fill=aleta)
    # cuerpo
    box = [cx - L*0.5, cy - h*0.5, cx + L*0.5, cy + h*0.5]
    d.ellipse(box, fill=CONTORNO)
    bi = [box[0]+o, box[1]+o, box[2]-o, box[3]-o]
    d.ellipse(bi, fill=cuerpo)
    # vientre
    d.chord([bi[0]+L*0.06, cy - h*0.05, bi[2]-L*0.06, bi[3]-o*0.4], 0, 180, fill=vientre)
    # brillo
    d.ellipse([cx - L*0.18, cy - h*0.34, cx + L*0.06, cy - h*0.2], fill=(255, 255, 255, 110))
    # rayas
    for k in (-0.05, 0.12):
        x = cx - mirar*L*k
        d.arc([x - L*0.08, cy - h*0.36, x + L*0.08, cy + h*0.36], (-70 if mirar < 0 else 110), (70 if mirar < 0 else 250), fill=CONTORNO, width=max(2, o//2))
    # ojo
    ex, ey, er = cx + mirar*L*0.28, cy - h*0.1, L*0.11
    d.ellipse([ex-er, ey-er, ex+er, ey+er], fill=CONTORNO)
    d.ellipse([ex-er+o*0.6, ey-er+o*0.6, ex+er-o*0.6, ey+er-o*0.6], fill=(255, 255, 255, 255))
    pr = er*0.5
    d.ellipse([ex+mirar*pr*0.5-pr, ey-pr*0.6, ex+mirar*pr*0.5+pr, ey+pr*1.4], fill=CONTORNO)
    d.ellipse([ex+mirar*pr*0.7-pr*0.35, ey-pr*0.3, ex+mirar*pr*0.7+pr*0.35, ey+pr*0.4], fill=(255, 255, 255, 255))
    # sonrisa
    mx = cx + mirar*L*0.4
    d.arc([mx - L*0.08, cy + h*0.02, mx + L*0.08, cy + h*0.2], 20 if mirar > 0 else 70, 110 if mirar > 0 else 160, fill=CONTORNO, width=max(2, o//2))

def corazon(cx, cy, r):
    cx, cy, r = cx*S, cy*S, r*S
    def forma(rr, col):
        d.ellipse([cx - rr*1.0, cy - rr*0.75, cx, cy + rr*0.25], fill=col)
        d.ellipse([cx, cy - rr*0.75, cx + rr*1.0, cy + rr*0.25], fill=col)
        d.polygon([(cx - rr*0.97, cy - rr*0.12), (cx + rr*0.97, cy - rr*0.12), (cx, cy + rr*1.0)], fill=col)
    forma(r, CONTORNO)
    forma(r*0.78, (226, 40, 52, 255))
    d.ellipse([cx - r*0.6, cy - r*0.5, cx - r*0.25, cy - r*0.2], fill=(255, 255, 255, 170))

# burbuja de agua de fondo (círculo turquesa con borde de madera oscura)
R = 118*S; C = (W*S/2, 182*S)
d.ellipse([C[0]-R, C[1]-R, C[0]+R, C[1]+R], fill=CONTORNO)
R2 = R - 9*S
d.ellipse([C[0]-R2, C[1]-R2, C[0]+R2, C[1]+R2], fill=(54, 170, 190, 255))
d.ellipse([C[0]-R2+14*S, C[1]-R2+10*S, C[0]+R2-40*S, C[1]+R2-70*S], fill=(110, 210, 222, 255))
for (bx, by, br) in ((60, 120, 7), (75, 100, 4), (200, 250, 6)):
    d.ellipse([bx*S-br*S, by*S-br*S, bx*S+br*S, by*S+br*S], outline=(230, 250, 255, 230), width=2*S)

# familia: dos adultos y dos crías, mirando hacia el centro
pez(150, 168, 120, (244, 150, 40, 255), (255, 222, 150, 255), (230, 96, 30, 255), mirar=-1)
pez(98, 222, 96, (250, 186, 60, 255), (255, 236, 170, 255), (236, 120, 40, 255), mirar=1)
pez(170, 246, 58, (255, 200, 80, 255), (255, 240, 190, 255), (240, 140, 50, 255), mirar=-1)
corazon(126, 52, 38)

img = img.resize((W, H), Image.LANCZOS)
salida = os.path.join(os.path.dirname(os.path.abspath(__file__)), "T_Pack_FamiliaPeces.png")
img.save(salida)
print(salida)
