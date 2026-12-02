#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarAguaRio.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Agua del río del nivel 2: plano de superficie + dos cortinas verticales a los costados del cauce
 * (para que el borde superior se note al mirar de perfil). Todo el movimiento ocurre en el material
 * (translúcido, sin reflejos ni refracción), este actor solo coloca las mallas y pasa los parámetros.
 * Las medidas son locales al actor (cm); el actor no debe rotarse.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarAguaRio : public AActor
{
	GENERATED_BODY()

public:
	AQuibarAguaRio();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Enciende o apaga toda el agua (superficie y cortinas). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Agua")
	void SetActivada(bool bNueva);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua")
	bool bActivada = true;

	// --- Geometría ---

	/** Largo del río en X (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Geometria", meta = (ClampMin = "100"))
	float Largo = 36000.f;

	/** Ancho del cauce en Y (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Geometria", meta = (ClampMin = "100"))
	float Ancho = 1400.f;

	/** Altura local de la superficie (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Geometria")
	float ZSuperficie = 1200.f;

	/** Alto de la cortina bajo la superficie (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Geometria", meta = (ClampMin = "10"))
	float AltoCortina = 700.f;

	// --- Aspecto ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Aspecto")
	FLinearColor ColorProfundo = FLinearColor(0.0137f, 0.2159f, 0.3813f, 1.f);	// #1f80a6

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Aspecto")
	FLinearColor ColorClaro = FLinearColor(0.0685f, 0.4342f, 0.6724f, 1.f);		// #4ab0d6

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Aspecto", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacidad = 0.42f;

	/** Velocidad del movimiento (hacia -X, hacia el inicio/muelle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Aspecto", meta = (ClampMin = "0"))
	float Velocidad = 0.35f;

	/** Largo (cm) de la franja de espuma que parte desde el inicio del río. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Aspecto", meta = (ClampMin = "1"))
	float LargoEspuma = 5000.f;

	// --- Materiales (instancias de M_AguaRio) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Materiales")
	TObjectPtr<UMaterialInterface> MaterialSuperficie;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Agua|Materiales")
	TObjectPtr<UMaterialInterface> MaterialCortina;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Superficie;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CortinaIzq;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CortinaDer;

private:
	void Aplicar();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MidSuperficie;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MidCortina;
};
