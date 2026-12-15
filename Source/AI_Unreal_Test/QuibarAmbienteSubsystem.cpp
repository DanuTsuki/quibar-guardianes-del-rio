#include "QuibarAmbienteSubsystem.h"

#include "Components/SkyLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "QuibarCalidadSubsystem.h"
#include "QuibarSombraSimple.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"

bool UQuibarAmbienteSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::PIE);
}

void UQuibarAmbienteSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (UGameInstance* GI = InWorld.GetGameInstance())
	{
		if (UQuibarCalidadSubsystem* Calidad = GI->GetSubsystem<UQuibarCalidadSubsystem>())
		{
			Calidad->AplicarPerfilInicialSiFalta();
		}
	}

	// Dos capturas: una apenas cargó el nivel y otra cuando ya terminaron de llegar mallas y texturas.
	CapturasPendientes = 2;
	InWorld.GetTimerManager().SetTimer(TimerCielo, this, &UQuibarAmbienteSubsystem::RecapturarCielo, 0.5f, true, 0.5f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	Sombra = InWorld.SpawnActor<AQuibarSombraSimple>(AQuibarSombraSimple::StaticClass(), FTransform::Identity, Params);
}

void UQuibarAmbienteSubsystem::RecapturarCielo()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TObjectIterator<USkyLightComponent> It; It; ++It)
	{
		USkyLightComponent* Cielo = *It;
		if (Cielo && Cielo->GetWorld() == World && Cielo->SourceType == SLS_CapturedScene)
		{
			Cielo->RecaptureSky();
		}
	}
	if (--CapturasPendientes <= 0)
	{
		World->GetTimerManager().ClearTimer(TimerCielo);
	}
	else
	{
		World->GetTimerManager().SetTimer(TimerCielo, this, &UQuibarAmbienteSubsystem::RecapturarCielo, 2.5f, false);
	}
}
