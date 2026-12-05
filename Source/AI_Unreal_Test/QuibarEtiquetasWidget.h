#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarEtiquetasWidget.generated.h"

class AQuibarCriatura;
class AQuibarPezEsqueletico;

/**
 * Carteles con el nombre de cada criatura (AQuibarCriatura::ObtenerCartel), dibujados sobre la pantalla en 2D.
 * Van en pantalla y no en el mundo a propósito: el agua del nivel 2 son cortinas translúcidas azules y el
 * efecto de color del escenario, y teñían cualquier texto 3D (el rojo de los enemigos se veía azul oscuro).
 * Lo crea AQuibarPlayerController; sin criaturas no dibuja nada.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarEtiquetasWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Tamaño de las letras (px de pantalla). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Etiquetas", meta = (ClampMin = "8"))
	int32 TamanoLetra = 26;

	/** Solo se muestran los carteles de criaturas a menos de esta distancia del nadador (cm). 0 = todas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Etiquetas", meta = (ClampMin = "0"))
	float DistanciaMaxima = 2600.f;

protected:
	virtual void NativeConstruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometria, const FSlateRect& Recorte,
		FSlateWindowElementList& Elementos, int32 Capa, const FWidgetStyle& Estilo, bool bPadreActivo) const override;

private:
	void PoblarCache(UWorld* Mundo) const;

	mutable TArray<TWeakObjectPtr<AQuibarCriatura>> CriaturasCache;
	mutable TArray<TWeakObjectPtr<AQuibarPezEsqueletico>> PecesCache;
	mutable bool bCachePoblado = false;
};
