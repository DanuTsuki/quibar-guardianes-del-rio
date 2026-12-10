#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarSelectorHudBase.generated.h"

class UImage;
class UTexture2D;
class AQuibarSelectorController;

/**
 * Clase base del HUD del selector 3D. La lógica (qué mostrar según la fase) está aquí; el aspecto vive en el
 * Widget Blueprint hijo `WBP_SelectorHUD` (/Game/Selector/UI): posiciones, tamaños, imágenes y las tarjetas que se
 * intercambian (TarjetasNivel / TarjetasDificultad), todo editable en el diseñador sin recompilar.
 *
 * Widgets que el hijo debe llamar exactamente: Img_Banner, Img_Tarjeta, Img_Barra, Img_Prompt (todos opcionales).
 *  - Panorámica: solo Banner + Prompt ("pulsa cualquier botón").
 *  - Elegir nivel: Banner + Tarjeta del nivel (índice 0..2) + Barra de controles.
 *  - Elegir dificultad: Banner + Tarjeta de dificultad + Barra.
 */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarSelectorHudBase : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Una imagen por nivel (nivel 1, 2, 3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Selector")
	TArray<TObjectPtr<UTexture2D>> TarjetasNivel;

	/** Una imagen por dificultad (fácil, normal, difícil). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Selector")
	TArray<TObjectPtr<UTexture2D>> TarjetasDificultad;

	/** Color de la tarjeta de un nivel que aún no se puede jugar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Selector")
	FLinearColor ColorNoDisponible = FLinearColor(0.45f, 0.45f, 0.45f, 1.f);

	/** Desplazamiento fijo de la tarjeta (px): positivo = más abajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Selector")
	FVector2D DesplazamientoTarjeta = FVector2D(0.f, 40.f);

	/** Velocidad de la animación de entrada de la tarjeta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Selector", meta = (ClampMin = "0.1"))
	float VelocidadAnimacion = 7.f;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Banner;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Tarjeta;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Barra;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Prompt;

private:
	int32 ClaveActual = -1;
	float Anim = 1.f;
};
