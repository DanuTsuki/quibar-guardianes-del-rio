#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarFundidoWidget.generated.h"

class UBorder;
class UQuibarPantallaCargaWidget;

/**
 * Pantalla de carga del tubo: se funde a negro, muestra la pantalla de carga del pack de Gemini (UQuibarPantallaCargaWidget:
 * fondo del nivel, Quíbar, barra de progreso y dato curioso con foto) y vuelve a transparente.
 * Se arma por código, sin asset WBP. La usa AQuibarTuboPortal para el cambio entre el agua y la zona seca.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarFundidoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;

	/** Título de la placa superior de la pantalla de carga (p. ej. "Entrando al tubo"). Vacío = nombre del nivel. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Fundido")
	void SetMensaje(const FText& Mensaje);

	/**
	 * Prepara la pantalla de carga: dato curioso del nivel actual (sin repetir en la sesión), fondo y título.
	 * SegundosCarga = lo que dura en negro; la barra de progreso lo recorre completo.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Fundido")
	void NuevoDato(float SegundosCarga = 5.f);

	/** Funde a negro en Duracion segundos. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Fundido")
	void IrANegro(float Duracion);

	/** Funde de negro a transparente en Duracion segundos. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Fundido")
	void IrATransparente(float Duracion);

	/** Apaga la pantalla de carga (para fundidos muy cortos que solo simulan el cambio de zona). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Fundido")
	void SetMostrarCargando(bool bMostrar) { bMostrarCargando = bMostrar; }

	UFUNCTION(BlueprintPure, Category = "Quibar|Fundido")
	bool EstaTransparente() const { return Alfa <= 0.001f && AlfaObjetivo <= 0.001f; }

private:
	void Construir();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Velo;

	UPROPERTY(Transient)
	TObjectPtr<UQuibarPantallaCargaWidget> Pantalla;

	FText Titulo;
	float Alfa = 0.f;
	float AlfaObjetivo = 0.f;
	float VelocidadAlfa = 2.f;
	float SegundosCarga = 5.f;
	bool bProgresoIniciado = false;
	bool bMostrarCargando = true;
};
