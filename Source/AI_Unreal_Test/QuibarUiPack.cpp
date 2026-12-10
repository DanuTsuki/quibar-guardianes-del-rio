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
	TeclaPCEspacio = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Tecla_Espacio.T_Tecla_Espacio"));
	TeclaPCEsc = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Tecla_Esc.T_Tecla_Esc"));
	TeclaPCFlechas = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Tecla_Flechas.T_Tecla_Flechas"));
	TeclaPCTab = Pack(TEXT("/Game/Quibar/UI/Glifos/T_Tecla_Tab.T_Tecla_Tab"));
	QUIBAR_PACK(IconoAvanzar, "IconoAvanzar");
	QUIBAR_PACK(IconoRepetir, "IconoRepetir");
	Zorro = Pack(TEXT("/Game/Quibar/UI/Menu/Tex/T_UI_Quibar_Pose.T_UI_Quibar_Pose"));

	// HUD del selector
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Tabla_N1.T_Sel_Tabla_N1")));
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Tabla_N2.T_Sel_Tabla_N2")));
	PuntajesNivel.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Tabla_N3.T_Sel_Tabla_N3")));
	SelectorBanner = Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_Banner_v4.T_Sel_Banner_v4"));
	SelectorTarjetas.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_TarjetaN1_v5.T_Sel_TarjetaN1_v5")));
	SelectorTarjetas.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_TarjetaN2_v5.T_Sel_TarjetaN2_v5")));
	SelectorTarjetas.Add(Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_TarjetaN3_v5.T_Sel_TarjetaN3_v5")));
	ControlesPanel = Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_ControlesC.T_Sel_ControlesC"));
	ControlesPC = Pack(TEXT("/Game/Selector/UI/Nuevo/T_Sel_ControlesPC.T_Sel_ControlesPC"));
	for (const TCHAR* Nombre : { TEXT("Panel"), TEXT("PlacaTitulo"), TEXT("Fila"), TEXT("FilaSel"), TEXT("Menos"), TEXT("MenosSel"),
		TEXT("Mas"), TEXT("MasSel"), TEXT("SegLleno"), TEXT("SegVacio"), TEXT("BtnMadera"), TEXT("BtnVerde"),
		TEXT("HojasSupIzq"), TEXT("HojasSupDer"), TEXT("HojasInfIzq"), TEXT("HojasInfDer") })
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/UI/Ajustes/T_Aj_%s.T_Aj_%s"), Nombre, Nombre);
		if (UTexture2D* T = Pack(*Ruta))
		{
			Ajustes.Add(FName(Nombre), T);
		}
	}
}

#undef QUIBAR_PACK
