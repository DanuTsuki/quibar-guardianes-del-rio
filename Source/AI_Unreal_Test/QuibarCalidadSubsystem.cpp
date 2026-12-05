#include "QuibarCalidadSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* SeccionCalidad = TEXT("/Script/AI_Unreal_Test.QuibarCalidad");
	const TCHAR* ClavePerfilGuardado = TEXT("bPerfilGuardado");

	class FQuibarCalidadInputProcessor : public IInputProcessor
	{
	public:
		explicit FQuibarCalidadInputProcessor(UQuibarCalidadSubsystem* InSub)
			: Sub(InSub)
		{
		}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			if (InKeyEvent.IsRepeat())
			{
				return false;
			}
			UQuibarCalidadSubsystem* S = Sub.Get();
			if (!S)
			{
				return false;
			}
			const FKey Tecla = InKeyEvent.GetKey();
			if (Tecla == EKeys::F1)
			{
				S->AplicarCalidad(0);
				return true;
			}
			if (Tecla == EKeys::F2)
			{
				S->AplicarCalidad(1);
				return true;
			}
			if (Tecla == EKeys::F3)
			{
				S->AplicarCalidad(2);
				return true;
			}
			return false;
		}

	private:
		TWeakObjectPtr<UQuibarCalidadSubsystem> Sub;
	};
}

void UQuibarCalidadSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->LoadSettings(false);
		bool bPerfilGuardado = false;
		if (GConfig)
		{
			GConfig->GetBool(SeccionCalidad, ClavePerfilGuardado, bPerfilGuardado, GGameUserSettingsIni);
		}
		if (!bPerfilGuardado)
		{
			Settings->SetOverallScalabilityLevel(1);
			Settings->ApplySettings(false);
		}
	}

	if (FSlateApplication::IsInitialized())
	{
		ProcesadorTeclas = MakeShared<FQuibarCalidadInputProcessor>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(ProcesadorTeclas);
	}
}

void UQuibarCalidadSubsystem::Deinitialize()
{
	if (ProcesadorTeclas.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(ProcesadorTeclas);
	}
	ProcesadorTeclas.Reset();
	Super::Deinitialize();
}

void UQuibarCalidadSubsystem::AplicarCalidad(int32 Nivel)
{
	const int32 NivelClamped = FMath::Clamp(Nivel, 0, 2);
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(NivelClamped);
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
	if (GConfig)
	{
		GConfig->SetBool(SeccionCalidad, ClavePerfilGuardado, true, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	static const TCHAR* Nombres[3] = { TEXT("Bajo (0)"), TEXT("Medio (1)"), TEXT("Alto (2)") };
	UE_LOG(LogTemp, Log, TEXT("[QuibarCalidad] Perfil aplicado: %s"), Nombres[NivelClamped]);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(48291, 2.5f, FColor::Cyan,
			FString::Printf(TEXT("Calidad grafica: %s"), Nombres[NivelClamped]));
	}
}

int32 UQuibarCalidadSubsystem::ObtenerCalidadActual() const
{
	if (const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		return FMath::Clamp(Settings->GetOverallScalabilityLevel(), 0, 2);
	}
	return 1;
}
