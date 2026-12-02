#include "QuibarControlesWidget.h"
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
	const UQuibarUiPack* P = UQuibarUiPack::Get();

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

	// Panel "Controles de navegación" (opción C del pack): una sola imagen con las tres filas (mover / elegir / volver),
	// arriba a la derecha, a la misma altura que el panel de mejores puntajes (la tarjeta del nivel va abajo al centro).
	const float AnchoImg = 514.f;
	const float AltoImg = 314.f;
	UImage* Placa = WidgetTree->ConstructWidget<UImage>();
	if (P->ControlesPanel)
	{
		FSlateBrush B;
		B.SetResourceObject(P->ControlesPanel);
		B.ImageSize = FVector2D(AnchoImg, AltoImg);
		B.DrawAs = ESlateBrushDrawType::Image;
		Placa->SetBrush(B);
	}
	Placa->SetRenderTransformPivot(FVector2D(1.f, 0.f));
	Placa->SetRenderOpacity(0.f);
	Placa->SetVisibility(ESlateVisibility::Collapsed);
	Panel = Placa;

	UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Placa);
	S->SetAnchors(FAnchors(1.f, 0.f));
	S->SetAlignment(FVector2D(1.f, 0.f));
	S->SetPosition(FVector2D(-45.f, 125.f));	// misma altura que el panel de mejores puntajes (arriba a la izquierda)
	S->SetSize(FVector2D(AnchoImg, AltoImg));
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
