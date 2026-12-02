#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarBloqueo.generated.h"

class UBoxComponent;

/** Muro invisible que solo frena a los personajes. Se puede abrir y cerrar (SetActivo). */
UCLASS()
class AI_UNREAL_TEST_API AQuibarBloqueo : public AActor
{
	GENERATED_BODY()

public:
	AQuibarBloqueo();

	/** Semitamaño (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Bloqueo")
	FVector Extension = FVector(60.f, 700.f, 300.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Bloqueo")
	bool bActivoAlInicio = true;

	/** Si es mayor que -1e9, el muro empieza abierto y se cierra solo cuando el jugador pasa de esta X (mundo): sirve para tapar el camino de vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Bloqueo")
	float CerrarCuandoXMayorA = -1.0e10f;

	UFUNCTION(BlueprintCallable, Category = "Quibar|Bloqueo")
	void SetActivo(bool bActivo);

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Caja;
};
