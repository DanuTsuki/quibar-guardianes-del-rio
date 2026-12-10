"""Compone T_Sel_Tabla_N1/N2/N3.png: base de la tabla MEJORES PUNTAJES del selector (pack mejores_puntajes_quibar_ui.zip).
A 2x (880x1140): madera, placa verde del título, etiqueta del nivel (verde/azul/ámbar), 5 filas (la 1 dorada) con su caja
de puntaje, medallas 1..5 y hojas. Los textos los pone UQuibarTablaWidget encima; las constantes deben coincidir con el .cpp
(allí van a la mitad). Uso: python componer_tabla.py"""
import os
from PIL import Image

D = os.path.dirname(os.path.abspath(__file__))
def P(r):
    im = Image.open(os.path.join(D, r)).convert("RGBA")
    return im.crop(im.getbbox())

W, H = 880, 1140
PANEL_Y = 70
FILA_Y0, FILA_H, FILA_SEP, FILA_X, FILA_W = 252, 128, 24, 40, 800
CAJA_X, CAJA_W, CAJA_H = 520, 300, 100
MEDALLA_CX, MEDALLA = 112, 100

def nueve(im, w, h, m):
    out = Image.new("RGBA", (w, h)); sw, sh = im.size
    xs, ys = [0, m, sw - m, sw], [0, m, sh - m, sh]; dx, dy = [0, m, w - m, w], [0, m, h - m, h]
    for i in range(3):
        for j in range(3):
            out.paste(im.crop((xs[i], ys[j], xs[i+1], ys[j+1])).resize((dx[i+1]-dx[i], dy[j+1]-dy[j]), Image.LANCZOS), (dx[i], dy[j]))
    return out

def pegar(base, im, cx, cy, w=None, h=None):
    if w and not h: h = round(im.height * w / im.width)
    if h and not w: w = round(im.width * h / im.height)
    base.alpha_composite(im.resize((w, h), Image.LANCZOS), (round(cx - w / 2), round(cy - h / 2)))

ETIQUETAS = ["etiqueta_nivel_1_verde", "etiqueta_nivel_2_azul", "etiqueta_nivel_3_ambar"]
MEDALLAS = ["medalla_1_oro", "medalla_2_plata", "medalla_3_bronce", "medalla_4_verde", "medalla_5_verde"]
for n, etiqueta in enumerate(ETIQUETAS, start=1):
    c = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    c.alpha_composite(nueve(P("01_panel_y_encabezado/panel_puntajes_madera.png"), W - 20, H - PANEL_Y - 6, 70), (10, PANEL_Y))
    for i in range(5):
        y = FILA_Y0 + i * (FILA_H + FILA_SEP)
        fila = P("02_filas_y_cajas_puntaje/" + ("fila_puntaje_top1_dorada.png" if i == 0 else "fila_puntaje_normal.png"))
        c.alpha_composite(fila.resize((FILA_W, FILA_H), Image.LANCZOS), (FILA_X, y))
        caja = P("02_filas_y_cajas_puntaje/caja_puntaje_interior.png").resize((CAJA_W, CAJA_H), Image.LANCZOS)
        c.alpha_composite(caja, (CAJA_X, y + (FILA_H - CAJA_H) // 2))
        pegar(c, P(f"03_medallas_puestos/{MEDALLAS[i]}.png"), MEDALLA_CX, y + FILA_H / 2, h=MEDALLA)
    pegar(c, P("01_panel_y_encabezado/placa_titulo_verde.png"), W / 2, 92, w=700)
    pegar(c, P(f"01_panel_y_encabezado/{etiqueta}.png"), W / 2, 182, w=300)
    hojas = 130
    for f, x, y in (("sup_izq", -6, PANEL_Y - 26), ("sup_der", W - hojas + 6, PANEL_Y - 26),
                    ("inf_izq", -6, H - hojas), ("inf_der", W - hojas + 6, H - hojas)):
        im = P(f"05_decoracion_hojas/hojas_esquina_{f}.png").resize((hojas, hojas), Image.LANCZOS)
        c.alpha_composite(im, (max(0, x), y))
    c.save(os.path.join(D, f"T_Sel_Tabla_N{n}.png"))
print("ok")
