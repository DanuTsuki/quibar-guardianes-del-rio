#include "QuibarNombreWidget.h"
#include "QuibarGlifoWidget.h"
#include "QuibarFiltroNombres.h"
#include "QuibarAudioSubsystem.h"
#include "Misc/ScopeExit.h"
#include "QuibarSelectorController.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/RetainerBox.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInterface.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"

namespace
{
	const FLinearColor ColorTeclaNormal(0.98f, 0.9f, 0.7f, 1.f);
	const FLinearColor ColorTeclaBorde(0.45f, 0.26f, 0.1f, 1.f);
	const FLinearColor ColorTeclaSeleccion(1.f, 0.82f, 0.2f, 1.f);
	const FLinearColor ColorBorrar(0.92f, 0.42f, 0.28f, 1.f);
	const FLinearColor ColorListo(0.38f, 0.78f, 0.42f, 1.f);
	const FLinearColor ColorTexto(0.33f, 0.17f, 0.06f, 1.f);
	const FLinearColor ColorCasillaVacia(0.13f, 0.06f, 0.02f, 0.9f);
	const TCHAR* const TextoSubtitulo = TEXT("Escribe tu apodo de 3 letras para la tabla de puntajes");

	constexpr float AltoTeclaNombre = 88.f;
	constexpr float SepTecla = 10.f;
	constexpr float AnchoLetraNombre = 112.f;
	constexpr float AnchoLienzo = 1300.f;
	constexpr int32 NumFilas = 4;

	UCanvasPanelSlot* AnclarNombre(UCanvasPanel* Raiz, UWidget* Hijo, FVector2D Ancla, FVector2D Alineacion, FVector2D Posicion)
	{
		UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Hijo);
		S->SetAnchors(FAnchors(Ancla.X, Ancla.Y));
		S->SetAlignment(Alineacion);
		S->SetPosition(Posicion);
		S->SetAutoSize(true);
		return S;
	}

	void AgregarFilaNombre(UVerticalBox* Caja, UWidget* Hijo, float Arriba)
	{
		UVerticalBoxSlot* S = Caja->AddChildToVerticalBox(Hijo);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, Arriba, 0.f, 0.f));
	}

	bool EsLetraValida(TCHAR C)
	{
		return (C >= TEXT('A') && C <= TEXT('Z')) || (C >= TEXT('a') && C <= TEXT('z')) || (C >= TEXT('0') && C <= TEXT('9'))
			|| C == 0x00D1 || C == 0x00F1;	// Ñ ñ
	}
}

void UQuibarNombreWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Construir();
}

void UQuibarNombreWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}
	const UQuibarUiPack* P = UQuibarUiPack::Get();

	// Raíz a pantalla completa: telón + un lienzo fijo de 1920x1080 escalado entero a la pantalla (cualquier proporción).
	UCanvasPanel* Fondo = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Fondo;

	// Telón oscuro que cubre toda la pantalla.
	Atenuado = WidgetTree->ConstructWidget<UBorder>();	// sin esquinas: color liso (el borde redondeado de radio 0 no pintaba)
	Atenuado->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	{
		UCanvasPanelSlot* S = Fondo->AddChildToCanvas(Atenuado);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFit);
	USizeBox* Lienzo = WidgetTree->ConstructWidget<USizeBox>();
	Lienzo->SetWidthOverride(1920.f);
	Lienzo->SetHeightOverride(1080.f);
	UCanvasPanel* Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	Lienzo->AddChild(Raiz);
	Escala->AddChild(Lienzo);
	{
		UCanvasPanelSlot* S = Fondo->AddChildToCanvas(Escala);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	// --- Tablero de madera ---
	UOverlay* Mesa = WidgetTree->ConstructWidget<UOverlay>();
	UImage* ImagenTablero = nullptr;
	QuibarUi::EnOverlay(Mesa, QuibarUi::ImagenTam(WidgetTree, P->PanelVictoria, 1560.f, 900.f, &ImagenTablero));
	QuibarUi::Marco9(ImagenTablero, P->PanelVictoria, FMargin(0.2f));

	UVerticalBox* Contenido = WidgetTree->ConstructWidget<UVerticalBox>();

	TxtSubtitulo = QuibarUi::Texto(WidgetTree, TextoSubtitulo, 36, QuibarUi::Crema);
	AgregarFilaNombre(Contenido, TxtSubtitulo, 0.f);

	// Placa con las casillas del nombre.
	UOverlay* PlacaOv = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(PlacaOv, QuibarUi::Panel(WidgetTree, FLinearColor(0.2f, 0.09f, 0.03f, 0.95f), 28.f, FLinearColor(1.f, 0.78f, 0.2f, 1.f), 6.f), HAlign_Fill, VAlign_Fill);
	UHorizontalBox* FilaCasillas = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 i = 0; i < MaxLetras; ++i)
	{
		USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>();
		Caja->SetWidthOverride(124.f);	// solo 3 casillas: más grandes, estilo arcade
		Caja->SetHeightOverride(140.f);
		UBorder* Casilla = QuibarUi::Panel(WidgetTree, ColorCasillaVacia, 16.f, FLinearColor(0.5f, 0.3f, 0.12f, 1.f), 3.f);
		Casilla->SetHorizontalAlignment(HAlign_Center);
		Casilla->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Letra = QuibarUi::Texto(WidgetTree, TEXT(""), 96, ColorTexto);
		Casilla->SetContent(Letra);
		Casilla->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Caja->AddChild(Casilla);
		Casillas.Add(Casilla);
		LetrasCasilla.Add(Letra);
		PopCasilla.Add(0.f);
		UHorizontalBoxSlot* S = FilaCasillas->AddChildToHorizontalBox(Caja);
		S->SetPadding(FMargin(12.f, 0.f));
	}
	QuibarUi::EnOverlay(PlacaOv, FilaCasillas, HAlign_Center, VAlign_Center, FMargin(34.f, 18.f));
	PlacaOv->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Placa = PlacaOv;
	AgregarFilaNombre(Contenido, PlacaOv, 14.f);

	// Teclado en pantalla (lienzo con posiciones fijas para poder tocar cada tecla).
	{
		const TCHAR* Filas[3] = { TEXT("QWERTYUIOP"), TEXT("ASDFGHJKLÑ"), TEXT("ZXCVBNM") };
		for (int32 f = 0; f < 3; ++f)
		{
			const FString Fila = Filas[f];
			const float Ancho = Fila.Len() * AnchoLetraNombre + (Fila.Len() - 1) * SepTecla;
			const float X0 = (AnchoLienzo - Ancho) * 0.5f;
			for (int32 c = 0; c < Fila.Len(); ++c)
			{
				FTecla T;
				T.Etiqueta = Fila.Mid(c, 1);
				T.Fila = f;
				T.Pos = FVector2D(X0 + c * (AnchoLetraNombre + SepTecla), f * (AltoTeclaNombre + SepTecla));
				T.Tam = FVector2D(AnchoLetraNombre, AltoTeclaNombre);
				Teclas.Add(T);
			}
		}
		struct FEspecial { const TCHAR* Texto; EAccion Accion; float Ancho; };
		const FEspecial Especiales[2] = { { TEXT("BORRAR"), EAccion::Borrar, 360.f }, { TEXT("¡LISTO!"), EAccion::Listo, 360.f } };
		const float AnchoFila = 360.f + 360.f + SepTecla;
		float X = (AnchoLienzo - AnchoFila) * 0.5f;
		for (const FEspecial& E : Especiales)
		{
			FTecla T;
			T.Etiqueta = E.Texto;
			T.Accion = E.Accion;
			T.Fila = 3;
			T.Pos = FVector2D(X, 3 * (AltoTeclaNombre + SepTecla));
			T.Tam = FVector2D(E.Ancho, AltoTeclaNombre);
			X += E.Ancho + SepTecla;
			Teclas.Add(T);
		}
	}

	LienzoTeclas = WidgetTree->ConstructWidget<UCanvasPanel>();
	for (FTecla& T : Teclas)
	{
		const bool bEsp = T.Accion != EAccion::Letra;
		const FLinearColor Base = T.Accion == EAccion::Borrar ? ColorBorrar : (T.Accion == EAccion::Listo ? ColorListo : ColorTeclaNormal);
		UBorder* Tecla = QuibarUi::Panel(WidgetTree, Base, 20.f, ColorTeclaBorde, 4.f);
		Tecla->SetHorizontalAlignment(HAlign_Center);
		Tecla->SetVerticalAlignment(VAlign_Center);
		const bool bColorBlanco = T.Accion == EAccion::Borrar || T.Accion == EAccion::Listo;
		Tecla->SetContent(QuibarUi::Texto(WidgetTree, T.Etiqueta, bEsp ? 38 : 52, bColorBlanco ? QuibarUi::Blanco : ColorTexto));
		Tecla->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		UCanvasPanelSlot* S = LienzoTeclas->AddChildToCanvas(Tecla);
		S->SetAutoSize(false);
		S->SetPosition(T.Pos);
		S->SetSize(T.Tam);
		T.Fondo = Tecla;
		T.Caja = Tecla;
	}
	USizeBox* CajaLienzo = WidgetTree->ConstructWidget<USizeBox>();
	CajaLienzo->SetWidthOverride(AnchoLienzo);
	CajaLienzo->SetHeightOverride(NumFilas * AltoTeclaNombre + (NumFilas - 1) * SepTecla);
	CajaLienzo->AddChild(LienzoTeclas);

	// El saludo ocupa el sitio del teclado cuando se confirma.
	UOverlay* ZonaTeclado = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(ZonaTeclado, CajaLienzo);
	CajaTeclado = CajaLienzo;
	TxtSaludo = QuibarUi::Texto(WidgetTree, TEXT(""), 120, QuibarUi::Dorado);
	TxtSaludo->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	TxtSaludo->SetVisibility(ESlateVisibility::Collapsed);
	QuibarUi::EnOverlay(ZonaTeclado, TxtSaludo);
	AgregarFilaNombre(Contenido, ZonaTeclado, 18.f);

	// Ayuda de controles.
	UHorizontalBox* Ayuda = WidgetTree->ConstructWidget<UHorizontalBox>();
	auto Centrar = [](UHorizontalBoxSlot* S, float Izq) { S->SetVerticalAlignment(VAlign_Center); S->SetPadding(FMargin(Izq, 0.f, 0.f, 0.f)); };
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::ImagenTam(WidgetTree, P->TeclaEspacio, 88.f, 34.f)), 0.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("/"), 34, QuibarUi::Crema)), 8.f);
	Centrar(Ayuda->AddChildToHorizontalBox(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar, 1.f, true)), 8.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("elegir letra"), 30, QuibarUi::Crema)), 12.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::ImagenTam(WidgetTree, P->TeclaEsc, 40.f, 38.f)), 40.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("/"), 34, QuibarUi::Crema)), 8.f);
	Centrar(Ayuda->AddChildToHorizontalBox(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Volver, 1.f, true)), 8.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("borrar"), 30, QuibarUi::Crema)), 12.f);
	Centrar(Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("ENTER / START  =  ¡LISTO!"), 30, QuibarUi::Dorado)), 40.f);
	AgregarFilaNombre(Contenido, Ayuda, 14.f);

	QuibarUi::EnOverlay(Mesa, Contenido, HAlign_Center, VAlign_Top, FMargin(0.f, 176.f, 0.f, 0.f));

	// Cinta del título con texto plano, centrado (sin arco ni efectos).
	UOverlay* Cinta = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(Cinta, QuibarUi::ImagenTam(WidgetTree, P->CintaTitulo, 1000.f, 279.f));
	{
		UTextBlock* TxtTitulo = QuibarUi::Texto(WidgetTree, TEXT("¿CÓMO TE LLAMAS?"), 56, QuibarUi::Crema);
		TxtTitulo->SetJustification(ETextJustify::Center);
		QuibarUi::EnOverlay(Cinta, TxtTitulo, HAlign_Center, VAlign_Center, FMargin(0.f, 0.f, 0.f, 40.f));
	}
	QuibarUi::EnOverlay(Mesa, Cinta, HAlign_Center, VAlign_Top, FMargin(0.f, -100.f, 0.f, 0.f));

	Mesa->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Tablero = Mesa;
	AnclarNombre(Raiz, Mesa, FVector2D(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D(0.f, 40.f));

	// Quíbar acompaña y reacciona a cada letra.
	USizeBox* CajaZorro = QuibarUi::ImagenTam(WidgetTree, P->Zorro, 340.f, 456.f);
	CajaZorro->SetRenderTransformPivot(FVector2D(0.5f, 1.f));
	CajaZorro->SetVisibility(ESlateVisibility::HitTestInvisible);
	Zorro = CajaZorro;
	AnclarNombre(Raiz, CajaZorro, FVector2D(0.f, 0.f), FVector2D(0.5f, 1.f), FVector2D(1800.f, 1060.f));

	// Empieza en una tecla central (la A).
	for (int32 i = 0; i < Teclas.Num(); ++i)
	{
		if (Teclas[i].Etiqueta == TEXT("A"))
		{
			Seleccion = i;
			break;
		}
	}
	ActualizarCasillas();
}

void UQuibarNombreWidget::ActualizarCasillas()
{
	for (int32 i = 0; i < Casillas.Num(); ++i)
	{
		const bool bLleno = i < Nombre.Len();
		LetrasCasilla[i]->SetText(FText::FromString(bLleno ? Nombre.Mid(i, 1) : FString()));
		Casillas[i]->SetBrushColor(bLleno ? ColorTeclaNormal : ColorCasillaVacia);
	}
}

void UQuibarNombreWidget::Escribir(TCHAR Letra)
{
	MarcarActividad();
	if (TSaludo >= 0.f)
	{
		return;
	}
	if (Nombre.Len() >= MaxLetras)
	{
		Temblor = 1.f;	// lleno: la placa se sacude
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::UI_Bloqueado);
		}
		return;
	}
	Nombre.AppendChar(TChar<TCHAR>::ToUpper(Letra));
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::UI_Tecla);
	}
	PopCasilla[Nombre.Len() - 1] = 1.f;
	if (Nombre.Len() >= MaxLetras)
	{
		Seleccion = IndiceListo();	// con mando: tras la 3.ª letra basta pulsar A para confirmar
	}
	ZorroPulso = 1.f;
	ActualizarCasillas();
}

void UQuibarNombreWidget::Borrar()
{
	MarcarActividad();
	if (TSaludo >= 0.f || Nombre.IsEmpty())
	{
		return;
	}
	Nombre.LeftChopInline(1);
	ZorroPulso = 0.5f;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::UI_Borrar);
	}
	ActualizarCasillas();
}

void UQuibarNombreWidget::RestaurarSubtitulo()
{
	TxtSubtitulo->SetText(FText::FromString(TextoSubtitulo));
	TxtSubtitulo->SetColorAndOpacity(FSlateColor(QuibarUi::Crema));
}

int32 UQuibarNombreWidget::IndiceListo() const
{
	for (int32 i = 0; i < Teclas.Num(); ++i)
	{
		if (Teclas[i].Accion == EAccion::Listo)
		{
			return i;
		}
	}
	return Seleccion;
}

void UQuibarNombreWidget::Avisar(const FString& Texto)
{
	TxtSubtitulo->SetText(FText::FromString(Texto));
	TxtSubtitulo->SetColorAndOpacity(FSlateColor(QuibarUi::Rojo));
	AvisoRestante = 1.8f;
}

void UQuibarNombreWidget::Confirmar()
{
	MarcarActividad();
	if (TSaludo >= 0.f)
	{
		return;
	}
	Nombre.TrimEndInline();
	if (Nombre.IsEmpty())
	{
		Temblor = 1.f;
		Avisar(TEXT("¡Escribe al menos una letra!"));
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::UI_Bloqueado);
		}
		return;
	}
	if (QuibarFiltroNombres::EsOfensivo(Nombre))
	{
		// Pantalla pública: se borra el apodo y se pide otro, sin repetir la palabra.
		Nombre.Empty();
		ActualizarCasillas();
		Temblor = 1.f;
		Avisar(TEXT("Ese apodo no está permitido. ¡Prueba con otro!"));
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::UI_Bloqueado);
		}
		AvisoRestante = 2.6f;
		return;
	}
	ActualizarCasillas();
	TSaludo = 0.f;
	CajaTeclado->SetVisibility(ESlateVisibility::Hidden);
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::UI_Confirmar);
	}
	TxtSaludo->SetText(FText::FromString(FString::Printf(TEXT("¡HOLA, %s!"), *Nombre)));
	TxtSaludo->SetVisibility(ESlateVisibility::HitTestInvisible);
	TxtSubtitulo->SetText(FText::FromString(TEXT("¡Mucha suerte, guardián del río!")));
	TxtSubtitulo->SetColorAndOpacity(FSlateColor(QuibarUi::Verde));
	ZorroPulso = 1.f;
}

void UQuibarNombreWidget::Pulsar(int32 Indice)
{
	if (!Teclas.IsValidIndex(Indice) || TSaludo >= 0.f)
	{
		return;
	}
	Seleccion = Indice;
	Teclas[Indice].Pop = 1.f;
	switch (Teclas[Indice].Accion)
	{
	case EAccion::Letra:
		Escribir(Teclas[Indice].Etiqueta[0]);
		break;
	case EAccion::Borrar:
		Borrar();
		break;
	case EAccion::Listo:
		Confirmar();
		break;
	}
}

void UQuibarNombreWidget::Mover(int32 DFila, int32 DCol)
{
	MarcarActividad();
	if (!Teclas.IsValidIndex(Seleccion) || TSaludo >= 0.f)
	{
		return;
	}
	// Suena solo si la selección cambió de tecla (en un borde no se mueve).
	const int32 SeleccionAntes = Seleccion;
	ON_SCOPE_EXIT
	{
		if (Seleccion != SeleccionAntes)
		{
			if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
			{
				Audio->ReproducirSFX(EQuibarSonido::UI_Mover);
			}
		}
	};
	const FTecla& Actual = Teclas[Seleccion];
	if (DCol != 0)
	{
		const int32 Siguiente = Seleccion + DCol;
		if (Teclas.IsValidIndex(Siguiente) && Teclas[Siguiente].Fila == Actual.Fila)
		{
			Seleccion = Siguiente;
		}
		return;
	}
	const int32 FilaDestino = FMath::Clamp(Actual.Fila + DFila, 0, NumFilas - 1);
	if (FilaDestino == Actual.Fila)
	{
		return;
	}
	const float CentroX = Actual.Pos.X + Actual.Tam.X * 0.5f;
	float MejorDist = TNumericLimits<float>::Max();
	int32 Mejor = Seleccion;
	for (int32 i = 0; i < Teclas.Num(); ++i)
	{
		if (Teclas[i].Fila == FilaDestino)
		{
			const float D = FMath::Abs(Teclas[i].Pos.X + Teclas[i].Tam.X * 0.5f - CentroX);
			if (D < MejorDist)
			{
				MejorDist = D;
				Mejor = i;
			}
		}
	}
	Seleccion = Mejor;
}

int32 UQuibarNombreWidget::TeclaBajoPuntero(const FPointerEvent& Evento) const
{
	if (!LienzoTeclas)
	{
		return INDEX_NONE;
	}
	const FVector2D L = LienzoTeclas->GetCachedGeometry().AbsoluteToLocal(Evento.GetScreenSpacePosition());
	for (int32 i = 0; i < Teclas.Num(); ++i)
	{
		const FTecla& T = Teclas[i];
		if (L.X >= T.Pos.X && L.X <= T.Pos.X + T.Tam.X && L.Y >= T.Pos.Y && L.Y <= T.Pos.Y + T.Tam.Y)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

FReply UQuibarNombreWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	MarcarActividad();
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const int32 I = TeclaBajoPuntero(InMouseEvent);
		if (I != INDEX_NONE)
		{
			Pulsar(I);
		}
	}
	return FReply::Handled();
}

FReply UQuibarNombreWidget::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	MarcarActividad();
	const int32 I = TeclaBajoPuntero(InGestureEvent);
	if (I != INDEX_NONE)
	{
		Pulsar(I);
	}
	return FReply::Handled();
}

FReply UQuibarNombreWidget::NativeOnKeyChar(const FGeometry& InGeometry, const FCharacterEvent& InCharEvent)
{
	const TCHAR C = InCharEvent.GetCharacter();
	if (EsLetraValida(C))
	{
		Escribir(C);
	}
	return FReply::Handled();
}

FReply UQuibarNombreWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (bSaliendo)
	{
		return FReply::Handled();
	}
	const FKey K = InKeyEvent.GetKey();
	if (K == EKeys::BackSpace)
	{
		Borrar();
		return FReply::Handled();
	}
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}
	MarcarActividad();
	if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left) { Mover(0, -1); }
	else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right) { Mover(0, +1); }
	else if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) { Mover(-1, 0); }
	else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) { Mover(+1, 0); }
	else if (K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) { Pulsar(Seleccion); }
	else if (K == EKeys::Enter || K == EKeys::Gamepad_Special_Right) { Confirmar(); }
	else if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
	{
		if (Nombre.IsEmpty() && TSaludo < 0.f)
		{
			bSaliendo = true;
			if (AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer()))
			{
				C->NombreCancelado();
			}
		}
		else
		{
			Borrar();
		}
	}
	return FReply::Handled();
}

void UQuibarNombreWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Reloj += InDeltaTime;
	Inactivo += InDeltaTime;

	// El visitante se fue: de vuelta a la panorámica.
	if (!bSaliendo && TSaludo < 0.f && Inactivo >= SegundosInactividad)
	{
		bSaliendo = true;
		if (AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer()))
		{
			C->NombreCancelado();
		}
		return;
	}

	// Entrada: telón, tablero con rebote, Quíbar asoma.
	const float E = FMath::Clamp(Reloj / 0.45f, 0.f, 1.f);
	Atenuado->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.62f * E));
	const float Escala = FMath::InterpEaseOut(0.8f, 1.f, E, 2.f) * (1.f + 0.04f * FMath::Sin(E * PI));
	Tablero->SetRenderScale(FVector2D(Escala, Escala));
	Tablero->SetRenderOpacity(E);
	const float EZ = FMath::Clamp((Reloj - 0.25f) / 0.5f, 0.f, 1.f);
	ZorroPulso = FMath::Max(0.f, ZorroPulso - InDeltaTime * 3.f);
	const float Bote = FMath::Sin(Reloj * 3.f) * 6.f + ZorroPulso * 34.f;
	const float EscZ = FMath::InterpEaseOut(0.4f, 1.f, EZ, 2.f) * (1.f + 0.1f * ZorroPulso) * (1.f + 0.12f * FMath::Sin(EZ * PI));
	Zorro->SetRenderScale(FVector2D(EscZ, EscZ));
	Zorro->SetRenderOpacity(EZ);
	Zorro->SetRenderTranslation(FVector2D(0.f, -Bote));

	// Aviso temporal en el subtítulo.
	if (AvisoRestante > 0.f)
	{
		AvisoRestante -= InDeltaTime;
		if (AvisoRestante <= 0.f && TSaludo < 0.f)
		{
			RestaurarSubtitulo();
		}
	}

	// Placa: sacudida al fallar y casilla con cursor parpadeante.
	Temblor = FMath::Max(0.f, Temblor - InDeltaTime * 2.5f);
	Placa->SetRenderTranslation(FVector2D(FMath::Sin(Reloj * 70.f) * 14.f * Temblor, 0.f));
	for (int32 i = 0; i < Casillas.Num(); ++i)
	{
		if (TSaludo >= 0.f)
		{
			// Saludo: las letras saltan en ola.
			PopCasilla[i] = FMath::Max(0.f, FMath::Sin(TSaludo * 9.f - i * 0.55f));
		}
		else
		{
			PopCasilla[i] = FMath::Max(0.f, PopCasilla[i] - InDeltaTime * 4.f);
		}
		const float S = 1.f + 0.3f * PopCasilla[i];
		Casillas[i]->SetRenderScale(FVector2D(S, S));
		Casillas[i]->SetRenderTranslation(FVector2D(0.f, TSaludo >= 0.f ? -22.f * PopCasilla[i] : 0.f));
		if (TSaludo < 0.f && i == Nombre.Len() && i < MaxLetras)
		{
			const float Parpadeo = 0.5f + 0.5f * FMath::Sin(Reloj * 7.f);
			Casillas[i]->SetBrushColor(FMath::Lerp(ColorCasillaVacia, FLinearColor(0.55f, 0.38f, 0.1f, 1.f), Parpadeo));
		}
	}

	// Teclas: la marcada late y se ilumina; cada pulsación hace un rebote.
	for (int32 i = 0; i < Teclas.Num(); ++i)
	{
		FTecla& T = Teclas[i];
		T.Pop = FMath::Max(0.f, T.Pop - InDeltaTime * 4.5f);
		const bool bSel = i == Seleccion;
		const float Late = bSel ? 0.07f + 0.03f * FMath::Sin(Reloj * 8.f) : 0.f;
		const float S = 1.f + Late + 0.22f * T.Pop;
		T.Caja->SetRenderScale(FVector2D(S, S));
		FLinearColor Base = T.Accion == EAccion::Borrar ? ColorBorrar : (T.Accion == EAccion::Listo ? ColorListo : ColorTeclaNormal);
		if (bSel)
		{
			Base = FMath::Lerp(Base, ColorTeclaSeleccion, T.Accion == EAccion::Letra ? 0.9f : 0.45f);
		}
		T.Fondo->SetBrushColor(Base);
	}

	// Saludo: pop del texto y salida al terminar.
	if (TSaludo >= 0.f)
	{
		TSaludo += InDeltaTime;
		const float Pop = FMath::Clamp(TSaludo / 0.35f, 0.f, 1.f);
		const float Sc = FMath::InterpEaseOut(0.3f, 1.f, Pop, 2.f) * (1.f + 0.1f * FMath::Sin(Pop * PI)) * (1.f + 0.03f * FMath::Sin(TSaludo * 10.f));
		TxtSaludo->SetRenderScale(FVector2D(Sc, Sc));
		TxtSaludo->SetRenderOpacity(Pop);
		if (!bSaliendo && TSaludo >= SegundosSaludo)
		{
			bSaliendo = true;
			if (AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer()))
			{
				C->NombreConfirmado(Nombre);
			}
		}
	}
}
