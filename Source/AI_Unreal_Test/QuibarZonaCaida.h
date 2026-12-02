#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarZonaCaida.generated.h"

class UBoxComponent;

/**
 * Zona de caída (nivel 3): un cajón que se coloca dentro de un foso, bajo las plataformas. Si el jugador entra, vuelve a `Destino`
 * (antes del foso). Evita que se pueda "pasar caminando" bajando al fondo del foso y subiendo por la ladera del otro lado.
 * Detecta al `ACharacter` del jugador por overlap; no hace falta ningún Blueprint.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarZonaCaida : public AActor
{
	GENERATED_BODY()

public:
	AQuibarZonaCaida();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	/** Punto (mundo, cm) al que vuelve el jugador: el centro del personaje, justo antes del foso. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida")
	FVector Destino = FVector(0.f, 0.f, 200.f);

	/** Guiñada (grados) con la que reaparece; -90 mira hacia -Y (el avance del nivel 3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida")
	float GuinadaDestino = -90.f;

	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
