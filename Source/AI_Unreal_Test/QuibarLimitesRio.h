#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarLimitesRio.generated.h"

class UBoxComponent;

/**
 * Colisiones invisibles del río del nivel 2: techo (para no salir del agua), suelo de seguridad bajo el cauce,
 * paredes en los extremos y planos delante/detrás de la pantalla. El terreno aporta su propia colisión; esto
 * garantiza que el nadador nunca se caiga ni salga de la zona. Medidas en cm de mundo (el actor no debe rotarse ni escalarse).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarLimitesRio : public AActor
{
	GENERATED_BODY()

public:
	AQuibarLimitesRio();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Extremos del río en X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float XMin = -18500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float XMax = 17000.f;

	/** Cota del fondo de seguridad (por debajo del lecho más profundo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float ZSuelo = -10200.f;

	/** Cota del techo: la superficie del agua está en 1200; el centro del nadador queda por debajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float ZTecho = 1050.f;

	/** Tramo de la sala a pie (X de SalaXMin a SalaXMax) con un techo más alto: ahí se salta, no se nada. SalaXMax <= SalaXMin = sin tramo aparte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float SalaXMin = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float SalaXMax = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float ZTechoSala = 1650.f;

	/** Semiancho del cauce en Y (el nadador va en el plano Y = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Limites")
	float SemiAncho = 600.f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Techo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TechoSala;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> TechoDer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Suelo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ParedInicio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ParedFinal;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> PlanoFrente;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> PlanoFondo;

private:
	void Colocar(UBoxComponent* Caja, const FVector& Centro, const FVector& SemiMedidas) const;
};
