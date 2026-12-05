#include "QuibarCortarRedWidget.h"
#include "QuibarGlifoWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"

#include "QuibarUiHelpers.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UQuibarCortarRedWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarCortarRedWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Raiz = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Raiz;

	UVerticalBox* Caja = WidgetTree->ConstructWidget<UVerticalBox>();
	Contenedor = Caja;

	UTextBlock* Titulo = QuibarUi::Texto(WidgetTree, TEXT("¡CORTA LA RED!"), 46, QuibarUi::Dorado);
	Caja->AddChildToVerticalBox(Titulo)->SetHorizontalAlignment(HAlign_Center);

	// Barra: fondo oscuro con un relleno que se estira desde la izquierda.
	USizeBox* Barra = WidgetTree->ConstructWidget<USizeBox>();
	Barra->SetWidthOverride(560.f);
	Barra->SetHeightOverride(36.f);
	UOverlay* Interior = WidgetTree->ConstructWidget<UOverlay>();
	Barra->AddChild(Interior);
	QuibarUi::EnOverlay(Interior, QuibarUi::Panel(WidgetTree, FLinearColor(0.f, 0.05f, 0.1f, 0.75f), 18.f, QuibarUi::Contorno, 3.f), HAlign_Fill, VAlign_Fill);
	Relleno = QuibarUi::Panel(WidgetTree, QuibarUi::Dorado, 14.f);
	Relleno->SetRenderTransformPivot(FVector2D(0.f, 0.5f));
	QuibarUi::EnOverlay(Interior, Relleno, HAlign_Fill, VAlign_Fill, FMargin(4.f));
	UVerticalBoxSlot* SlotBarra = Caja->AddChildToVerticalBox(Barra);
	SlotBarra->SetHorizontalAlignment(HAlign_Center);
	SlotBarra->SetPadding(FMargin(0.f, 10.f, 0.f, 10.f));

	UHorizontalBox* Ayuda = WidgetTree->ConstructWidget<UHorizontalBox>();
	Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("Pulsa ESPACIO, ENTER o "), 26, QuibarUi::Crema))->SetVerticalAlignment(VAlign_Center);
	Ayuda->AddChildToHorizontalBox(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar, 0.85f, true))->SetVerticalAlignment(VAlign_Center);	// A o X según el mando
	Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT(" rápido"), 26, QuibarUi::Crema))->SetVerticalAlignment(VAlign_Center);
	Caja->AddChildToVerticalBox(Ayuda)->SetHorizontalAlignment(HAlign_Center);

	Caja->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	QuibarUi::EnOverlay(Raiz, Caja, HAlign_Center, VAlign_Bottom, FMargin(0.f, 0.f, 0.f, 90.f));
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Relleno->SetRenderScale(FVector2D(0.f, 1.f));
}

void UQuibarCortarRedWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	Reloj += Dt;
	Mostrado = FMath::FInterpTo(Mostrado, Objetivo, Dt, 14.f);
	Pulso = FMath::FInterpConstantTo(Pulso, 0.f, Dt, 6.f);
	if (Relleno)
	{
		Relleno->SetRenderScale(FVector2D(FMath::Max(Mostrado, 0.001f), 1.f));
	}
	if (Contenedor)
	{
		// Latido suave de aviso + golpe al pulsar.
		const float Escala = 1.f + 0.02f * FMath::Sin(Reloj * 6.f) + 0.07f * Pulso;
		Contenedor->SetRenderScale(FVector2D(Escala, Escala));
	}
}
