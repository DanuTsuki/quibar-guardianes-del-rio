#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarControlesWidget.generated.h"

class UWidget;

/**
 * Panel vertical "CONTROLES" del selector 3D (arriba a la derecha): reemplaza la barra horizontal inferior.
 * Filas MOVER, ELEGIR y VOLVER con el glifo del dispositivo en uso (teclado, Xbox o PlayStation). Visible al elegir nivel o dificultad.
 * Lo crea AQuibarSelectorController; armado por código con el pack de arte.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarControlesWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Construir();

	UPROPERTY() TObjectPtr<UWidget> Panel;
	float Visible = 0.f;
};
