#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarCortarRedWidget.generated.h"

class UBorder;
class UTextBlock;
class UWidget;

/**
 * Barra del minijuego para cortar la red del pez ("¡Corta la red!" + barra de progreso + qué pulsar).
 * Se arma por código, sin asset WBP. La crea y la actualiza AQuibarRedRescate; no recibe entrada.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarCortarRedWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;

	/** Progreso 0..1 de la barra (se suaviza solo). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|CortarRed")
	void SetProgreso(float NuevoProgreso) { Objetivo = FMath::Clamp(NuevoProgreso, 0.f, 1.f); }

	/** Un pulso de escala al pulsar (da sensación de golpe). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|CortarRed")
	void Pulsar() { Pulso = 1.f; }

private:
	void Construir();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Relleno;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> Contenedor;

	float Objetivo = 0.f;
	float Mostrado = 0.f;
	float Pulso = 0.f;
	float Reloj = 0.f;
};
