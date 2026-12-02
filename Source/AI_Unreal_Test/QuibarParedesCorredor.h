#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarParedesCorredor.generated.h"

class UBoxComponent;

/**
 * Paredes invisibles a lo largo de un corredor (nivel 3), como las `ParedInvisible_*` del nivel 1: dos polilíneas
 * (borde izquierdo y derecho, en espacio mundo) y un cierre en cada extremo. Cada tramo es una caja alta que solo
 * bloquea peones (Pawn); no estorba trazas ni al tronco. Se reconstruyen en `OnConstruction` a partir de los puntos.
 * Los puntos (x, y, z) se sacan de la malla del terreno (ver SourceArt/Nivel3/corredor.json).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarParedesCorredor : public AActor
{
	GENERATED_BODY()

public:
	AQuibarParedesCorredor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Borde izquierdo, ordenado de un extremo al otro del corredor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor")
	TArray<FVector> PuntosIzquierda;

	/** Borde derecho, en el mismo orden que el izquierdo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor")
	TArray<FVector> PuntosDerecha;

	/** Altura (cm) de la pared por encima del punto más alto del tramo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor", meta = (ClampMin = "100"))
	float Altura = 1800.f;

	/** Cuánto baja (cm) por debajo del punto más bajo del tramo (para que no se cuele por pendientes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor", meta = (ClampMin = "0"))
	float Profundidad = 600.f;

	/** Grosor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor", meta = (ClampMin = "10"))
	float Grosor = 80.f;

	/** Cierra los dos extremos del corredor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Corredor")
	bool bCerrarExtremos = true;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Cajas;

	void CrearTramo(const FVector& A, const FVector& B);
};
