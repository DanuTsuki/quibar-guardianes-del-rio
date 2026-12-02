#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "QuibarRocaObstaculo.generated.h"

/**
 * Roca-obstáculo del nivel 3, con las mismas reglas que las del nivel 1: no bloquea (solo solapa al peón) y al tocarla
 * Quíbar tropieza (`AQuibarPersonajeLibre::Tropezar`: se detiene, parpadea y pierde 1 vida). La malla necesita colisión simple.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarRocaObstaculo : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	AQuibarRocaObstaculo();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Componente, AActor* Otro, UPrimitiveComponent* OtroComponente, int32 Cuerpo, bool bBarrido, const FHitResult& Impacto);

	void ConfigurarColision();
};
