#pragma once

#include "CoreMinimal.h"
#include "QuibarCaidaWidget.h"
#include "QuibarCansadoWidget.generated.h"

/**
 * Panel de fin de partida por TIEMPO ("¡Quíbar se cansó!"), común a los tres niveles. Se arma por código (sin Widget Blueprint)
 * y hereda de `UQuibarCaidaWidget` la entrada animada y el reinicio con Espacio, Enter, A del mando o el botón.
 * Lo muestran `UQuibarAnimadorTierra` (niveles 1 y 3) y `AQuibarNadoGameMode` (nivel 2) cuando se agota el reloj con vidas.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarCansadoWidget : public UQuibarCaidaWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
};
