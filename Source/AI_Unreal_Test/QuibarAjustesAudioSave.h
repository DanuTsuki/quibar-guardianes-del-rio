#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "QuibarAudioTipos.h"
#include "QuibarAjustesAudioSave.generated.h"

/**
 * Volúmenes de la pantalla AJUSTES DE SONIDO, guardados en este computador (slot "Quibar_AjustesAudio",
 * en Saved/SaveGames del juego). Los carga UQuibarAudioSubsystem al iniciar.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarAjustesAudioSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FQuibarAjustesAudio Ajustes;
};
