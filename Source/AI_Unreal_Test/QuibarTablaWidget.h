#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarTablaWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;

/**
 * Tabla "MEJORES PUNTAJES" del selector 3D (armada por código con las imágenes del pack). Se muestra a la izquierda mientras
 * se elige nivel o dificultad y sigue al nivel marcado: top 5 de ese nivel (puesto, nombre, puntos, dificultad).
 * Lo crea AQuibarSelectorController; no necesita Blueprint.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarTablaWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 Filas = 5;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void Construir();
	void Refrescar(const FString& Mapa, int32 IndiceNivel);

	UPROPERTY() TObjectPtr<UWidget> Panel;
	UPROPERTY() TObjectPtr<UImage> Fondo;	// base del nivel (madera, placas, filas, cajas y medallas)
	UPROPERTY() TObjectPtr<UTextBlock> TxtNivel;	// "NIVEL n" sobre la etiqueta de color
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> TxtNombre;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> TxtPuntos;

	int32 ClaveActual = -1;
	float Visible = 0.f;		// 0..1, entrada/salida suave
	float Reloj = 0.f;
	float Pop = 1.f;			// rebote al cambiar de nivel
};
