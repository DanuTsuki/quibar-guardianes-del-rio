#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarRamita.generated.h"

class UMaterialInstanceDynamic;
class USphereComponent;
class UStaticMeshComponent;

/**
 * Recolectable "ramita" (nivel 3). Al tocarla el jugador suma `Valor` a `Elementos` del Game Instance (el contador de elementos
 * ambientales del HUD) y desaparece con un pequeño salto de escala. Gira y flota. Malla `SM_Ramita` (de quibar_ramita_recolectable.glb).
 * Se reparte colocando instancias en el mapa (máximo 50 en el nivel 3).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarRamita : public AActor
{
	GENERATED_BODY()

public:
	AQuibarRamita();

	virtual void Tick(float DeltaTime) override;

	/** Cuánto suma al recogerla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable", meta = (ClampMin = "1"))
	int32 Valor = 1;

	/** Grados por segundo que gira. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float VelocidadGiro = 70.f;

	/** Amplitud (cm) y velocidad del flotar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float AmplitudFlote = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable")
	float VelocidadFlote = 2.f;

	/** Radio (cm) de la zona que la recoge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable", meta = (ClampMin = "10"))
	float RadioRecoger = 110.f;

	/** Diámetro (cm) del destello en estrella que parpadea sobre la ramita; 0 = sin destello. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float DiametroHalo = 95.f;

	/** Fuerza del destello; 0 = sin destello. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float IntensidadHalo = 0.22f;

	/** Brillo propio (emisivo) de la rama; late junto al destello. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Recolectable|Brillo", meta = (ClampMin = "0"))
	float BrilloRama = 0.1f;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> Zona;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

	/** Estrella de destello (plano aditivo) que mira siempre a la cámara. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Halo;

private:
	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit);

	void Recoger();

	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MatRama;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MatHalo;

	bool bRecogida = false;
	float Reloj = 0.f;
	float Fase = 0.f;
	float TRecogida = 0.f;
	FVector EscalaBase = FVector::OneVector;
	FVector PosBase = FVector::ZeroVector;
};
