#include "QuibarUiPack.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Carga T_Pack_<Nombre> de /Game/Quibar/UI/Pack; si no existe deja el puntero nulo. */
	UTexture2D* Pack(const TCHAR* Ruta)
	{
		ConstructorHelpers::FObjectFinderOptional<UTexture2D> Buscador(Ruta);
		return Buscador.Get();
	}
}

#define QUIBAR_PACK(Var, Nombre) Var = Pack(TEXT("/Game/Quibar/UI/Pack/T_Pack_" Nombre ".T_Pack_" Nombre))

UQuibarUiPack::UQuibarUiPack()
{
	QUIBAR_PACK(Pina, "Pina");
	QUIBAR_PACK(Lata, "Lata");
	QUIBAR_PACK(Vaso, "Vaso");
	QUIBAR_PACK(Barril, "Barril");
	QUIBAR_PACK(Tarro, "Tarro");
	QUIBAR_PACK(FamiliaPeces, "FamiliaPeces");
	QUIBAR_PACK(CorazonLleno, "CorazonLleno");
	QUIBAR_PACK(CorazonVacio, "CorazonVacio");
	QUIBAR_PACK(Cronometro, "Cronometro");
	QUIBAR_PACK(Estrella, "Estrella");
	QUIBAR_PACK(Ramita, "Ramita");
	QUIBAR_PACK(Pajarera, "Pajarera");
	QUIBAR_PACK(MarcoReloj, "MarcoReloj");
	QUIBAR_PACK(MarcoPlaca, "MarcoPlaca");
	QUIBAR_PACK(PanelVictoria, "PanelVictoria");
	QUIBAR_PACK(CintaTitulo, "CintaTitulo");
	QUIBAR_PACK(BarraFondo, "BarraFondo");
	QUIBAR_PACK(BarraRelleno, "BarraRellenoVerde");	// solo el verde: T_Pack_BarraRelleno traía también el tramo café del final
	QUIBAR_PACK(BtnTurquesa, "BtnTurquesa");
	QUIBAR_PACK(BtnNaranja, "BtnNaranja");
	QUIBAR_PACK(BtnMadera, "BtnMadera");
	QUIBAR_PACK(TeclaEspacio, "TeclaEspacio");
	QUIBAR_PACK(TeclaEsc, "TeclaEsc");
	QUIBAR_PACK(MandoA, "MandoA");
	QUIBAR_PACK(MandoB, "MandoB");
	GlifoPSCruz = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Glifo_PS_Cruz.T_Glifo_PS_Cruz"));
	GlifoPSCirculo = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Glifo_PS_Circulo.T_Glifo_PS_Circulo"));
	GlifoPSPalanca = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Glifo_PS_Palanca.T_Glifo_PS_Palanca"));
	GlifoCruceta = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Glifo_Cruceta.T_Glifo_Cruceta"));
	GlifoFlechas = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Glifo_Flechas.T_Glifo_Flechas"));
	QUIBAR_PACK(IconoAvanzar, "IconoAvanzar");
	QUIBAR_PACK(IconoRepetir, "IconoRepetir");
	Zorro = Pack(TEXT("/Game/Quibar/UI/Menu/Tex/T_UI_Quibar_Pose.T_UI_Quibar_Pose"));

	// HUD del selector
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_PuntajesN1.T_Sel_PuntajesN1")));
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_PuntajesN2.T_Sel_PuntajesN2")));
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_PuntajesN3.T_Sel_PuntajesN3")));
	FilaPuntaje = Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_FilaPuntaje.T_Sel_FilaPuntaje"));
	MedallasPuesto.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Medalla1.T_Sel_Medalla1")));
	MedallasPuesto.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Medalla2.T_Sel_Medalla2")));
	MedallasPuesto.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Medalla3.T_Sel_Medalla3")));
	MedallasPuesto.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Medalla4.T_Sel_Medalla4")));
	MedallasPuesto.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Medalla5.T_Sel_Medalla5")));
	ControlesPanel = Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_ControlesC.T_Sel_ControlesC"));
}

#undef QUIBAR_PACK
