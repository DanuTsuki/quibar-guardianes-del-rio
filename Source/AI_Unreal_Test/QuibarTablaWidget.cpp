#include "QuibarTablaWidget.h"
#include "QuibarSelectorController.h"
#include "QuibarSaveGame.h"
#include "QuibarPuntaje.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"

namespace
{
	const FLinearColor OroTabla(1.f, 0.82f, 0.2f, 1.f);

	// Medidas de la base T_Sel_Tabla_N* (880x1140 a la mitad; ver SourceArt/Puntajes/componer_tabla.py): placa del título,
	// etiqueta del nivel, 5 filas con medalla y caja de puntaje ya dibujadas. Aquí solo van los textos.
	constexpr float AnchoPanel = 440.f;
	constexpr float AltoPanel = 570.f;
	constexpr float TituloY = 46.f;			// centro de la placa verde
	constexpr float NivelY = 91.f;			// centro de la etiqueta "NIVEL n"
	constexpr float PrimeraFilaY = 158.f;	// centro de la fila 1
	constexpr float SeparacionFila = 76.f;
	constexpr float NombreX = 170.f;		// centro de la zona del nombre (entre la medalla y la caja)
	constexpr float PuntosX = 335.f;		// centro de la caja oscura del puntaje
	constexpr float PieY = 522.f;
	constexpr float EscalaPanel = 0.85f;	// tamaño en pantalla del panel (diseño interno a 440x570)

	// Colores del pack (colores_ui_umg.txt).
	const FLinearColor Crema = FLinearColor::FromSRGBColor(FColor(0xFF, 0xF4, 0xDC));
	const FLinearColor VerdeClaro = FLinearColor::FromSRGBColor(FColor(0xB5, 0xF2, 0x9E));
	const FLinearColor Guion = FLinearColor::FromSRGBColor(FColor(0xC9, 0xA9, 0x7E));
	const FLinearColor PieColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xE7, 0x9B));
	const FLinearColor ColorNivel[] = {
		FLinearColor::FromSRGBColor(FColor(0xE6, 0xFF, 0xE0)),
		FLinearColor::FromSRGBColor(FColor(0xE3, 0xF6, 0xFF)),
		FLinearColor::FromSRGBColor(FColor(0xFF, 0xF1, 0xD6)),
	};

	/** Imagen de tamaño fijo dentro de un lienzo, en coordenadas del panel. */
	UImage* ImagenEn(UWidgetTree* Arbol, UCanvasPanel* Lienzo, UTexture2D* Textura, const FVector2D& Pos, const FVector2D& Tam)
	{
		UImage* I = Arbol->ConstructWidget<UImage>();
		if (Textura)
		{
			FSlateBrush B;
			B.SetResourceObject(Textura);
			B.ImageSize = Tam;
			B.DrawAs = ESlateBrushDrawType::Image;
			I->SetBrush(B);
		}
		UCanvasPanelSlot* S = Lienzo->AddChildToCanvas(I);
		S->SetAnchors(FAnchors(0.f, 0.f));
		S->SetAlignment(FVector2D(0.f, 0.f));
		S->SetPosition(Pos);
		S->SetSize(Tam);
		return I;
	}

	/** Texto dentro de un lienzo, anclado por su centro vertical (alineación horizontal 0 = izquierda, 0.5 = centro, 1 = derecha). */
	/** `Ancho` = espacio máximo: si el texto es más largo se achica para no salirse de su placa o caja. */
	UTextBlock* TextoEn(UWidgetTree* Arbol, UCanvasPanel* Lienzo, const FString& Contenido, int32 Tamano, const FLinearColor& Color,
		const FVector2D& Pos, float AlineacionX, ETextJustify::Type Justificacion, float Ancho)
	{
		UTextBlock* T = QuibarUi::Texto(Arbol, Contenido, Tamano, Color, Justificacion);
		const float Alto = Tamano * 1.7f;
		UCanvasPanelSlot* S = Lienzo->AddChildToCanvas(QuibarUi::Encajar(Arbol, T, Ancho, Alto,
			AlineacionX < 0.25f ? HAlign_Left : AlineacionX > 0.75f ? HAlign_Right : HAlign_Center));
		S->SetAnchors(FAnchors(0.f, 0.f));
		S->SetAlignment(FVector2D(AlineacionX, 0.5f));
		S->SetPosition(Pos);
		S->SetSize(FVector2D(Ancho, Alto));
		return T;
	}
}

void UQuibarTablaWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarTablaWidget::Construir()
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

	UCanvasPanel* Fondo0 = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Fondo0;

	// Lienzo fijo de 1920x1080 escalado a la pantalla, igual que el resto de la interfaz.
	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFit);
	USizeBox* Lienzo = WidgetTree->ConstructWidget<USizeBox>();
	Lienzo->SetWidthOverride(1920.f);
	Lienzo->SetHeightOverride(1080.f);
	UCanvasPanel* Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	Lienzo->AddChild(Raiz);
	Escala->AddChild(Lienzo);
	{
		UCanvasPanelSlot* S = Fondo0->AddChildToCanvas(Escala);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	// El panel completo (fondo + filas + medallas + textos) es un solo bloque de 460x468 que entra y sale animado.
	USizeBox* Placa = WidgetTree->ConstructWidget<USizeBox>();
	Placa->SetWidthOverride(AnchoPanel);
	Placa->SetHeightOverride(AltoPanel);
	UCanvasPanel* Contenido = WidgetTree->ConstructWidget<UCanvasPanel>();
	Placa->AddChild(Contenido);

	UTexture2D* Panel0 = P->PuntajesNivel.IsValidIndex(0) ? P->PuntajesNivel[0].Get() : nullptr;
	Fondo = ImagenEn(WidgetTree, Contenido, Panel0, FVector2D(0.f, 0.f), FVector2D(AnchoPanel, AltoPanel));

	TextoEn(WidgetTree, Contenido, TEXT("MEJORES PUNTAJES"), 26, OroTabla, FVector2D(AnchoPanel * 0.5f, TituloY), 0.5f, ETextJustify::Center, 270.f);
	TxtNivel = TextoEn(WidgetTree, Contenido, TEXT("NIVEL 1"), 22, ColorNivel[0], FVector2D(AnchoPanel * 0.5f, NivelY), 0.5f, ETextJustify::Center, 105.f);
	for (int32 i = 0; i < Filas; ++i)
	{
		const float Y = PrimeraFilaY + SeparacionFila * i;
		TxtNombre.Add(TextoEn(WidgetTree, Contenido, TEXT("---"), 26, Crema, FVector2D(NombreX, Y), 0.5f, ETextJustify::Center, 150.f));
		TxtPuntos.Add(TextoEn(WidgetTree, Contenido, TEXT("---"), 26, OroTabla, FVector2D(PuntosX, Y), 0.5f, ETextJustify::Center, 125.f));
	}
	TextoEn(WidgetTree, Contenido, TEXT("¡Supera el récord del Parque Angostura!"), 16, PieColor, FVector2D(AnchoPanel * 0.5f, PieY), 0.5f, ETextJustify::Center, 340.f);

	Placa->SetRenderTransformPivot(FVector2D(0.f, 0.f));
	Panel = Placa;

	// A 0,85 (374x485) y algo más abajo: así no tapa el letrero "QUÍBAR Y SUS AVENTURAS" ni llega a la tarjeta del nivel.
	UCanvasPanelSlot* S = Raiz->AddChildToCanvas(QuibarUi::Escalado(WidgetTree, Placa, EscalaPanel));
	S->SetAnchors(FAnchors(0.f, 0.f));
	S->SetAlignment(FVector2D(0.f, 0.f));
	S->SetPosition(FVector2D(40.f, 150.f));
	S->SetAutoSize(true);

	Placa->SetRenderOpacity(0.f);
	Placa->SetVisibility(ESlateVisibility::Collapsed);	// oculta del todo hasta que toque mostrarla
}

void UQuibarTablaWidget::Refrescar(const FString& Mapa, int32 IndiceNivel)
{
	const bool bHayMapa = !Mapa.IsEmpty();
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	if (Fondo && P->PuntajesNivel.IsValidIndex(IndiceNivel) && P->PuntajesNivel[IndiceNivel])
	{
		FSlateBrush B;
		B.SetResourceObject(P->PuntajesNivel[IndiceNivel]);
		B.ImageSize = FVector2D(AnchoPanel, AltoPanel);
		B.DrawAs = ESlateBrushDrawType::Image;
		Fondo->SetBrush(B);	// cada nivel trae su etiqueta de color (verde, azul, ámbar)
	}
	if (TxtNivel)
	{
		TxtNivel->SetText(FText::FromString(FString::Printf(TEXT("NIVEL %d"), IndiceNivel + 1)));
		TxtNivel->SetColorAndOpacity(FSlateColor(ColorNivel[FMath::Clamp(IndiceNivel, 0, 2)]));
	}
	const TArray<FRecordData> Top = bHayMapa ? UQuibarSaveGame::ObtenerTopRecords(Mapa) : TArray<FRecordData>();
	for (int32 i = 0; i < Filas; ++i)
	{
		if (Top.IsValidIndex(i))
		{
			const FRecordData& R = Top[i];
			const bool bSinNombre = R.Nombre.IsEmpty() || R.Nombre == TEXT("ANONIMO");
			// Sin nombre se muestra la dificultad jugada (igual que en la pantalla Preparar).
			TxtNombre[i]->SetText(FText::FromString(bSinNombre ? QuibarPuntaje::NombreDificultad(R.Dificultad) : R.Nombre.ToUpper().Left(10)));
			TxtPuntos[i]->SetText(FText::FromString(FString::Printf(TEXT("%d pts"), R.Puntos)));
			TxtPuntos[i]->SetColorAndOpacity(FSlateColor(i == 0 ? OroTabla : VerdeClaro));
			TxtNombre[i]->SetColorAndOpacity(FSlateColor(Crema));
		}
		else
		{
			TxtNombre[i]->SetText(FText::FromString(TEXT("---")));
			TxtPuntos[i]->SetText(FText::FromString(TEXT("---")));
			TxtPuntos[i]->SetColorAndOpacity(FSlateColor(Guion));
			TxtNombre[i]->SetColorAndOpacity(FSlateColor(Guion));
		}
	}
}

void UQuibarTablaWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Panel)
	{
		return;
	}
	Reloj += InDeltaTime;
	const AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer());
	const bool bMostrar = C && (C->Fase == EFaseSelector::Niveles || C->Fase == EFaseSelector::Dificultad);

	if (bMostrar)
	{
		const FString Mapa = C->MapasNiveles.IsValidIndex(C->IndiceNivel) ? C->MapasNiveles[C->IndiceNivel].ToString() : FString();
		const int32 Cantidad = Mapa.IsEmpty() ? 0 : UQuibarSaveGame::ObtenerTopRecords(Mapa).Num();
		const int32 Clave = C->IndiceNivel * 100 + Cantidad;
		if (Clave != ClaveActual)
		{
			if (ClaveActual / 100 != C->IndiceNivel)
			{
				Pop = 0.f;	// cambió de nivel: la placa rebota
			}
			ClaveActual = Clave;
			Refrescar(Mapa, C->IndiceNivel);
		}
	}
	else
	{
		ClaveActual = -1;
	}

	Visible = FMath::Clamp(Visible + (bMostrar ? 1.f : -1.f) * InDeltaTime * 5.f, 0.f, 1.f);
	Pop = FMath::Min(1.f, Pop + InDeltaTime * 4.5f);
	const float E = 1.f - FMath::Square(1.f - Visible);
	const float Rebote = 1.f + 0.05f * FMath::Sin(Pop * PI) * (1.f - Pop);
	Panel->SetVisibility(Visible <= 0.f ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	Panel->SetRenderOpacity(E);
	Panel->SetRenderScale(FVector2D((0.92f + 0.08f * E) * Rebote));
	Panel->SetRenderTranslation(FVector2D(-60.f * (1.f - E), 0.f));
}
