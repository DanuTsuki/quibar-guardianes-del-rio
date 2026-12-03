#pragma once

#include "CoreMinimal.h"
#include "QuibarFinNivelWidget.h"
#include "QuibarFinNivel3Widget.generated.h"

/**
 * Resumen de fin del nivel 3: la misma pantalla de los niveles 1 y 2 (tiempo, ramitas recogidas, tiempo que sobró, total,
 * puesto en la tabla y botones) sin fila de piñas ni lanzamiento al tarro. La crea AQuibarFinalNido cuando la Loica termina
 * un ciclo completo de su reacción (llanto, pulgar o breakdance). Ambos botones vuelven al selector del kiosco.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarFinNivel3Widget : public UQuibarFinNivelWidget
{
	GENERATED_BODY()

public:
	UQuibarFinNivel3Widget()
	{
		NivelSiguiente = TEXT("lvl1");
		NivelInicio = TEXT("lvl3");
	}

protected:
	virtual FString TituloNivel() const override { return TEXT("¡NIVEL 3 COMPLETADO!"); }
	virtual bool UsaFilaPinas() const override { return false; }
	virtual FString EtiquetaLatas() const override { return TEXT("Ramitas recogidas"); }
	virtual UTexture2D* IconoLatas() const override;
	virtual FString TextoSiguiente() const override { return TEXT("Continuar"); }
};
