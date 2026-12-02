#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "QuibarPasoMisionBase.generated.h"

class UTextBlock;
class UImage;

/** Fila de instrucción de la misión: número, ícono, verbo y detalle editables por instancia. */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarPasoMisionBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Paso")
	int32 NumeroPaso = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Paso")
	FText TextoVerbo;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Paso")
	FText TextoDetalle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Paso")
	FSlateBrush BrushIcono;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Numero;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Verbo;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Detalle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Icono;

	virtual void NativePreConstruct() override;
};
