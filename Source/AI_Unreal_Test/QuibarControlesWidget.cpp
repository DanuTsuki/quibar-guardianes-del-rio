#include "QuibarControlesWidget.h"
#include "QuibarGlifoWidget.h"
#include "QuibarSelectorController.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UQuibarControlesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarControlesWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Fondo = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Fondo;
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

	// Panel "CONTROLES" (arriba a la derecha, a la altura del panel de mejores puntajes): tres filas glifo + acción.
	// Los glifos cambian solos según el dispositivo en uso (teclado, Xbox, PlayStation), ver UQuibarGlifoWidget.
	UBorder* Placa = QuibarUi::Panel(WidgetTree, FLinearColor(0.10f, 0.05f, 0.02f, 0.82f), 22.f, QuibarUi::Crema, 3.f);
	Placa->SetPadding(FMargin(34.f, 22.f, 34.f, 26.f));
	UVerticalBox* Filas = WidgetTree->ConstructWidget<UVerticalBox>();
	Placa->SetContent(Filas);
	{
		UTextBlock* Titulo = QuibarUi::Texto(WidgetTree, TEXT("CONTROLES"), 34, QuibarUi::Dorado);
		UVerticalBoxSlot* S = Filas->AddChildToVerticalBox(Titulo);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}
	struct FFila { EQuibarAccionUi Accion; const TCHAR* Texto; };
	const FFila Lista[] = {
		{ EQuibarAccionUi::Mover, TEXT("MOVER") },
		{ EQuibarAccionUi::Aceptar, TEXT("ELEGIR") },
		{ EQuibarAccionUi::Volver, TEXT("VOLVER") },
	};
	for (const FFila& F : Lista)
	{
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		// Columna fija para el glifo (la barra espaciadora es más ancha que un botón): los textos quedan alineados.
		USizeBox* Columna = WidgetTree->ConstructWidget<USizeBox>();
		Columna->SetWidthOverride(150.f);
		Columna->SetHeightOverride(64.f);
		UOverlay* Centro = WidgetTree->ConstructWidget<UOverlay>();
		Columna->AddChild(Centro);
		QuibarUi::EnOverlay(Centro, UQuibarGlifoWidget::Crear(WidgetTree, F.Accion, 1.35f), HAlign_Center, VAlign_Center);
		Fila->AddChildToHorizontalBox(Columna)->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* ST = Fila->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, F.Texto, 36, QuibarUi::Crema, ETextJustify::Left));
		ST->SetVerticalAlignment(VAlign_Center);
		ST->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		Filas->AddChildToVerticalBox(Fila)->SetPadding(FMargin(0.f, 6.f));
	}
	Placa->SetRenderTransformPivot(FVector2D(1.f, 0.f));
	Placa->SetRenderOpacity(0.f);
	Placa->SetVisibility(ESlateVisibility::Collapsed);
	Panel = Placa;

	UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Placa);
	S->SetAnchors(FAnchors(1.f, 0.f));
	S->SetAlignment(FVector2D(1.f, 0.f));
	S->SetPosition(FVector2D(-45.f, 125.f));	// misma altura que el panel de mejores puntajes (arriba a la izquierda)
	S->SetAutoSize(true);
}

void UQuibarControlesWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Panel)
	{
		return;
	}
	const AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer());
	const bool bMostrar = C && (C->Fase == EFaseSelector::Niveles || C->Fase == EFaseSelector::Dificultad);
	Visible = FMath::Clamp(Visible + (bMostrar ? 1.f : -1.f) * InDeltaTime * 5.f, 0.f, 1.f);
	const float E = 1.f - FMath::Square(1.f - Visible);
	Panel->SetVisibility(Visible <= 0.f ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	Panel->SetRenderOpacity(E);
	Panel->SetRenderScale(FVector2D(0.92f + 0.08f * E));
	Panel->SetRenderTranslation(FVector2D(60.f * (1.f - E), 0.f));
}
