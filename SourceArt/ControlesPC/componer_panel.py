"""Compone T_Sel_ControlesPC.png: panel "CONTROLES" del selector cuando se juega con teclado.
Base (madera, placa verde, 4 filas, teclas y hojas) a 2x (1040x1000); los textos (CONTROLES, MOVER...) los pone
UQuibarControlesWidget encima. Piezas del pack controles_quibar_ui.zip en las subcarpetas de esta.
Uso: python componer_panel.py -> deja el PNG junto al script.  Las constantes FILA_* deben coincidir con el .cpp."""
import os
from PIL import Image

D = os.path.dirname(os.path.abspath(__file__))
def P(r):
    im = Image.open(os.path.join(D, r)).convert("RGBA")
    return im.crop(im.getbbox())

W, H = 1040, 1000
PANEL_Y = 70                      # la placa del título sobresale por arriba
FILA_Y0, FILA_H, FILA_SEP = 196, 172, 24
TECLA_CX = 250                    # centro de la columna de teclas

def nueve(im, w, h, m):
    """Escala con 9 cortes (bordes de m px sin deformar)."""
    out = Image.new("RGBA", (w, h))
    sw, sh = im.size
    xs, ys = [0, m, sw - m, sw], [0, m, sh - m, sh]
    dx, dy = [0, m, w - m, w], [0, m, h - m, h]
    for i in range(3):
        for j in range(3):
            pz = im.crop((xs[i], ys[j], xs[i+1], ys[j+1])).resize((dx[i+1]-dx[i], dy[j+1]-dy[j]), Image.LANCZOS)
            out.paste(pz, (dx[i], dy[j]))
    return out

def pegar(base, im, cx, cy, w=None, h=None):
    if w and not h: h = round(im.height * w / im.width)
    if h and not w: w = round(im.width * h / im.height)
    im = im.resize((w, h), Image.LANCZOS)
    base.alpha_composite(im, (round(cx - w/2), round(cy - h/2)))

lienzo = Image.new("RGBA", (W, H), (0, 0, 0, 0))
lienzo.alpha_composite(nueve(P("01_panel/panel_fondo_madera.png"), W - 40, H - PANEL_Y - 10, 70), (20, PANEL_Y))
barra = P("01_panel/barra_fila_slot.png")
teclas = [("04_teclas_completas/tecla_flechas_cluster.png", 128, None),
          ("04_teclas_completas/tecla_espacio.png", None, 250),
          ("04_teclas_completas/tecla_esc.png", 104, None),
          ("04_teclas_completas/tecla_tab.png", 104, None)]
for i, (f, h, w) in enumerate(teclas):
    y = FILA_Y0 + i * (FILA_H + FILA_SEP)
    lienzo.alpha_composite(barra.resize((W - 140, FILA_H), Image.LANCZOS), (70, y))
    pegar(lienzo, P(f), TECLA_CX, y + FILA_H / 2, w=w, h=h)
pegar(lienzo, P("01_panel/placa_titulo_verde.png"), W / 2, 82, w=760)
hojas = 170
for f, x, y in (("sup_izq", 0, PANEL_Y - 40), ("sup_der", W - hojas, PANEL_Y - 40),
                ("inf_izq", 0, H - hojas + 10), ("inf_der", W - hojas, H - hojas + 10)):
    im = P(f"05_decoracion_hojas/hojas_esquina_{f}.png").resize((hojas, hojas), Image.LANCZOS)
    lienzo.alpha_composite(im, (x, min(y, H - hojas)))
lienzo.save(os.path.join(D, "T_Sel_ControlesPC.png"))
print("ok")
