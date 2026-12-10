#pragma once

#include "CoreMinimal.h"
#include "QuibarHudWidget.h"
#include "QuibarPlayerController.h"
#include "QuibarHudNivel3.generated.h"

/**
 * HUD del nivel 3: copia del HUD de los niveles 1 y 2 (corazones, reloj, barra de progreso) pero con el contador de ramitas
 * (lee `Elementos` del Game Instance) y una pajarera al final de la barra. El avance se mide por la posición del jugador
 * sobre el camino (de `YInicio` a `YFin`), porque el nivel 3 no tiene el tarro de meta.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarHudNivel3Widget : public UQuibarHudWidget
{
	GENERATED_BODY()

public:
	/** Y del mundo donde empieza el camino y donde termina (el camino va hacia -Y). Respaldo: en juego se reemplazan por la Y del
	 *  PlayerStart y la del AQuibarFinalNido del mapa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD")
	float YInicio = 13300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD")
	float YFin = -16000.f;

protected:
	/** Ya se leyeron el PlayerStart y el nido del mapa (ver ProgresoPropio). */
	bool bExtremosLeidos = false;

	virtual void CrearContadores(UHorizontalBox* Fila, const UQuibarUiPack* P) override;
	virtual UTexture2D* IconoMeta(const UQuibarUiPack* P) const override;
	virtual bool ProgresoPropio(float& Salida) override;
};

/** Controlador del nivel 3: igual que `AQuibarPlayerController` pero con el HUD del nivel 3. */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlayerControllerNivel3 : public AQuibarPlayerController
{
	GENERATED_BODY()

public:
	AQuibarPlayerControllerNivel3();
};
