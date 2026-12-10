#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarControlesWidget.generated.h"

class UWidget;
class UTextBlock;

/**
 * Panel vertical "CONTROLES" del selector 3D (arriba a la derecha): reemplaza la barra horizontal inferior.
 * Filas MOVER, ELEGIR, VOLVER y AJUSTES con el glifo del dispositivo en uso (teclado, Xbox o PlayStation). Visible al elegir nivel o dificultad.
 * AJUSTES abre la pantalla de sonido (UQuibarAjustesSonidoWidget); su tecla es texto (TAB / Y / triángulo) porque el pack no trae ese glifo.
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
	/** Panel solo teclado (arte de SourceArt/ControlesPC): base con teclas dibujadas y los textos encima. Null si falta la textura. */
	UWidget* ConstruirPanelPC();
	void Animar(UWidget* W, float E) const;

	UPROPERTY() TObjectPtr<UWidget> Panel;		// panel con glifos que cambian (mando Xbox / PlayStation)
	UPROPERTY() TObjectPtr<UWidget> PanelPC;	// panel de teclado (se muestra cuando el dispositivo en uso es el teclado)
	UPROPERTY() TObjectPtr<UTextBlock> TeclaAjustes;
	float Visible = 0.f;
};
