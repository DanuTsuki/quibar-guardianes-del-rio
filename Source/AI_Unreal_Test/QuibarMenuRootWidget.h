#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarTipos.h"
#include "QuibarPantallaBase.h"
#include "QuibarMenuRootWidget.generated.h"

class UWidgetSwitcher;
class UWidgetAnimation;

/** Raíz del menú: controla el WidgetSwitcher de pantallas con fade y foco automático en el CTA. */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarMenuRootWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Quibar|Menu")
	void IrAPantalla(EPantallaMenu Destino, bool bInstantaneo = false);

	UFUNCTION(BlueprintPure, Category = "Quibar|Menu")
	EPantallaMenu GetPantallaActual() const { return Actual; }

	/** Entrada por teclado/mando (sin depender del foco). true = consumida. */
	bool ProcesarTecla(const FKey& Tecla);

	/** Se emite cuando el visitante pulsa ¡JUGAR! en Preparar. */
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Menu")
	FOnJugar OnJugarSolicitado;

protected:
	/** Hijos del switcher EN ORDEN del enum: 0 Atraccion, 1 Mision, 2 Preparar, 3 Resultado. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> Pantallas;

	// Opacidad de "Pantallas" 1→0 y 0→1. Si faltan, el cambio es instantáneo.
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimFadeOut;
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> AnimFadeIn;

	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	UFUNCTION() void ManejarAccionPrincipal();
	UFUNCTION() void ManejarJugar(EDificultadQuibar Dificultad, FName Mapa);
	void AplicarPendiente();

	EPantallaMenu Actual = EPantallaMenu::Atraccion;
	EPantallaMenu Pendiente = EPantallaMenu::Atraccion;
	FTimerHandle TimerCambio;
};
