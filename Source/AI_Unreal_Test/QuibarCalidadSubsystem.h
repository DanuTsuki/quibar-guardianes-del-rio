#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "QuibarCalidadSubsystem.generated.h"

class IInputProcessor;

/**
 * Gestiona el perfil de calidad gráfica en runtime (Bajo=0, Medio=1, Alto=2) usando Config/DefaultScalability.ini.
 * - Al iniciar la sesión (GameInstance::Init), aplica Bajo (0) si no existe un perfil previo guardado (kiosco con
 *   gráficos integrados). También fija r.ScreenPercentage del perfil (75/85/100), que el motor no aplicaba.
 * - Permite alternar en cualquier nivel o menú con F1 (Bajo), F2 (Medio) y F3 (Alto), o desde Blueprint/UI.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarCalidadSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Aplica y guarda el nivel de escalabilidad (0 = Bajo, 1 = Medio, 2 = Alto). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Calidad")
	void AplicarCalidad(int32 Nivel);

	/** Devuelve el nivel de escalabilidad actual (0 = Bajo, 1 = Medio, 2 = Alto). */
	UFUNCTION(BlueprintPure, Category = "Quibar|Calidad")
	int32 ObtenerCalidadActual() const;

	/** Primer arranque sin perfil guardado: aplica Bajo. Lo llama UQuibarAmbienteSubsystem al empezar cada nivel. */
	void AplicarPerfilInicialSiFalta();

private:
	void AplicarCalidadInterna(int32 Nivel, bool bAvisar);

	TSharedPtr<IInputProcessor> ProcesadorTeclas;
};
