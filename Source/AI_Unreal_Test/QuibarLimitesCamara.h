#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarLimitesCamara.generated.h"

/**
 * Un tramo del recorrido: mientras el jugador esté entre XJugadorDesde y XJugadorHasta, la cámara se mueve
 * en X solo entre CamXMin y CamXMax (cm, mundo). El jugador sigue libre dentro de su zona.
 */
USTRUCT(BlueprintType)
struct FQuibarTramoCamara
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float XJugadorDesde = -1000000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float XJugadorHasta = 1000000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CamXMin = -1000000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CamXMax = 1000000.f;
};

/**
 * Evita que la cámara lateral del nadador muestre lo que hay fuera de la zona (el vacío tras los extremos del mapa o el
 * interior de la sala central desde el agua). Se coloca un solo actor en el nivel con los tramos; el nadador lo busca al empezar.
 * Los límites dependen de la distancia de la cámara y del campo de visión (60° horizontal): ancho visible a la profundidad
 * del fondo ≈ tan(30°) · (distancia + profundidad del mapa).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarLimitesCamara : public AActor
{
	GENERATED_BODY()

public:
	AQuibarLimitesCamara();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	TArray<FQuibarTramoCamara> Tramos;

	/** X que debe tener la cámara cuando el jugador está en XJugador y la cámara lo seguiría en XCamara. */
	UFUNCTION(BlueprintPure, Category = "Quibar|Camara")
	float AjustarX(float XJugador, float XCamara) const;
};
