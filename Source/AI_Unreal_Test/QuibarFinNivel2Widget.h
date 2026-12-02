#pragma once

#include "CoreMinimal.h"
#include "QuibarFinNivelWidget.h"
#include "QuibarFinNivel2Widget.generated.h"

/**
 * Resumen de fin del nivel 2: la misma pantalla del nivel 1 (filas de tiempo, objetos recogidos y tiempo que sobró, total contando,
 * puesto en la tabla y botones) pero con vasos en vez de piñas y latas, y sin la fase de lanzamiento al tarro.
 * "Siguiente" vuelve al inicio del kiosco (lvl1) y "Jugar de nuevo" repite el nivel 2.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarFinNivel2Widget : public UQuibarFinNivelWidget
{
	GENERATED_BODY()

public:
	UQuibarFinNivel2Widget()
	{
		NivelSiguiente = TEXT("lvl1");
		NivelInicio = TEXT("lvl2");
	}

protected:
	virtual FString TituloNivel() const override { return TEXT("¡NIVEL 2 COMPLETADO!"); }
	virtual bool UsaFilaPinas() const override { return false; }
	virtual FString EtiquetaLatas() const override { return TEXT("Tarros recogidos"); }
	virtual UTexture2D* IconoLatas() const override;
};
