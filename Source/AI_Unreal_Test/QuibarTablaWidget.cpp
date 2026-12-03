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

	// Medidas del pack (set hud selector): el panel armado es de 460x468 y trae título, "NIVEL n" y pie dibujados.
	constexpr float AnchoPanel = 460.f;
	constexpr float AltoPanel = 468.f;
	constexpr float PrimeraFilaY = 113.f;	// borde superior de la fila 1 dentro del panel
	constexpr float SeparacionFila = 58.f;
	const FVector2D TamFila(404.f, 52.f);
	constexpr float FilaX = 28.f;
	constexpr float MedallaX = 40.f;
	constexpr float NombreX = 183.f;		// centro de la zona del nombre (entre la medalla y la cápsula)
	constexpr float PuntosX = 350.f;		// centro de la cápsula oscura del puntaje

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
	UTextBlock* TextoEn(UWidgetTree* Arbol, UCanvasPanel* Lienzo, const FString& Contenido, int32 Tamano, const FLinearColor& Color,
		const FVector2D& Pos, float AlineacionX, ETextJustify::Type Justificacion)
	{
		UTextBlock* T = QuibarUi::Texto(Arbol, Contenido, Tamano, Color, Justificacion);
		UCanvasPanelSlot* S = Lienzo->AddChildToCanvas(T);
		S->SetAnchors(FAnchors(0.f, 0.f));
		S->SetAlignment(FVector2D(AlineacionX, 0.5f));
		S->SetPosition(Pos);
		S->SetAutoSize(true);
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

	for (int32 i = 0; i < Filas; ++i)
	{
		const float Y = PrimeraFilaY + SeparacionFila * i;
		// Los paneles de los niveles 1 y 2 traen filas de ejemplo con nombres dibujados que la barra (semitransparente)
		// no tapa del todo: se pone debajo un rectángulo marrón opaco para borrarlos.
		{
			UImage* Tapa = WidgetTree->ConstructWidget<UImage>();
			Tapa->SetBrush(FSlateColorBrush(FLinearColor(0.11f, 0.055f, 0.03f, 1.f)));
			UCanvasPanelSlot* ST = Contenido->AddChildToCanvas(Tapa);
			ST->SetAnchors(FAnchors(0.f, 0.f));
			ST->SetAlignment(FVector2D(0.f, 0.f));
			ST->SetPosition(FVector2D(FilaX + 3.f, Y + 3.f));
			ST->SetSize(FVector2D(TamFila.X - 6.f, TamFila.Y - 6.f));
		}
		ImagenEn(WidgetTree, Contenido, P->FilaPuntaje, FVector2D(FilaX, Y), TamFila);
		UTexture2D* Medalla = P->MedallasPuesto.IsValidIndex(i) ? P->MedallasPuesto[i].Get() : nullptr;
		ImagenEn(WidgetTree, Contenido, Medalla, FVector2D(MedallaX, Y + 2.f), FVector2D(48.f, 48.f));
		TxtNombre.Add(TextoEn(WidgetTree, Contenido, TEXT("---"), 26, QuibarUi::Blanco, FVector2D(NombreX, Y + TamFila.Y * 0.5f), 0.5f, ETextJustify::Center));
		TxtPuntos.Add(TextoEn(WidgetTree, Contenido, TEXT("---"), 26, OroTabla, FVector2D(PuntosX, Y + TamFila.Y * 0.5f), 0.5f, ETextJustify::Center));
	}

	Placa->SetRenderTransformPivot(FVector2D(0.f, 0.f));
	Panel = Placa;

	UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Placa);
	S->SetAnchors(FAnchors(0.f, 0.f));
	S->SetAlignment(FVector2D(0.f, 0.f));
	S->SetPosition(FVector2D(45.f, 125.f));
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
		Fondo->SetBrush(B);	// cada nivel trae su propio título ("NIVEL 1/2/3")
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
			TxtPuntos[i]->SetColorAndOpacity(FSlateColor(i == 0 ? OroTabla : QuibarUi::Verde));
			TxtNombre[i]->SetColorAndOpacity(FSlateColor(QuibarUi::Blanco));
		}
		else
		{
			TxtNombre[i]->SetText(FText::FromString(TEXT("---")));
			TxtPuntos[i]->SetText(FText::FromString(TEXT("---")));
			TxtPuntos[i]->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.4f)));
			TxtNombre[i]->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.4f)));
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
