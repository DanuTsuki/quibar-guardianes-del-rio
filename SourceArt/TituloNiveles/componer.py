"""Compone el letrero del selector (T_Sel_Banner_v4, 1960x276) y las tarjetas de nivel (T_Sel_TarjetaN1..3_v5, 1520x656)
con el pack titulo_y_niveles_quibar_ui.zip. Mismas proporciones que las texturas anteriores (980x138 y 760x328), así
WBP_SelectorHUD no cambia de diseño. El texto va horneado con Roboto Bold (la fuente de la interfaz).
Uso: python componer.py   -> PNG junto al script."""
import os
from PIL import Image, ImageDraw, ImageFont

D = os.path.dirname(os.path.abspath(__file__))
FUENTE = r"C:\Program Files\Epic Games\UE_5.8\Engine\Content\Slate\Fonts\Roboto-Bold.ttf"
DORADO, BORDE = (247, 209, 84), (58, 32, 12)
CREMA, SOMBRA = (255, 244, 220), (46, 24, 8)

def P(r):
    im = Image.open(os.path.join(D, r)).convert("RGBA")
    return im.crop(im.getbbox())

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
    return w, h

def fuente(t): return ImageFont.truetype(FUENTE, t)

def texto(base, txt, x, y, tam, color, borde=SOMBRA, grosor=None, ancla="lm", ancho_max=None):
    """Texto con contorno y sombra; si no cabe en ancho_max se achica."""
    while ancho_max and tam > 10 and fuente(tam).getlength(txt) > ancho_max:
        tam -= 2
    f = fuente(tam); g = grosor if grosor is not None else max(2, tam // 12)
    d = ImageDraw.Draw(base)
    d.text((x + 2, y + tam // 14 + 2), txt, font=f, fill=borde + (160,), anchor=ancla, stroke_width=g, stroke_fill=borde + (160,))
    d.text((x, y), txt, font=f, fill=color, anchor=ancla, stroke_width=g, stroke_fill=borde)

def partir(txt, tam, ancho):
    f = fuente(tam); lineas, actual = [], ""
    for p in txt.split():
        prueba = (actual + " " + p).strip()
        if f.getlength(prueba) <= ancho: actual = prueba
        else: lineas.append(actual); actual = p
    return lineas + [actual]

def medallon(base, cx, cy, d, emblema, esc=0.66):
    pegar(base, P("03_medallones_y_emblemas/medallon_base_con_fondo.png"), cx, cy, w=d)
    e = P(emblema); k = d * esc / max(e.size)
    pegar(base, e, cx, cy, w=round(e.width * k))

def medallon_quibar(base, cx, cy, d):
    from PIL import ImageDraw as _D
    pegar(base, P("03_medallones_y_emblemas/medallon_base_con_fondo.png"), cx, cy, w=d)
    r = round(d * 0.335)                      # radio del hueco del aro (medido en marco_medallon_hueco)
    st = P("sticker_quibar.png")
    k = (2.25 * r) / st.width                 # el busto llena el hueco; la cara queda al centro
    st = st.resize((round(st.width * k), round(st.height * k)), Image.LANCZOS)
    capa = Image.new("RGBA", (2 * r, 2 * r), (0, 0, 0, 0))
    capa.alpha_composite(st, (r - st.width // 2, round(r * 0.18) - round(st.height * 0.08)))
    mascara = Image.new("L", (2 * r, 2 * r), 0)
    _D.Draw(mascara).ellipse((0, 0, 2 * r - 1, 2 * r - 1), fill=255)
    capa.putalpha(Image.composite(capa.getchannel("A"), Image.new("L", capa.size, 0), mascara))
    base.alpha_composite(capa, (round(cx - r), round(cy - r)))
    pegar(base, P("03_medallones_y_emblemas/marco_medallon_hueco.png"), cx, cy, w=d)

def hojas(base, nombre, x, y, t):
    base.alpha_composite(P(f"05_decoracion_hojas/hojas_esquina_{nombre}.png").resize((t, t), Image.LANCZOS), (x, y))

# ---------- Letrero ----------
W, H = 1960, 276
b = Image.new("RGBA", (W, H), (0, 0, 0, 0))
b.alpha_composite(nueve(P("01_banner_titulo_superior/banner_titulo_madera.png"), 1560, 176, 40), (200, 14))
pegar(b, P("01_banner_titulo_superior/placa_subtitulo_verde.png"), W / 2, 214, w=1020, h=100)
hojas(b, "sup_izq", 130, 0, 110); hojas(b, "sup_der", W - 240, 0, 110)
# Quíbar dentro del medallón (igual que la pecera): fondo del medallón, el sticker de la pantalla de carga
# (T_Carga_StickerTroquelado) recortado en círculo y el aro hueco encima, así queda "dentro" y no superpuesto.
medallon_quibar(b, 150, 120, 236)
medallon(b, W - 150, 120, 236, "03_medallones_y_emblemas/emblema_nivel_2_pocha.png", 0.6)
hojas(b, "inf_der", 210, 150, 90); hojas(b, "inf_izq", W - 300, 150, 90)
texto(b, "QUÍBAR Y SUS AVENTURAS", W / 2, 96, 104, DORADO, BORDE, ancla="mm", ancho_max=1380)
texto(b, "GUARDIANES DEL RÍO BIOBÍO", W / 2, 212, 50, (233, 255, 227), (20, 60, 25), ancla="mm", ancho_max=880)
b.save(os.path.join(D, "T_Sel_Banner_v4.png"))

# ---------- Tarjetas ----------
NIVELES = [
    ("placa_nivel_1_verde", "emblema_nivel_1_bosque", "NIVEL 1 • CAMINATA AL MIRADOR",
     "Quíbar corre por el sendero del bosque",
     "Recorre el sendero junto al Centro de Visitantes, esquiva los obstáculos del bosque y recoge piñas."),
    ("placa_nivel_2_azul", "emblema_nivel_2_pocha", "NIVEL 2 • AVENTURA BAJO EL RÍO BIOBÍO",
     "Sumérgete en las aguas del Río Biobío",
     "Explora el río junto a la Pocha y esquiva a los peces invasores y territoriales."),
    ("placa_nivel_3_ambar", "emblema_nivel_3_montana", "NIVEL 3 • MONTAÑAS ROCOSAS DE ANGOSTURA",
     "Asciende a las cumbres de Angostura",
     "Escala los senderos de las montañas rocosas del Alto Biobío, supera los peñascos y alcanza la cumbre."),
]
W, H = 1520, 656
for n, (placa, emblema, cabecera, sub, desc) in enumerate(NIVELES, start=1):
    c = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    c.alpha_composite(nueve(P("02_tarjeta_niveles_inferior/tarjeta_nivel_madera.png"), W, H, 90), (0, 0))
    # pie
    c.alpha_composite(nueve(P("02_tarjeta_niveles_inferior/barra_pie_tarjeta.png"), W - 110, 128, 40), (55, H - 172))
    # medallón del nivel
    hojas(c, "sup_izq", 40, 60, 110)
    medallon(c, 236, 250, 300, f"03_medallones_y_emblemas/{emblema}.png")
    hojas(c, "inf_der", 300, 300, 90)
    # cabecera
    # Cabecera centrada en la columna de texto, lejos del marco derecho.
    pegar(c, P(f"02_tarjeta_niveles_inferior/{placa}.png"), 920, 100, w=940, h=112)
    texto(c, cabecera, 920, 100, 48, (255, 246, 224), SOMBRA, ancla="mm", ancho_max=740)
    # subtítulo y descripción
    texto(c, sub, 440, 205, 52, DORADO, SOMBRA, ancho_max=1020)
    tam = 42
    lineas = partir(desc, tam, 1010)
    while len(lineas) > 3 and tam > 30:
        tam -= 2; lineas = partir(desc, tam, 1010)
    for i, l in enumerate(lineas):
        texto(c, l, 440, 280 + i * (tam + 12), tam, CREMA, SOMBRA, grosor=3)
    # teclas del pie
    yP = H - 108
    x = 90
    w, _ = pegar(c, P("04_botones_y_progreso_nivel/tecla_espacio.png"), 0, -1000, h=84); pegar(c, P("04_botones_y_progreso_nivel/tecla_espacio.png"), x + w / 2, yP, h=84); x += w + 22
    w, _ = pegar(c, P("04_botones_y_progreso_nivel/tecla_enter.png"), 0, -1000, h=88); pegar(c, P("04_botones_y_progreso_nivel/tecla_enter.png"), x + w / 2, yP, h=88); x += w + 22
    pegar(c, P("04_botones_y_progreso_nivel/boton_gamepad_a.png"), x + 42, yP, w=84); x += 84 + 22
    texto(c, "ELEGIR NIVEL", x, yP, 40, (255, 230, 143), SOMBRA)
    # progreso 1-2-3
    xs = [1180, 1290, 1400]
    linea = P("04_botones_y_progreso_nivel/linea_conector_niveles.png")
    for a, z in zip(xs, xs[1:]):
        pegar(c, linea, (a + z) / 2, yP, w=z - a - 40, h=16)
    for i, xn in enumerate(xs, start=1):
        activo = i == n
        pegar(c, P("04_botones_y_progreso_nivel/" + ("nodo_nivel_activo_dorado.png" if activo else "nodo_nivel_inactivo_oscuro.png")), xn, yP, h=96 if activo else 80)
        texto(c, str(i), xn, yP, 44 if activo else 36, (58, 32, 12) if activo else (201, 169, 126),
              (255, 236, 160) if activo else (30, 16, 6), grosor=2, ancla="mm")
    c.save(os.path.join(D, f"T_Sel_TarjetaN{n}_v5.png"))
print("ok")
