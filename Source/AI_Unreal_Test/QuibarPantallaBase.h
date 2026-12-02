#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "QuibarTipos.h"
#include "QuibarPantallaBase.generated.h"

class UQuibarButtonBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAccionPrincipal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnJugar, EDificultadQuibar, Dificultad, FName, Mapa);

/** Base de cada pantalla del menú: expone el CTA (foco inicial) y avisa al root. */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarPantallaBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Pantalla")
	FOnAccionPrincipal OnAccionPrincipal;
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Pantalla")
	FOnJugar OnJugar;

	/** Lo llama el root al mostrar la pantalla: enfoca el CTA y dispara AlActivar. */
	void Activar(APlayerController* PC);

	/** Para ¡JUGAR!: avisa al root con la selección actual. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Pantalla")
	void NotificarJugar(EDificultadQuibar Dificultad, FName Mapa) { OnJugar.Broadcast(Dificultad, Mapa); }

	/** Teclado/mando sin foco de Slate. Devuelve true si la tecla se consumió. */
	virtual bool ProcesarTecla(const FKey& Tecla) { return false; }

	/** Gancho en C++ para las subclases (se ejecuta antes de AlActivar). */
	virtual void NativeAlActivar() {}

	/** Refrescar datos al mostrarse (p. ej. leer récords). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quibar|Pantalla")
	void AlActivar();

	/** Por defecto emite OnAccionPrincipal; Preparar lo sobrescribe para llamar NotificarJugar. */
	UFUNCTION(BlueprintNativeEvent, Category = "Quibar|Pantalla")
	void AlPulsarCTA();
	virtual void AlPulsarCTA_Implementation() { OnAccionPrincipal.Broadcast(); }

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UQuibarButtonBase> BotonCTA;

	/** Widget opcional (nombre "Pulso") que late suavemente, p. ej. "Toca para comenzar". */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Pulso;

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	float TiempoPulso = 0.f;
	void ManejarCTA() { AlPulsarCTA(); }
};
