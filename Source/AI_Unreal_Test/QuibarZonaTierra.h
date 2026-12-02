#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarZonaTierra.generated.h"

class UBoxComponent;

/**
 * Volumen donde Quíbar camina y salta en 2D en vez de nadar (la sala central, sin agua).
 * Al entrar el nadador pasa a modo tierra (gravedad, correr y saltar); al salir vuelve a nadar.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarZonaTierra : public AActor
{
	GENERATED_BODY()

public:
	AQuibarZonaTierra();

	/** Semitamaño del volumen (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra")
	FVector Extension = FVector(3600.f, 800.f, 2000.f);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UFUNCTION()
	void AlEntrar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Resultado);

	UFUNCTION()
	void AlSalir(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;
};
