#include "QuibarCansadoWidget.h"

#include "QuibarUiHelpers.h"
#include "QuibarGlifoWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UQuibarCansadoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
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

	// Velo oscuro sobre la escena.
	QuibarUi::EnOverlay(Raiz, QuibarUi::Panel(WidgetTree, FLinearColor(0.f, 0.04f, 0.08f, 0.62f), 0.f), HAlign_Fill, VAlign_Fill);

	// Tarjeta central (es el `Panel` que anima la clase base).
	UBorder* Tarjeta = QuibarUi::Panel(WidgetTree, FLinearColor(0.07f, 0.17f, 0.15f, 0.95f), 40.f, QuibarUi::Dorado, 6.f);
	Tarjeta->SetPadding(FMargin(70.f, 46.f));
	Panel = Tarjeta;

	UVerticalBox* Caja = WidgetTree->ConstructWidget<UVerticalBox>();
	Tarjeta->SetContent(Caja);

	auto Linea = [&](UWidget* W, float ArribaPx)
	{
		UVerticalBoxSlot* S = Caja->AddChildToVerticalBox(W);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, ArribaPx, 0.f, 0.f));
	};

	Linea(QuibarUi::Texto(WidgetTree, TEXT("¡Quíbar se cansó!"), 76, QuibarUi::Dorado), 0.f);
	Linea(QuibarUi::Texto(WidgetTree, TEXT("Se acabó el tiempo"), 44, QuibarUi::Crema), 10.f);
	Linea(QuibarUi::Texto(WidgetTree, TEXT("¡Descansa un momento y vuelve a intentarlo!"), 30, QuibarUi::Crema), 18.f);

	UButton* Boton = WidgetTree->ConstructWidget<UButton>();
	Boton->SetBackgroundColor(FLinearColor(0.95f, 0.62f, 0.12f, 1.f));
	Boton->SetContent(QuibarUi::Texto(WidgetTree, TEXT("VOLVER A INTENTAR"), 40, QuibarUi::Blanco));
	BotonReintentar = Boton;
	Linea(Boton, 34.f);

	{
		UHorizontalBox* Ayuda = WidgetTree->ConstructWidget<UHorizontalBox>();
		Ayuda->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("ESPACIO · ENTER · "), 24, QuibarUi::Crema))->SetVerticalAlignment(VAlign_Center);
		Ayuda->AddChildToHorizontalBox(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar, 0.8f, true))->SetVerticalAlignment(VAlign_Center);
		Linea(Ayuda, 14.f);
	}

	QuibarUi::EnOverlay(Raiz, Tarjeta, HAlign_Center, VAlign_Center);
}
