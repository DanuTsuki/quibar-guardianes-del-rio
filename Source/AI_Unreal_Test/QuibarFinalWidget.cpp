#include "QuibarFinalWidget.h"
#include "QuibarPlayerController.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/OutputDeviceNull.h"
#include "QuibarUiHelpers.h"

void UQuibarFinalWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarFinalWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}
	UCanvasPanel* Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Raiz;

	// Velo oscuro de fondo.
	UBorder* Velo = QuibarUi::Panel(WidgetTree, FLinearColor(0.f, 0.05f, 0.1f, 0.55f), 0.f);
	UCanvasPanelSlot* SVelo = Raiz->AddChildToCanvas(Velo);
	SVelo->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	SVelo->SetOffsets(FMargin(0.f));

	// Tarjeta central.
	UBorder* Caja = QuibarUi::Panel(WidgetTree, FLinearColor(0.05f, 0.32f, 0.45f, 0.92f), 36.f, QuibarUi::Dorado, 6.f);
	Caja->SetPadding(FMargin(70.f, 46.f));
	UCanvasPanelSlot* SCaja = Raiz->AddChildToCanvas(Caja);
	SCaja->SetAnchors(FAnchors(0.5f, 0.5f));
	SCaja->SetAlignment(FVector2D(0.5f, 0.5f));
	SCaja->SetPosition(FVector2D::ZeroVector);
	SCaja->SetAutoSize(true);
	Tarjeta = Caja;

	UVerticalBox* Columna = WidgetTree->ConstructWidget<UVerticalBox>();
	Caja->SetContent(Columna);

	auto Agregar = [Columna](UWidget* W, float Abajo)
	{
		UVerticalBoxSlot* S = Columna->AddChildToVerticalBox(W);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 0.f, Abajo));
	};
	Agregar(QuibarUi::Texto(WidgetTree, Titulo, 84, QuibarUi::Dorado), 22.f);
	Agregar(QuibarUi::Texto(WidgetTree, Mensaje, 38, QuibarUi::Crema), 34.f);
	Agregar(QuibarUi::Texto(WidgetTree, Indicacion, 30, QuibarUi::Verde), 0.f);
}

void UQuibarFinalWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	Tiempo = 0.f;
	bSaliendo = false;
	if (Tarjeta)
	{
		Tarjeta->SetRenderOpacity(0.f);
		Tarjeta->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Tarjeta->SetRenderScale(FVector2D(0.7f, 0.7f));
	}
}

void UQuibarFinalWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	if (!Tarjeta || Tiempo >= DuracionEntrada)
	{
		return;
	}
	Tiempo += Dt;
	const float A = DuracionEntrada > 0.f ? FMath::Clamp(Tiempo / DuracionEntrada, 0.f, 1.f) : 1.f;
	const float Suave = 1.f - FMath::Pow(1.f - A, 3.f);
	const float Escala = 0.7f + 0.3f * Suave + 0.06f * FMath::Sin(A * PI);
	Tarjeta->SetRenderOpacity(FMath::Clamp(A * 2.f, 0.f, 1.f));
	Tarjeta->SetRenderScale(FVector2D(Escala, Escala));
}

FReply UQuibarFinalWidget::NativeOnKeyDown(const FGeometry& Geometria, const FKeyEvent& Evento)
{
	const FKey Tecla = Evento.GetKey();
	if (!Evento.IsRepeat() && (Tecla == EKeys::SpaceBar || Tecla == EKeys::Enter || Tecla == EKeys::Gamepad_FaceButton_Bottom
		|| Tecla == EKeys::Gamepad_Special_Right))
	{
		Continuar();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometria, Evento);
}

void UQuibarFinalWidget::Continuar()
{
	if (bSaliendo)
	{
		return;
	}
	bSaliendo = true;
	if (UGameInstance* GI = GetGameInstance())
	{
		FOutputDeviceNull Nulo;
		GI->CallFunctionByNameWithArguments(TEXT("ReiniciarPartida"), Nulo, nullptr, true);
	}
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(GetOwningPlayer()))
	{
		QPC->VolverAlSelector(true); // kiosco: tras el final se vuelve al selector de niveles
		return;
	}
	UGameplayStatics::OpenLevel(this, NivelSiguiente);
}
