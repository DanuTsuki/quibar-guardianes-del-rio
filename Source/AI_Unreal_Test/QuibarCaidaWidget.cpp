#include "QuibarCaidaWidget.h"

#include "QuibarPlayerController.h"
#include "Components/Button.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/OutputDeviceNull.h"

void UQuibarCaidaWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	Tiempo = 0.f;
	bReiniciando = false;
	if (BotonReintentar)
	{
		BotonReintentar->OnClicked.AddUniqueDynamic(this, &UQuibarCaidaWidget::AlPulsarReintentar);
	}
	if (Panel)
	{
		Panel->SetRenderOpacity(0.f);
		Panel->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Panel->SetRenderScale(FVector2D(0.7f, 0.7f));
	}
}

void UQuibarCaidaWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	if (!Panel || Tiempo >= DuracionEntrada)
	{
		return;
	}
	// El juego puede estar a poca velocidad: se usa el delta real del widget.
	Tiempo += Dt;
	const float A = DuracionEntrada > 0.f ? FMath::Clamp(Tiempo / DuracionEntrada, 0.f, 1.f) : 1.f;
	const float Suave = 1.f - FMath::Pow(1.f - A, 3.f);
	// Pequeño rebote: sobrepasa 1 y vuelve.
	const float Escala = 0.7f + 0.3f * Suave + 0.06f * FMath::Sin(A * PI);
	Panel->SetRenderOpacity(FMath::Clamp(A * 2.f, 0.f, 1.f));
	Panel->SetRenderScale(FVector2D(Escala, Escala));
}

FReply UQuibarCaidaWidget::NativeOnKeyDown(const FGeometry& Geometria, const FKeyEvent& Evento)
{
	const FKey Tecla = Evento.GetKey();
	if (!Evento.IsRepeat() && (Tecla == EKeys::SpaceBar || Tecla == EKeys::Enter || Tecla == EKeys::Gamepad_FaceButton_Bottom
		|| Tecla == EKeys::Gamepad_Special_Right))
	{
		Reintentar();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometria, Evento);
}

void UQuibarCaidaWidget::AlPulsarReintentar()
{
	Reintentar();
}

void UQuibarCaidaWidget::Reintentar()
{
	if (bReiniciando)
	{
		return;
	}
	bReiniciando = true;
	if (UGameInstance* GI = GetGameInstance())
	{
		FOutputDeviceNull Nulo;
		GI->CallFunctionByNameWithArguments(TEXT("ReiniciarPartida"), Nulo, nullptr, true);
	}
	// El panel dejó el modo solo-UI: se devuelve la entrada al juego antes de recargar (si no, el foco queda en un widget que ya no existe).
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	// Kiosco: tras perder se vuelve a la pantalla inicial (selector) para que juegue otro visitante.
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(GetOwningPlayer()))
	{
		QPC->VolverAlSelector(true);
		return;
	}
	const FName Nivel = NivelReintento.IsNone() ? FName(*UGameplayStatics::GetCurrentLevelName(this, true)) : NivelReintento;
	UGameplayStatics::OpenLevel(this, Nivel);
}
