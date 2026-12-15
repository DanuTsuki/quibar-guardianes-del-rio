#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuibarAmbienteSubsystem.generated.h"

class AQuibarSombraSimple;

/**
 * Ajustes de iluminación comunes a todos los niveles (14-12-2026).
 * - Vuelve a capturar las luces de cielo "Captured Scene" cuando el nivel ya cargó: en el juego empaquetado la
 *   primera captura salía negra y las sombras quedaban sin luz de ambiente (negro puro).
 * - Crea la sombra circular bajo el personaje (AQuibarSombraSimple), que solo se ve con las sombras apagadas
 *   (perfil Bajo).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarAmbienteSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	void RecapturarCielo();

	FTimerHandle TimerCielo;
	int32 CapturasPendientes = 0;

	UPROPERTY()
	TObjectPtr<AQuibarSombraSimple> Sombra;
};
