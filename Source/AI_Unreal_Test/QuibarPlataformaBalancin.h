#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPlataformaBalancin.generated.h"

class UStaticMeshComponent;

/**
 * Plataforma balancín (vista lateral): gira sobre su centro según dónde se pare el personaje. Cuanto más cerca de una
 * punta, más baja ese lado. Si se queda en una esquina, sigue inclinándose hasta volcar y dejarlo caer.
 * Al salir (o tras volcar) vuelve a quedar plana. La malla se asigna en la instancia.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlataformaBalancin : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPlataformaBalancin();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Inclinación (grados) con el personaje parado en la punta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin", meta = (ClampMin = "0", ClampMax = "40"))
	float AnguloMaximo = 20.f;

	/** Rapidez con que se inclina y vuelve a nivelarse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin", meta = (ClampMin = "0.5"))
	float Rapidez = 2.5f;

	/** Desde qué parte del semilargo cuenta como esquina (0 = centro, 1 = punta). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin|Vuelco", meta = (ClampMin = "0.1", ClampMax = "1"))
	float ZonaEsquina = 0.6f;

	/** Grados/s que sigue bajando mientras el personaje se queda en la esquina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin|Vuelco", meta = (ClampMin = "1"))
	float VelocidadVuelco = 10.f;

	/** Inclinación a la que vuelca y lo suelta. Sobre ~36° el personaje ya pierde el suelo solo y no se completa el vuelco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin|Vuelco", meta = (ClampMin = "10", ClampMax = "80"))
	float AnguloVuelco = 34.f;

	/** Segundos que queda volcada (sin frenar al personaje) antes de volver a nivelarse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Balancin|Vuelco", meta = (ClampMin = "0.1"))
	float TiempoVolcada = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

private:
	FRotator Reposo = FRotator::ZeroRotator;
	float SemiLargo = 100.f;
	float Angulo = 0.f;
	float Volcada = 0.f; // > 0: segundos que le quedan volcada
	bool bAtraviesa = false;
};
