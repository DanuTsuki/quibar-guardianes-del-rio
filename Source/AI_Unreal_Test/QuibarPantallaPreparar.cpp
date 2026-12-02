#include "QuibarPantallaPreparar.h"
#include "QuibarPuntaje.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarButtonBase.h"
#include "QuibarSaveGame.h"
#include "Components/TextBlock.h"
#include "QuibarSelectorController.h"

void UQuibarPantallaPreparar::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (ChipFacil)
	{
		ChipFacil->OnClickNative.AddWeakLambda(this, [this] { Seleccionar(EDificultadQuibar::Facil); });
	}
	if (ChipNormal)
	{
		ChipNormal->OnClickNative.AddWeakLambda(this, [this] { Seleccionar(EDificultadQuibar::Normal); });
	}
	if (ChipDificil)
	{
		ChipDificil->OnClickNative.AddWeakLambda(this, [this] { Seleccionar(EDificultadQuibar::Dificil); });
	}
	Seleccionar(static_cast<EDificultadQuibar>(FMath::Clamp(AQuibarSelectorController::DificultadElegida, 0, 2)));	// conserva lo elegido en el selector
}

void UQuibarPantallaPreparar::NativeAlActivar()
{
	RefrescarRecords();
	if (AQuibarSelectorController::bVieneDelSelector)
	{
		// La dificultad ya se eligió en el selector 3D: aquí solo información, récords y ¡JUGAR!.
		Seleccionar(static_cast<EDificultadQuibar>(FMath::Clamp(AQuibarSelectorController::DificultadElegida, 0, 2)));
		for (const TCHAR* Nombre : { TEXT("Chips"), TEXT("Barra"), TEXT("FlechaIzq"), TEXT("FlechaDer"), TEXT("Ayuda_elegir") })
		{
			if (UWidget* W = GetWidgetFromName(Nombre))
			{
				W->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UQuibarPantallaPreparar::Seleccionar(EDificultadQuibar Nueva)
{
	Dificultad = Nueva;
	AQuibarSelectorController::DificultadElegida = static_cast<int32>(Nueva);	// el puntaje y el reloj leen la dificultad de aquí
	if (ChipFacil) { ChipFacil->SetSeleccionado(Nueva == EDificultadQuibar::Facil); }
	if (ChipNormal) { ChipNormal->SetSeleccionado(Nueva == EDificultadQuibar::Normal); }
	if (ChipDificil) { ChipDificil->SetSeleccionado(Nueva == EDificultadQuibar::Dificil); }
}

void UQuibarPantallaPreparar::RefrescarRecords()
{
	const TArray<FRecordData> Top = UQuibarSaveGame::ObtenerTopRecords(UGameplayStatics::GetCurrentLevelName(this, true));
	for (int32 i = 1; i <= UQuibarSaveGame::MaxRecords; ++i)
	{
		UTextBlock* Nombre = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("Txt_RecN%d"), i)));
		UTextBlock* Tiempo = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("Txt_RecT%d"), i)));
		const bool bHay = Top.IsValidIndex(i - 1);
		if (Nombre)
		{
			Nombre->SetText(FText::AsNumber(i));
		}
		if (UTextBlock* NombreRec = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("Txt_RecNom%d"), i))))
		{
			// Sin nombre (ANONIMO) se muestra la dificultad con que se jugó.
			NombreRec->SetText(FText::FromString(!bHay ? FString(TEXT("---"))
				: (Top[i - 1].Nombre == TEXT("ANONIMO") ? QuibarPuntaje::NombreDificultad(Top[i - 1].Dificultad) : Top[i - 1].Nombre.Left(12))));
		}
		if (Tiempo)
		{
			Tiempo->SetText(FText::FromString(bHay ? FString::Printf(TEXT("%d pts"), Top[i - 1].Puntos) : FString(TEXT("---"))));
		}
	}
}

bool UQuibarPantallaPreparar::ProcesarTecla(const FKey& Tecla)
{
	const bool bIzq = Tecla == EKeys::Left || Tecla == EKeys::A || Tecla == EKeys::Gamepad_DPad_Left
		|| Tecla == EKeys::Gamepad_LeftStick_Left;
	const bool bDer = Tecla == EKeys::Right || Tecla == EKeys::D || Tecla == EKeys::Gamepad_DPad_Right
		|| Tecla == EKeys::Gamepad_LeftStick_Right;
	const bool bOk = Tecla == EKeys::Enter || Tecla == EKeys::SpaceBar || Tecla == EKeys::Gamepad_FaceButton_Bottom;
	if ((bIzq || bDer) && AQuibarSelectorController::bVieneDelSelector)
	{
		return true; // la dificultad ya viene del selector
	}
	if (bIzq || bDer)
	{
		const int32 Nueva = FMath::Clamp(static_cast<int32>(Dificultad) + (bDer ? 1 : -1), 0, 2);
		Seleccionar(static_cast<EDificultadQuibar>(Nueva));
		return true;
	}
	if (bOk)
	{
		AlPulsarCTA();
		return true;
	}
	return false;
}

void UQuibarPantallaPreparar::AlPulsarCTA_Implementation()
{
	NotificarJugar(Dificultad, MapaSeleccionado);
}
