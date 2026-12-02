#pragma once

#include "CoreMinimal.h"
#include "QuibarPantallaBase.h"
#include "QuibarPantallaPreparar.generated.h"

class UQuibarButtonBase;

/**
 * Pantalla "Preparar partida": selecciona dificultad (Normal por defecto), muestra el top 5
 * (widgets Txt_RecN1..5 / Txt_RecT1..5) y envía la selección al pulsar ¡JUGAR! (BotonCTA).
 */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarPantallaPreparar : public UQuibarPantallaBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Preparar")
	FName MapaSeleccionado = TEXT("lvl1");

	UFUNCTION(BlueprintCallable, Category = "Quibar|Preparar")
	void Seleccionar(EDificultadQuibar Nueva);

	UFUNCTION(BlueprintPure, Category = "Quibar|Preparar")
	EDificultadQuibar GetDificultad() const { return Dificultad; }

	UFUNCTION(BlueprintCallable, Category = "Quibar|Preparar")
	void RefrescarRecords();

	virtual void AlPulsarCTA_Implementation() override;
	virtual bool ProcesarTecla(const FKey& Tecla) override;

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UQuibarButtonBase> ChipFacil;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UQuibarButtonBase> ChipNormal;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UQuibarButtonBase> ChipDificil;

	virtual void NativeOnInitialized() override;
	virtual void NativeAlActivar() override;

private:
	EDificultadQuibar Dificultad = EDificultadQuibar::Normal;
};
