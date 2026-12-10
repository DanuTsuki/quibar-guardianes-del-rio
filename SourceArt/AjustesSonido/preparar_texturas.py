"""Recorta y reduce las piezas del pack ajustes_sonido_quibar_ui.zip para la pantalla AJUSTES DE SONIDO.
Deja los PNG en Texturas/ (se importan a /Game/Quibar/UI/Ajustes con el mismo nombre). Uso: python preparar_texturas.py"""
import os
from PIL import Image

D = os.path.dirname(os.path.abspath(__file__))
SAL = os.path.join(D, "Texturas"); os.makedirs(SAL, exist_ok=True)
PIEZAS = {  # origen -> (nombre, ancho máximo)
    "01_panel_y_filas/panel_ajustes_madera.png": ("T_Aj_Panel", 1100),
    "01_panel_y_filas/placa_titulo_verde.png": ("T_Aj_PlacaTitulo", 900),
    "01_panel_y_filas/fila_normal.png": ("T_Aj_Fila", 700),
    "01_panel_y_filas/fila_seleccionada.png": ("T_Aj_FilaSel", 700),
    "02_botones_volumen_completos/btn_menos_normal.png": ("T_Aj_Menos", 160),
    "02_botones_volumen_completos/btn_menos_seleccionado.png": ("T_Aj_MenosSel", 160),
    "02_botones_volumen_completos/btn_mas_normal.png": ("T_Aj_Mas", 160),
    "02_botones_volumen_completos/btn_mas_seleccionado.png": ("T_Aj_MasSel", 160),
    "04_barra_volumen/segmento_activo_verde.png": ("T_Aj_SegLleno", 128),
    "04_barra_volumen/segmento_inactivo_oscuro.png": ("T_Aj_SegVacio", 128),
    "05_botones_accion/btn_restablecer_base_vacio.png": ("T_Aj_BtnMadera", 480),
    "05_botones_accion/btn_listo_base_vacio.png": ("T_Aj_BtnVerde", 480),
    "06_decoracion_hojas/hojas_esquina_sup_izq.png": ("T_Aj_HojasSupIzq", 256),
    "06_decoracion_hojas/hojas_esquina_sup_der.png": ("T_Aj_HojasSupDer", 256),
    "06_decoracion_hojas/hojas_esquina_inf_izq.png": ("T_Aj_HojasInfIzq", 256),
    "06_decoracion_hojas/hojas_esquina_inf_der.png": ("T_Aj_HojasInfDer", 256),
}
for src, (nombre, ancho) in PIEZAS.items():
    im = Image.open(os.path.join(D, src)).convert("RGBA")
    im = im.crop(im.getbbox())
    if im.width > ancho:
        im = im.resize((ancho, round(im.height * ancho / im.width)), Image.LANCZOS)
    im.save(os.path.join(SAL, nombre + ".png"))
    print(nombre, im.size)
