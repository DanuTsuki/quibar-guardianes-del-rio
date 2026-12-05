#include "QuibarFinNivelWidget.h"
#include "QuibarGlifoWidget.h"
#include "QuibarPuntaje.h"
#include "QuibarPlayerController.h"
#include "QuibarGIAcceso.h"
#include "QuibarHudWidget.h"
#include "QuibarSaveGame.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	void AgregarFilaFin(UVerticalBox* Caja, UWidget* Hijo, float Arriba = 6.f)
	{
		UVerticalBoxSlot* S = Caja->AddChildToVerticalBox(Hijo);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, Arriba, 0.f, 0.f));
	}

	UCanvasPanelSlot* AnclarFin(UCanvasPanel* Raiz, UWidget* Hijo, FVector2D Ancla, FVector2D Alineacion, FVector2D Posicion)
	{
		UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Hijo);
		S->SetAnchors(FAnchors(Ancla.X, Ancla.Y));
		S->SetAlignment(Alineacion);
		S->SetPosition(Posicion);
		S->SetAutoSize(true);
		return S;
	}

	FString TiempoTexto(float Segundos)
	{
		return UQuibarSaveGame::FormatearTiempo(Segundos).ToString();
	}
}

UTexture2D* UQuibarFinNivelWidget::IconoLatas() const
{
	return UQuibarUiPack::Get()->Lata;
}

void UQuibarFinNivelWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (WidgetTree && WidgetTree->RootWidget)
	{
		EnlazarElementos();	// viene de un Widget Blueprint (WBP_FinNivel): los elementos ya se enlazaron por nombre
	}
	else
	{
		Construir();		// sin Blueprint: se arma por código
	}
}

void UQuibarFinNivelWidget::EnlazarElementos()
{
	Filas.Reset();
	Valores.Reset();
	for (UWidget* F : { Fila0.Get(), Fila1.Get(), Fila2.Get(), Fila3.Get() })
	{
		if (F)
		{
			F->SetVisibility(ESlateVisibility::Hidden);
			Filas.Add(F);
		}
	}
	for (UTextBlock* V : { Valor0.Get(), Valor1.Get(), Valor2.Get(), Valor3.Get() })
	{
		if (V)
		{
			Valores.Add(V);
		}
	}
	if (Marcador) { Marcador->SetVisibility(ESlateVisibility::SelfHitTestInvisible); }
	if (PanelResumen) { PanelResumen->SetVisibility(ESlateVisibility::Collapsed); }
	if (PlacaTotal) { PlacaTotal->SetVisibility(ESlateVisibility::Hidden); }
	if (TxtPosicion) { TxtPosicion->SetVisibility(ESlateVisibility::Hidden); }
	if (Zorro) { Zorro->SetVisibility(ESlateVisibility::Collapsed); }
	if (PanelBotones) { PanelBotones->SetVisibility(ESlateVisibility::Collapsed); }
	if (BtnSiguiente) { BtnSiguiente->OnClicked.AddDynamic(this, &UQuibarFinNivelWidget::AlPulsarSiguiente); }
	if (BtnRepetir) { BtnRepetir->OnClicked.AddDynamic(this, &UQuibarFinNivelWidget::AlPulsarRepetir); }
}

void UQuibarFinNivelWidget::EnlazarMarcador()
{
	if (TxtLatas && TxtPuntos)
	{
		return;
	}
	const UUserWidget* Sub = Cast<UUserWidget>(Marcador);
	if (!Sub || !Sub->WidgetTree)
	{
		return;
	}
	if (!TxtLatas) { TxtLatas = Cast<UTextBlock>(Sub->WidgetTree->FindWidget(TEXT("TxtLatas"))); }
	if (!TxtPuntos) { TxtPuntos = Cast<UTextBlock>(Sub->WidgetTree->FindWidget(TEXT("TxtPuntos"))); }
}

void UQuibarFinNivelWidget::Construir()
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

	// Todo se diseña en un lienzo fijo de 1920x1080 que se escala entero a la pantalla (cualquier proporción).
	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFit);
	USizeBox* Lienzo = WidgetTree->ConstructWidget<USizeBox>();
	Lienzo->SetWidthOverride(1920.f);
	Lienzo->SetHeightOverride(1080.f);
	Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	Lienzo->AddChild(Raiz);
	Escala->AddChild(Lienzo);
	WidgetTree->RootWidget = Escala;

	// --- Marcador durante el lanzamiento (debajo del HUD) ---
	UOverlay* Placa = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(Placa, QuibarUi::ImagenTam(WidgetTree, P->MarcoPlaca, 900.f, 460.f));
	UVerticalBox* Textos = WidgetTree->ConstructWidget<UVerticalBox>();
	AgregarFilaFin(Textos, QuibarUi::Texto(WidgetTree, TEXT("¡A LA BASURA, AL TARRO!"), 34, QuibarUi::Crema), 0.f);
	TxtLatas = QuibarUi::Texto(WidgetTree, TEXT("LATAS  0"), 44, QuibarUi::Blanco);
	AgregarFilaFin(Textos, TxtLatas, 2.f);
	TxtPuntos = QuibarUi::Texto(WidgetTree, TEXT("0 PUNTOS"), 70, QuibarUi::Dorado);
	TxtPuntos->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	AgregarFilaFin(Textos, TxtPuntos, 0.f);
	// Subidos dentro de la madera: el cartel tiene hojas abajo y el puntaje se salía por el borde.
	QuibarUi::EnOverlay(Placa, Textos, HAlign_Center, VAlign_Center, FMargin(0.f, 0.f, 0.f, 70.f));
	Marcador = Placa;
	AnclarFin(Raiz, Placa, FVector2D(0.f, 0.f), FVector2D(0.5f, 0.f), FVector2D(960.f, 170.f));

	// --- Resumen: tablero de madera con cinta de título ---
	UOverlay* Tablero = WidgetTree->ConstructWidget<UOverlay>();
	UImage* ImagenTablero = nullptr;
	QuibarUi::EnOverlay(Tablero, QuibarUi::ImagenTam(WidgetTree, P->PanelVictoria, 1400.f, 640.f, &ImagenTablero));
	QuibarUi::Marco9(ImagenTablero, P->PanelVictoria, FMargin(0.2f));

	UVerticalBox* Contenido = WidgetTree->ConstructWidget<UVerticalBox>();
	TArray<FString> Etiquetas = { TEXT("Tiempo de carrera") };
	TArray<UTexture2D*> Iconos = { P->Estrella };
	if (UsaFilaPinas())
	{
		Etiquetas.Add(TEXT("Piñas"));
		Iconos.Add(P->Pina);
	}
	Etiquetas.Add(EtiquetaLatas());
	Iconos.Add(IconoLatas());
	Etiquetas.Add(TEXT("Bono de rapidez"));
	Iconos.Add(P->Cronometro);
	for (int32 i = 0; i < Etiquetas.Num(); ++i)
	{
		USizeBox* Alto = WidgetTree->ConstructWidget<USizeBox>();
		Alto->SetWidthOverride(1080.f);
		Alto->SetHeightOverride(66.f);
		UBorder* Fondo = QuibarUi::Panel(WidgetTree, FLinearColor(0.13f, 0.06f, 0.02f, 0.88f), 16.f, FLinearColor(0.45f, 0.26f, 0.1f, 1.f), 3.f);
		Fondo->SetPadding(FMargin(22.f, 4.f));
		Fondo->SetVerticalAlignment(VAlign_Center);
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		UHorizontalBoxSlot* SI = Fila->AddChildToHorizontalBox(QuibarUi::ImagenTam(WidgetTree, Iconos[i], 58.f, 58.f));
		SI->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* SE = Fila->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, Etiquetas[i], 42, QuibarUi::Crema, ETextJustify::Left));
		SE->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SE->SetVerticalAlignment(VAlign_Center);
		SE->SetPadding(FMargin(18.f, 0.f));
		UTextBlock* Valor = QuibarUi::Texto(WidgetTree, TEXT(""), 42, QuibarUi::Dorado, ETextJustify::Right);
		UHorizontalBoxSlot* SV = Fila->AddChildToHorizontalBox(Valor);
		SV->SetVerticalAlignment(VAlign_Center);
		Fondo->SetContent(Fila);
		Alto->AddChild(Fondo);
		Alto->SetVisibility(ESlateVisibility::Hidden);
		Filas.Add(Alto);
		Valores.Add(Valor);
		AgregarFilaFin(Contenido, Alto, i == 0 ? 0.f : 6.f);
	}

	// Total dentro del tablero, debajo de las filas.
	USizeBox* CajaTotal = WidgetTree->ConstructWidget<USizeBox>();
	CajaTotal->SetWidthOverride(760.f);
	CajaTotal->SetHeightOverride(100.f);
	UBorder* FondoTotal = QuibarUi::Panel(WidgetTree, FLinearColor(0.45f, 0.2f, 0.04f, 0.97f), 56.f, FLinearColor(1.f, 0.78f, 0.2f, 1.f), 7.f);
	FondoTotal->SetHorizontalAlignment(HAlign_Center);
	FondoTotal->SetVerticalAlignment(VAlign_Center);
	TxtTotal = QuibarUi::Texto(WidgetTree, TEXT("0 PUNTOS"), 68, QuibarUi::Dorado);
	TxtTotal->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	FondoTotal->SetContent(TxtTotal);
	CajaTotal->AddChild(FondoTotal);
	CajaTotal->SetVisibility(ESlateVisibility::Hidden);
	PlacaTotal = CajaTotal;
	AgregarFilaFin(Contenido, CajaTotal, 12.f);

	TxtPosicion = QuibarUi::Texto(WidgetTree, TEXT(""), 32, QuibarUi::Verde);
	TxtPosicion->SetVisibility(ESlateVisibility::Hidden);
	AgregarFilaFin(Contenido, TxtPosicion, 6.f);
	QuibarUi::EnOverlay(Tablero, Contenido, HAlign_Center, VAlign_Top, FMargin(0.f, 128.f, 0.f, 0.f));

	UOverlay* Cinta = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(Cinta, QuibarUi::ImagenTam(WidgetTree, P->CintaTitulo, 1000.f, 279.f));
	// Título en arco (semicircular) para que siga la curva de la cinta: cada letra se inclina y baja según su distancia al centro.
	{
		const FString Titulo = TituloNivel();
		const float Radio = 800.f;
		const float AnchoLetra = 30.f;
		UHorizontalBox* Arco = WidgetTree->ConstructWidget<UHorizontalBox>();
		const int32 N = Titulo.Len();
		for (int32 i = 0; i < N; ++i)
		{
			UTextBlock* Letra = QuibarUi::Texto(WidgetTree, Titulo.Mid(i, 1), 50, QuibarUi::Crema);
			const float X = (i - (N - 1) * 0.5f) * AnchoLetra;
			const float Seno = FMath::Clamp(X / Radio, -0.9f, 0.9f);
			Letra->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			Letra->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Asin(Seno)));
			Letra->SetRenderTranslation(FVector2D(0.f, Radio - FMath::Sqrt(Radio * Radio - X * X)));
			Arco->AddChildToHorizontalBox(Letra);
		}
		QuibarUi::EnOverlay(Cinta, Arco, HAlign_Center, VAlign_Center, FMargin(0.f, 0.f, 0.f, 62.f));
	}
	QuibarUi::EnOverlay(Tablero, Cinta, HAlign_Center, VAlign_Top, FMargin(0.f, -100.f, 0.f, 0.f));

	Tablero->SetVisibility(ESlateVisibility::Collapsed);
	PanelResumen = Tablero;
	AnclarFin(Raiz, Tablero, FVector2D(0.f, 0.f), FVector2D(0.5f, 0.f), FVector2D(960.f, 215.f));	// más abajo: la cinta del título ya no se corta arriba

	// --- Quíbar celebrando (aparece con el total) ---
	USizeBox* CajaZorro = QuibarUi::ImagenTam(WidgetTree, P->Zorro, 340.f, 456.f);
	CajaZorro->SetRenderTransformPivot(FVector2D(0.5f, 1.f));
	CajaZorro->SetVisibility(ESlateVisibility::Collapsed);
	Zorro = CajaZorro;
	AnclarFin(Raiz, CajaZorro, FVector2D(0.f, 0.f), FVector2D(0.5f, 1.f), FVector2D(1750.f, 920.f));

	// --- Botones ---
	// Cada botón sin texto: [tecla / mando]  [símbolo grande] (avanzar o repetir).
	auto NuevoBoton = [&](UTexture2D* Fondo, const FString& /*Etiqueta*/, UTexture2D* Tecla, float AnchoTecla, float AltoTecla, EQuibarAccionUi AccionMando, UTexture2D* Simbolo, TObjectPtr<UButton>& Destino) -> UWidget*
	{
		Destino = WidgetTree->ConstructWidget<UButton>();
		FButtonStyle Estilo;
		FSlateBrush Vacio;
		Vacio.DrawAs = ESlateBrushDrawType::NoDrawType;
		Estilo.SetNormal(Vacio).SetHovered(Vacio).SetPressed(Vacio).SetDisabled(Vacio);
		Destino->SetStyle(Estilo);

		UOverlay* Ov = WidgetTree->ConstructWidget<UOverlay>();
		QuibarUi::EnOverlay(Ov, QuibarUi::ImagenTam(WidgetTree, Fondo, 730.f, 260.f));	// más largo que alto para que quepan las teclas

		// Contenido centrado en el botón y grande para que se lea qué pulsar.
		const float Esc = 2.1f;
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		auto Centrado = [](UHorizontalBoxSlot* S, FMargin Margen) { S->SetVerticalAlignment(VAlign_Center); S->SetPadding(Margen); };
		Centrado(Fila->AddChildToHorizontalBox(QuibarUi::ImagenTam(WidgetTree, Tecla, AnchoTecla * Esc, AltoTecla * Esc)), FMargin(0.f));
		Centrado(Fila->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("/"), 60, QuibarUi::Crema)), FMargin(12.f, 0.f));
		Centrado(Fila->AddChildToHorizontalBox(UQuibarGlifoWidget::Crear(WidgetTree, AccionMando, Esc, true)), FMargin(0.f));	// A/B o X/O según el mando
		Centrado(Fila->AddChildToHorizontalBox(QuibarUi::ImagenTam(WidgetTree, Simbolo, 100.f, 100.f)), FMargin(20.f, 0.f, 0.f, 0.f));
		// La cara del botón queda más abajo que el centro de la imagen (las hojas ocupan arriba): se baja el contenido.
		QuibarUi::EnOverlay(Ov, Fila, HAlign_Center, VAlign_Center, FMargin(24.f, 10.f, 0.f, 0.f));
		if (UButtonSlot* BS = Cast<UButtonSlot>(Destino->AddChild(Ov)))
		{
			BS->SetPadding(FMargin(0.f));
		}
		return Destino;
	};

	UHorizontalBox* FilaBotones = WidgetTree->ConstructWidget<UHorizontalBox>();
	FilaBotones->AddChildToHorizontalBox(NuevoBoton(P->BtnTurquesa, TextoSiguiente(), P->TeclaEspacio, 88.f, 34.f, EQuibarAccionUi::Aceptar, P->IconoAvanzar, BtnSiguiente))->SetPadding(FMargin(0.f, 0.f, 4.f, 0.f));
	FilaBotones->AddChildToHorizontalBox(NuevoBoton(P->BtnNaranja, TEXT("Jugar de nuevo"), P->TeclaEsc, 40.f, 38.f, EQuibarAccionUi::Volver, P->IconoRepetir, BtnRepetir))->SetPadding(FMargin(4.f, 0.f, 0.f, 0.f));
	BtnSiguiente->OnClicked.AddDynamic(this, &UQuibarFinNivelWidget::AlPulsarSiguiente);
	BtnRepetir->OnClicked.AddDynamic(this, &UQuibarFinNivelWidget::AlPulsarRepetir);
	FilaBotones->SetVisibility(ESlateVisibility::Collapsed);
	PanelBotones = FilaBotones;
	AnclarFin(Raiz, FilaBotones, FVector2D(0.f, 0.f), FVector2D(0.5f, 1.f), FVector2D(960.f, 1075.f));
}

void UQuibarFinNivelWidget::Configurar(int32 InTotalLatas, int32 InPuntosPorLata)
{
	EnlazarMarcador();
	TotalLatas = InTotalLatas;
	PuntosPorLata = InPuntosPorLata;
	Latas = 0;
	PuntosObjetivo = 0.f;
	PuntosMostrados = 0.f;
	if (TxtLatas)
	{
		TxtLatas->SetText(FText::FromString(FString::Printf(TEXT("LATAS  0 / %d"), TotalLatas)));
	}
	if (TxtPuntos)
	{
		TxtPuntos->SetText(FText::FromString(TEXT("0 PUNTOS")));
	}
}

void UQuibarFinNivelWidget::SumarLata()
{
	EnlazarMarcador();
	++Latas;
	PuntosObjetivo = static_cast<float>(Latas * PuntosPorLata);
	Rebote = 1.f;
	if (TxtLatas)
	{
		TxtLatas->SetText(FText::FromString(FString::Printf(TEXT("LATAS  %d / %d"), Latas, TotalLatas)));
	}

	// "+N" flotante que sube y se desvanece.
	if (Raiz && WidgetTree)
	{
		UTextBlock* Mas = QuibarUi::Texto(WidgetTree, FString::Printf(TEXT("+%d"), PuntosPorLata), 76, QuibarUi::Verde);
		UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Mas);
		S->SetAnchors(FAnchors(0.f, 0.f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetPosition(FVector2D(960.f + FMath::FRandRange(-260.f, 260.f), 760.f));	// nace abajo y sube sin tapar el marcador
		S->SetAutoSize(true);
		FPopup Nuevo;
		Nuevo.Texto = Mas;
		Popups.Add(Nuevo);
	}
}

void UQuibarFinNivelWidget::MostrarResumen(const FQuibarResumenFin& R)
{
	if (bResumen)
	{
		return;
	}
	bResumen = true;
	Reloj = 0.f;
	TotalFinal = R.Total;

	// El HUD de partida se esconde mientras se ve el resumen.
	TArray<UUserWidget*> Huds;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Huds, UQuibarHudWidget::StaticClass(), true);
	for (UUserWidget* W : Huds)
	{
		if (UQuibarHudWidget* Hud = Cast<UQuibarHudWidget>(W))
		{
			Hud->SetOculto(true);
		}
	}

	if (Marcador) { Marcador->SetVisibility(ESlateVisibility::Collapsed); }
	if (PanelResumen) { PanelResumen->SetVisibility(ESlateVisibility::SelfHitTestInvisible); }

	auto Poner = [&](int32 i, const FString& S)
	{
		if (Valores.IsValidIndex(i)) { Valores[i]->SetText(FText::FromString(S)); }
	};
	int32 Fila = 0;
	Poner(Fila++, TiempoTexto(R.TiempoSegundos));
	if (UsaFilaPinas())
	{
		Poner(Fila++, FString::Printf(TEXT("%d  →  +%d"), R.Pinas, R.PuntosPinas));
	}
	Poner(Fila++, FString::Printf(TEXT("%d  →  +%d"), R.Latas, R.PuntosLatas));
	Poner(Fila++, FString::Printf(TEXT("%d s  →  +%d"), R.SegundosRestantes, R.BonoTiempo));
	if (TxtTotal) { TxtTotal->SetText(FText::FromString(TEXT("0 PUNTOS"))); }
	if (TxtPosicion)
	{
		// Dificultad y multiplicador (el total ya lo incluye) + puesto en la tabla de puntajes.
		FString Dif = FString::Printf(TEXT("%s ×%s"), *QuibarPuntaje::NombreDificultad(R.Dificultad), *FString::SanitizeFloat(R.Multiplicador).Replace(TEXT("."), TEXT(",")));
		if (!AQuibarSelectorController::NombreJugador.IsEmpty())
		{
			Dif = AQuibarSelectorController::NombreJugador + TEXT(" · ") + Dif;
		}
		TxtPosicion->SetText(FText::FromString(R.Posicion > 0
			? FString::Printf(TEXT("%s · ¡Puesto %d en la tabla!"), *Dif, R.Posicion)
			: Dif));
	}
}

void UQuibarFinNivelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	EnlazarMarcador();

	// Puntos del marcador subiendo con rebote.
	if (!bResumen && TxtPuntos)
	{
		Rebote = FMath::Max(0.f, Rebote - InDeltaTime * 3.5f);
		const float Escala = 1.f + 0.3f * Rebote;
		TxtPuntos->SetRenderScale(FVector2D(Escala, Escala));
		const float Antes = PuntosMostrados;
		PuntosMostrados = FMath::FInterpConstantTo(PuntosMostrados, PuntosObjetivo, InDeltaTime, FMath::Max(80.f, (PuntosObjetivo - PuntosMostrados) * 6.f));
		if (FMath::FloorToInt(Antes) != FMath::FloorToInt(PuntosMostrados))
		{
			TxtPuntos->SetText(FText::FromString(FString::Printf(TEXT("%d PUNTOS"), FMath::FloorToInt(PuntosMostrados))));
		}
	}

	// "+N" flotantes.
	for (int32 i = Popups.Num() - 1; i >= 0; --i)
	{
		FPopup& Pop = Popups[i];
		Pop.Edad += InDeltaTime;
		if (UTextBlock* T = Pop.Texto.Get())
		{
			T->SetRenderTranslation(FVector2D(0.f, -Pop.Edad * 170.f));
			T->SetRenderOpacity(FMath::Clamp(1.2f - Pop.Edad, 0.f, 1.f));
			if (Pop.Edad < 1.3f) { continue; }
			T->RemoveFromParent();
		}
		Popups.RemoveAtSwap(i);
	}

	if (!bResumen)
	{
		return;
	}

	// Resumen: filas una a una, luego el total contando (con Quíbar celebrando) y al final los botones.
	Reloj += InDeltaTime;
	while (FilasVisibles < Filas.Num() && Reloj >= 0.4f + 0.6f * FilasVisibles)
	{
		Filas[FilasVisibles]->SetVisibility(ESlateVisibility::HitTestInvisible);
		++FilasVisibles;
	}
	const float InicioTotal = 0.4f + 0.6f * Filas.Num() + 0.3f;
	if (Reloj >= InicioTotal)
	{
		if (PlacaTotal) { PlacaTotal->SetVisibility(ESlateVisibility::HitTestInvisible); }
		const float Avance = FMath::Clamp((Reloj - InicioTotal) / 1.4f, 0.f, 1.f);
		if (TxtTotal) { TxtTotal->SetText(FText::FromString(FString::Printf(TEXT("%d PUNTOS"), FMath::RoundToInt(TotalFinal * Avance)))); }

		// Quíbar entra con un pequeño rebote.
		if (Zorro) { Zorro->SetVisibility(ESlateVisibility::HitTestInvisible); }
		const float Entrada = FMath::Clamp((Reloj - InicioTotal) / 0.5f, 0.f, 1.f);
		const float Rebota = 1.f + 0.12f * FMath::Sin(Entrada * PI);
		const float EscalaZorro = FMath::InterpEaseOut(0.4f, 1.f, Entrada, 2.f) * Rebota;
		if (Zorro)
		{
			Zorro->SetRenderScale(FVector2D(EscalaZorro, EscalaZorro));
			Zorro->SetRenderOpacity(Entrada);
		}

		if (Avance >= 1.f)
		{
			const float Latido = 1.f + 0.05f * FMath::Sin((Reloj - InicioTotal) * 6.f);
			if (TxtTotal) { TxtTotal->SetRenderScale(FVector2D(Latido, Latido)); }
			if (TxtPosicion) { TxtPosicion->SetVisibility(ESlateVisibility::HitTestInvisible); }
		}
	}
	const float InicioBotones = InicioTotal + 1.8f;
	if (!bBotonesListos && Reloj >= InicioBotones)
	{
		bBotonesListos = true;
		if (PanelBotones) { PanelBotones->SetVisibility(ESlateVisibility::Visible); }
		if (APlayerController* PC = GetOwningPlayer())
		{
			FInputModeUIOnly Modo;
			Modo.SetWidgetToFocus(TakeWidget());
			Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Modo);
		}
		SetKeyboardFocus();
	}
	if (bBotonesListos && !bSaliendo && Reloj >= InicioBotones + EsperaSinElegir)
	{
		AlPulsarRepetir();
	}
}

FReply UQuibarFinNivelWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!bBotonesListos || bSaliendo || InKeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}
	const FKey Tecla = InKeyEvent.GetKey();
	if (Tecla == EKeys::SpaceBar || Tecla == EKeys::Enter || Tecla == EKeys::Gamepad_FaceButton_Bottom)
	{
		AlPulsarSiguiente();
		return FReply::Handled();
	}
	if (Tecla == EKeys::Escape || Tecla == EKeys::Gamepad_FaceButton_Right)
	{
		AlPulsarRepetir();
		return FReply::Handled();
	}
	return FReply::Handled();
}

void UQuibarFinNivelWidget::AlPulsarSiguiente()
{
	IrANivel(NivelSiguiente, true);
}

void UQuibarFinNivelWidget::AlPulsarRepetir()
{
	IrANivel(NivelInicio, true);
}

void UQuibarFinNivelWidget::IrANivel(FName Nivel, bool bReiniciarPartida)
{
	if (bSaliendo)
	{
		return;
	}
	bSaliendo = true;
	if (bReiniciarPartida)
	{
		// Pone a cero vidas, tiempo, basura y la bandera Meta antes de cambiar de mapa.
		QuibarGI::Llamar(UGameplayStatics::GetGameInstance(this), TEXT("ReiniciarPartida"));
	}
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
	}
	// Kiosco: al terminar el nivel siempre se vuelve al selector (círculo + carga), para que juegue otro visitante.
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(GetOwningPlayer()))
	{
		QPC->VolverAlSelector(true);
		return;
	}
	UGameplayStatics::OpenLevel(this, Nivel);
}
