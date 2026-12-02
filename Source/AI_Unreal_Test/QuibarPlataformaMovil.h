#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPlataformaMovil.generated.h"

class UStaticMeshComponent;

/**
 * Plataforma que va y viene entre su posición inicial y `Desplazamiento` (cm, en espacio mundo) con movimiento suave.
 * Lleva encima al personaje (CharacterMovement la usa como base). Se mueve en Tick sin barrido.
 * La malla es un cubo básico; se cambia en la instancia y se dimensiona con la escala del actor.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlataformaMovil : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPlataformaMovil();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	FVector Desplazamiento = FVector(0.f, 0.f, 400.f);

	/** Segundos de un viaje completo de ida y vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0.5"))
	float Periodo = 5.f;

	/** Desfase inicial (0..1 del periodo) para que varias plataformas no vayan sincronizadas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0", ClampMax = "1"))
	float Fase = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

private:
	FVector Origen = FVector::ZeroVector;
	float Reloj = 0.f;
};
