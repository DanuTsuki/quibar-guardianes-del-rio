#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarCamaraCorredor.generated.h"

class USpringArmComponent;

/**
 * Cámara de corredor (nivel 1), la misma idea que la de `AQuibarPersonajeLibre` (nivel 3): sigue al jugador pero
 * centrada en el pasillo. Se coloca una vez en el nivel con la línea central del camino (dos polilíneas, borde
 * izquierdo y derecho, en el mismo orden). Cada cuadro toma el `SpringArm` del peón del jugador (el `CameraBoom`
 * de `BP_QuibarRunner`), lo vuelve absoluto y lo coloca sobre el punto más cercano de la línea central, girando
 * con la tangente del camino. También alinea la rotación del control con la cámara, para que "adelante" siga el
 * camino aunque curve. No toca ningún Blueprint.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarCamaraCorredor : public AActor
{
	GENERATED_BODY()

public:
	AQuibarCamaraCorredor();

	virtual void Tick(float DeltaTime) override;

	/** Borde izquierdo, ordenado desde la salida hasta la meta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	TArray<FVector> PuntosIzquierda;

	/** Borde derecho, en el mismo orden que el izquierdo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	TArray<FVector> PuntosDerecha;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	bool bActiva = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	float PitchCamara = -30.f;

	/** Largo del brazo (cm). 0 = dejar el que tiene el Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0"))
	float DistanciaCamara = 0.f;

	/** 0 = pivote sobre el jugador, 1 = pivote sobre el centro del camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0", ClampMax = "1"))
	float CentradoCamara = 0.85f;

	/** Cuánto se adelanta el pivote (cm) en el sentido del camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0"))
	float AdelantoCamara = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0.1"))
	float SuavizadoGiroCamara = 3.5f;

private:
	TArray<FVector> LineaCentral;
	TArray<FVector> TangentesLinea;
	TWeakObjectPtr<USpringArmComponent> BrazoConfigurado;
	float YawCamara = -90.f;
	FVector PivoteCamara = FVector::ZeroVector;
	bool bCamaraInicializada = false;

	void ConstruirLinea();
	bool ConsultarRuta(const FVector& P, FVector& OutCentro, FVector& OutTangente) const;
};
