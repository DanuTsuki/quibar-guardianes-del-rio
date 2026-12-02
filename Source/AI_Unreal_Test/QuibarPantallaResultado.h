#pragma once

#include "CoreMinimal.h"
#include "QuibarPantallaBase.h"
#include "QuibarSaveGame.h"
#include "QuibarPantallaResultado.generated.h"

class UTextBlock;

/** Pantalla de resultado: tiempo, piñas, basura y posición en el ranking. */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarPantallaResultado : public UQuibarPantallaBase
{
	GENERATED_BODY()

public:
	/** Posicion 1..5 si entró al top; 0 si no. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Resultado")
	void MostrarResultado(const FRecordData& Datos, int32 Posicion);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Tiempo;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Pinas;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Basura;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Posicion;
};
