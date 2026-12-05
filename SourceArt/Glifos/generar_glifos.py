"""Glifos de botones de PlayStation para la UI de Quíbar (se importan como T_Glifo_*). Uso: python generar_glifos.py"""
from PIL import Image, ImageDraw
S = 4           # supermuestreo para bordes suaves
N = 128         # tamaño final

def base():
    im = Image.new("RGBA", (N*S, N*S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = N*S/2; r = N*S*0.46
    d.ellipse([c-r, c-r+6*S, c+r, c+r+6*S], fill=(0, 0, 0, 90))                  # sombra
    d.ellipse([c-r, c-r, c+r, c+r], fill=(236, 230, 214, 255))                  # aro crema
    r2 = r - 7*S
    d.ellipse([c-r2, c-r2, c+r2, c+r2], fill=(38, 44, 54, 255))                 # botón oscuro
    r3 = r2 - 5*S
    d.ellipse([c-r3, c-r3-3*S, c+r3, c+r3-3*S], fill=(52, 60, 72, 255))         # brillo superior
    return im, d, c

def guardar(im, nombre):
    im.resize((N, N), Image.LANCZOS).save(f"T_Glifo_{nombre}.png")

w = 9*S
im, d, c = base(); k = N*S*0.17
col = (122, 170, 255, 255)
d.line([c-k, c-k, c+k, c+k], fill=col, width=w); d.line([c-k, c+k, c+k, c-k], fill=col, width=w)
guardar(im, "PS_Cruz")

im, d, c = base(); k = N*S*0.17
d.ellipse([c-k, c-k, c+k, c+k], outline=(255, 102, 102, 255), width=w)
guardar(im, "PS_Circulo")

im, d, c = base(); k = N*S*0.16
d.rectangle([c-k, c-k, c+k, c+k], outline=(240, 140, 210, 255), width=w)
guardar(im, "PS_Cuadrado")

im, d, c = base(); k = N*S*0.2
pts = [(c, c-k), (c+k*0.95, c+k*0.7), (c-k*0.95, c+k*0.7)]
d.polygon(pts, outline=(80, 220, 170, 255), width=w)
guardar(im, "PS_Triangulo")

# Cruceta (igual para todos los mandos): cruz oscura con flechas crema
im = Image.new("RGBA", (N*S, N*S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); c = N*S/2
a = N*S*0.15; L = N*S*0.45
for dx, dy in ((0, 6*S),):
    d.rounded_rectangle([c-a+dx, c-L+dy, c+a+dx, c+L+dy], 10*S, fill=(0, 0, 0, 90))
    d.rounded_rectangle([c-L+dx, c-a+dy, c+L+dx, c+a+dy], 10*S, fill=(0, 0, 0, 90))
for rect in ([c-a, c-L, c+a, c+L], [c-L, c-a, c+L, c+a]):
    d.rounded_rectangle(rect, 10*S, fill=(236, 230, 214, 255))
a2 = a - 6*S; L2 = L - 6*S
for rect in ([c-a2, c-L2, c+a2, c+L2], [c-L2, c-a2, c+L2, c+a2]):
    d.rounded_rectangle(rect, 7*S, fill=(38, 44, 54, 255))
t = N*S*0.06; o = L2 - N*S*0.09
cr = (236, 230, 214, 255)
d.polygon([(c, c-o-t), (c+t, c-o+t*0.6), (c-t, c-o+t*0.6)], fill=cr)
d.polygon([(c, c+o+t), (c+t, c+o-t*0.6), (c-t, c+o-t*0.6)], fill=cr)
d.polygon([(c-o-t, c), (c-o+t*0.6, c+t), (c-o+t*0.6, c-t)], fill=cr)
d.polygon([(c+o+t, c), (c+o-t*0.6, c+t), (c+o-t*0.6, c-t)], fill=cr)
guardar(im, "Cruceta")
print("ok")

# Flechas del teclado: cuatro teclas en T invertida (192x128)
W, H = 192, 128
im = Image.new("RGBA", (W*S, H*S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
k = 56*S; g = 6*S
def tecla(x, y, dirx, diry):
    d.rounded_rectangle([x, y+5*S, x+k, y+k+5*S], 10*S, fill=(0, 0, 0, 90))
    d.rounded_rectangle([x, y, x+k, y+k], 10*S, fill=(236, 230, 214, 255))
    d.rounded_rectangle([x+5*S, y+4*S, x+k-5*S, y+k-8*S], 8*S, fill=(38, 44, 54, 255))
    cx, cy = x+k/2, y+k/2-2*S; t = 11*S
    if diry: pts = [(cx, cy-t*diry), (cx+t, cy+t*0.7*diry), (cx-t, cy+t*0.7*diry)]
    else: pts = [(cx-t*dirx, cy), (cx+t*0.7*dirx, cy+t), (cx+t*0.7*dirx, cy-t)]
    d.polygon(pts, fill=(236, 230, 214, 255))
x0 = (W*S - (3*k+2*g))/2
tecla(x0+k+g, 4*S, 0, 1)
tecla(x0, 4*S+k+g, -1, 0); tecla(x0+k+g, 4*S+k+g, 0, -1); tecla(x0+2*(k+g), 4*S+k+g, 1, 0)
im.resize((W, H), Image.LANCZOS).save("T_Glifo_Flechas.png")
print("flechas ok")

# Palanca izquierda (stick) para mover con mando PlayStation: base con flechas alrededor y el capuchón con "L"
im = Image.new("RGBA", (N*S, N*S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); c = N*S/2
r = N*S*0.46
d.ellipse([c-r, c-r+6*S, c+r, c+r+6*S], fill=(0, 0, 0, 90))
d.ellipse([c-r, c-r, c+r, c+r], fill=(236, 230, 214, 255))
r2 = r - 7*S
d.ellipse([c-r2, c-r2, c+r2, c+r2], fill=(30, 35, 44, 255))
cr = (236, 230, 214, 255); t = N*S*0.045; o = r2 - N*S*0.06
d.polygon([(c, c-o-t), (c+t, c-o+t*0.8), (c-t, c-o+t*0.8)], fill=cr)
d.polygon([(c, c+o+t), (c+t, c+o-t*0.8), (c-t, c+o-t*0.8)], fill=cr)
d.polygon([(c-o-t, c), (c-o+t*0.8, c+t), (c-o+t*0.8, c-t)], fill=cr)
d.polygon([(c+o+t, c), (c+o-t*0.8, c+t), (c+o-t*0.8, c-t)], fill=cr)
r3 = N*S*0.22
d.ellipse([c-r3, c-r3+4*S, c+r3, c+r3+4*S], fill=(0, 0, 0, 110))
d.ellipse([c-r3, c-r3, c+r3, c+r3], fill=(62, 70, 84, 255))
r4 = r3 - 5*S
d.ellipse([c-r4, c-r4-2*S, c+r4, c+r4-2*S], fill=(78, 88, 104, 255))
# "L" dibujada con trazos
w = 6*S; lx = c - N*S*0.05; ly0 = c - N*S*0.09; ly1 = c + N*S*0.08
d.line([lx, ly0, lx, ly1], fill=cr, width=w); d.line([lx - w/2, ly1, lx + N*S*0.1, ly1], fill=cr, width=w)
guardar(im, "PS_Palanca")
print("palanca ok")
