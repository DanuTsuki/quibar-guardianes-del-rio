#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarCaidaWidget.generated.h"

class UButton;
class UWidget;

/**
 * Panel de fin de partida por quedarse sin vidas ("¡Ups! 3 tropiezos seguidos"). La parte visual vive en
 * WBP_QuibarCaida (hijo UMG, editable a mano); aquí solo hay lógica: entrada animada y botón de reintentar.
 * Reinicia con Espacio, Enter o el botón inferior del mando (A/Cruz), además del botón táctil.
 * Widgets que busca por nombre (opcionales): BotonReintentar (UButton), Panel (cualquier widget, se anima al aparecer).
 */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarCaidaWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Reinicia la partida (GameInstance.ReiniciarPartida + recarga del nivel). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Caida")
	void Reintentar();

	/** Duración de la entrada animada (escala + aparición). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	float DuracionEntrada = 0.45f;

	/** Nivel que se abre al reintentar (vacío = el nivel actual). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida")
	FName NivelReintento = NAME_None;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometria, const FKeyEvent& Evento) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> BotonReintentar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

private:
	UFUNCTION()
	void AlPulsarReintentar();

	float Tiempo = 0.f;
	bool bReiniciando = false;
};
