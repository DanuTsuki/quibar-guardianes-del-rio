#include "QuibarSelectorGameMode.h"
#include "QuibarSelectorController.h"

AQuibarSelectorGameMode::AQuibarSelectorGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AQuibarSelectorController::StaticClass();
}
