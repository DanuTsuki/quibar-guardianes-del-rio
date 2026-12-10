#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarDispositivo.h"
#include "QuibarGlifoWidget.generated.h"

class UImage;
class USizeBox;
class UWidgetTree;

/**
 * Glifo del botón de una acción (aceptar, volver, mover) según el dispositivo con el que se está jugando: tecla del teclado,
 * botón de Xbox o de PlayStation. Cambia solo en cuanto se usa otro dispositivo (ver QuibarDispositivo).
 * Uso en widgets armados por código: `UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar)`.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarGlifoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Crea el glifo dentro de `Arbol`. `Escala` multiplica el tamaño de diseño (1 = como los botones del pack). */
	static UQuibarGlifoWidget* Crear(UWidgetTree* Arbol, EQuibarAccionUi Accion, float Escala = 1.f, bool bSoloMando = false, bool bTeclasMadera = false);

	EQuibarAccionUi Accion = EQuibarAccionUi::Aceptar;
	float Escala = 1.f;
	/** true = siempre el botón del mando (para las barras "tecla / mando", donde la tecla ya está dibujada al lado). */
	bool bSoloMando = false;
	/** true = con teclado usa las teclas de madera del pack de controles (las del panel CONTROLES del selector). */
	bool bTeclasMadera = false;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Refrescar();

	UPROPERTY() TObjectPtr<USizeBox> Caja;
	UPROPERTY() TObjectPtr<UImage> Imagen;
	uint32 VersionMostrada = 0;
};
