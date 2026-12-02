#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFondoAnillos.generated.h"

class UStaticMeshComponent;

/**
 * Fondo de anillos 360° del nivel 1 (cielo, nubes, cordillera, cerros, colinas, represa), tal como sale del estudio
 * `nivel_1_caminata_al_mirador...html`: los anillos NO están fijos en el mundo, siguen a la cámara (X/Y) y a la altura del
 * sendero bajo el jugador (suelo - 1,8 m). Así no hay paralaje y la represa queda siempre al fondo, en la dirección del recorrido.
 * La malla (`SM_Nivel1_Anillos`) se asigna en el componente `Malla`, sin colisión ni sombras.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFondoAnillos : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFondoAnillos();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Fondo")
	TObjectPtr<UStaticMeshComponent> Malla;

	/** Altura de la base de los anillos respecto al origen del peón (cm): cápsula (~93) + 1,8 m bajo el suelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	float OffsetZ = -273.f;

	/** Rapidez con que sigue la altura del peón (saltos y rampas no deben "bailar" el horizonte). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo", meta = (ClampMin = "0"))
	float VelocidadZ = 2.f;

private:
	bool bInicializado = false;
};
