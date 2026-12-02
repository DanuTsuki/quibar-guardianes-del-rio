#pragma once

#include "CoreMinimal.h"
#include "QuibarTipos.generated.h"

UENUM(BlueprintType)
enum class EPantallaMenu : uint8
{
	Atraccion,
	Mision,
	Preparar,
	Resultado
};

UENUM(BlueprintType)
enum class EDificultadQuibar : uint8
{
	Facil,
	Normal,
	Dificil
};
