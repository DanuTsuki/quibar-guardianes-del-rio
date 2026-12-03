#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarNombreWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UWidget;

/**
 * Pantalla "¿Cómo te llamas?" (apodo de hasta 3 letras, con filtro de groserías en QuibarFiltroNombres.h) del inicio de cada sesión del kiosco, armada por código con el pack de arte:
 * tablero de madera con cinta, placa con casillas que se rellenan con rebote, teclado en pantalla (táctil),
 * Quíbar que reacciona a cada letra y saludo "¡HOLA, NOMBRE!" al confirmar.
 *
 * Entrada: táctil/ratón (toca una tecla), teclado físico (escribir directo, flechas mueven, ESPACIO/Enter pulsa la
 * tecla marcada, Retroceso borra, Esc con el nombre vacío cancela) y mando (cruceta/stick, A pulsa, B borra, Start = LISTO).
 * Al confirmar avisa a AQuibarSelectorController::NombreConfirmado.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarNombreWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Apodo de 3 letras como máximo (estilo arcade; pedido del docente para la pantalla pública). */
	static constexpr int32 MaxLetras = 3;

	/** Segundos sin tocar nada antes de volver a la panorámica (el visitante se fue). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nombre")
	float SegundosInactividad = 45.f;

	/** Duración del saludo antes de pasar a elegir nivel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nombre")
	float SegundosSaludo = 1.3f;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyChar(const FGeometry& InGeometry, const FCharacterEvent& InCharEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

private:
	enum class EAccion : uint8 { Letra, Borrar, Listo };

	struct FTecla
	{
		FString Etiqueta;
		EAccion Accion = EAccion::Letra;
		int32 Fila = 0;
		FVector2D Pos = FVector2D::ZeroVector;		// esquina superior izquierda en el lienzo del teclado
		FVector2D Tam = FVector2D::ZeroVector;
		TObjectPtr<UBorder> Fondo;
		TObjectPtr<UWidget> Caja;
		float Pop = 0.f;
	};

	void Construir();
	void Pulsar(int32 Indice);
	void Escribir(TCHAR Letra);
	void Borrar();
	void Confirmar();
	void Mover(int32 DFila, int32 DCol);
	int32 TeclaBajoPuntero(const FPointerEvent& Evento) const;
	void ActualizarCasillas();
	void Avisar(const FString& Texto);
	void MarcarActividad() { Inactivo = 0.f; }
	void RestaurarSubtitulo();
	int32 IndiceListo() const;

	UPROPERTY() TObjectPtr<UWidget> Tablero;
	UPROPERTY() TObjectPtr<UBorder> Atenuado;
	UPROPERTY() TObjectPtr<UWidget> Placa;
	UPROPERTY() TObjectPtr<UCanvasPanel> LienzoTeclas;
	UPROPERTY() TObjectPtr<UWidget> CajaTeclado;
	UPROPERTY() TObjectPtr<UWidget> Zorro;
	UPROPERTY() TObjectPtr<UTextBlock> TxtSubtitulo;
	UPROPERTY() TObjectPtr<UTextBlock> TxtSaludo;
	UPROPERTY() TArray<TObjectPtr<UBorder>> Casillas;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> LetrasCasilla;

	TArray<FTecla> Teclas;
	TArray<float> PopCasilla;
	FString Nombre;
	int32 Seleccion = 0;
	float Reloj = 0.f;
	float Inactivo = 0.f;
	float Temblor = 0.f;
	float ZorroPulso = 0.f;
	float AvisoRestante = 0.f;
	float TSaludo = -1.f;
	bool bSaliendo = false;
};
