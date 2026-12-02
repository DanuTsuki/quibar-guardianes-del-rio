#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "QuibarSelectorGameMode.generated.h"

/** Modo de juego del selector 3D: sin personaje; usa AQuibarSelectorController (que crea el HUD WBP_SelectorHUD). */
UCLASS()
class AI_UNREAL_TEST_API AQuibarSelectorGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQuibarSelectorGameMode();
};
