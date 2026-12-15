#include "QuibarCalidadSubsystem.h"

#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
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

	/** Resolución de render (%) por perfil; los mismos valores que [ResolutionQuality@N] de DefaultScalability.ini. */
	const float PorcentajeResolucion[3] = { 75.f, 85.f, 100.f };

	/**
	 * En UE 5.8 la sección ResolutionQuality del perfil no llega a r.ScreenPercentage: el juego dibujaba siempre
	 * al 100 % (medido 14-12-2026). Se fija aquí con prioridad de código. En una Intel HD 620 bajar al 70 % quitó
	 * ~11 ms de GPU por cuadro en el nivel 1.
	 */
	void AplicarResolucionDePerfil(int32 Nivel)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
		{
			CVar->Set(PorcentajeResolucion[FMath::Clamp(Nivel, 0, 2)], ECVF_SetByCode);
		}
	}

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
		// Sin perfil guardado, Bajo se aplica al empezar el primer nivel (AplicarPerfilInicialSiFalta): aplicado aquí,
		// el motor lo reemplazaba después por la calidad máxima en el primer arranque (visto el 14-12-2026).
		// -1 = niveles mezclados (no es un perfil): se usa la resolución de Medio.
		const int32 Guardado = Settings->GetOverallScalabilityLevel();
		AplicarResolucionDePerfil(Guardado >= 0 ? Guardado : 1);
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

void UQuibarCalidadSubsystem::AplicarPerfilInicialSiFalta()
{
	bool bPerfilGuardado = false;
	if (GConfig)
	{
		GConfig->GetBool(SeccionCalidad, ClavePerfilGuardado, bPerfilGuardado, GGameUserSettingsIni);
	}
	if (!bPerfilGuardado)
	{
		// Bajo por defecto (14-12-2026): el kiosco usa gráficos integrados. Con F2/F3 se sube y queda guardado.
		AplicarCalidadInterna(0, false);
	}
}

void UQuibarCalidadSubsystem::AplicarCalidad(int32 Nivel)
{
	AplicarCalidadInterna(Nivel, true);
}

void UQuibarCalidadSubsystem::AplicarCalidadInterna(int32 Nivel, bool bAvisar)
{
	const int32 NivelClamped = FMath::Clamp(Nivel, 0, 2);
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		Settings->SetOverallScalabilityLevel(NivelClamped);
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
	AplicarResolucionDePerfil(NivelClamped);
	if (GConfig)
	{
		GConfig->SetBool(SeccionCalidad, ClavePerfilGuardado, true, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	static const TCHAR* Nombres[3] = { TEXT("Bajo (0)"), TEXT("Medio (1)"), TEXT("Alto (2)") };
	UE_LOG(LogTemp, Log, TEXT("[QuibarCalidad] Perfil aplicado: %s"), Nombres[NivelClamped]);
	if (bAvisar && GEngine)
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
