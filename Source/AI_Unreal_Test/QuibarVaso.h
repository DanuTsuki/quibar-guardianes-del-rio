#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarVaso.generated.h"

class UMaterialInstanceDynamic;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Recolectable del juego: el tarro contaminante (antes vaso desechable) que hay que sacar del río (nivel 2). Al tocarlo el jugador suma 1 a `Basura`
 * del Game Instance (lo que muestra el HUD y recibe el resumen final), con un pequeño salto de escala y desaparece.
 * Gira y flota para llamar la atención. Se reparte por el mapa colocando instancias (o con la malla/escala editables en cada una).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarVaso : public AActor
{
	GENERATED_BODY()

public:
	AQuibarVaso();

	virtual void Tick(float DeltaTime) override;

	/** Cuánto suma al recogerlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable", meta = (ClampMin = "1"))
	int32 Valor = 1;

	/** Grados por segundo que gira. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float VelocidadGiro = 90.f;

	/** Amplitud (cm) y velocidad del flotar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float AmplitudFlote = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float VelocidadFlote = 2.2f;

	/** Radio (cm) de la zona que lo recoge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable", meta = (ClampMin = "10"))
	float RadioRecoger = 120.f;

	/** Diámetro del destello (cm) y cuánto late (0 = quieto). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float DiametroHalo = 300.f;	// tamaño máximo de la estrella (cm); 0 = sin destello

	/** Fuerza del destello; 0 = sin destello. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float IntensidadHalo = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float BrilloVaso = 0.9f;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Zona;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

	/** Estrella de destello (plano aditivo con textura) que parpadea sobre el vaso para que se vea en el agua oscura. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Halo;

private:
	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit);

	void Recoger();

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MatVaso;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MatHalo;

	bool bRecogido = false;
	float Reloj = 0.f;
	float Fase = 0.f;
	float TRecogido = 0.f;
	FVector EscalaBase = FVector::OneVector;
};
