#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarAudioTipos.h"
#include "QuibarAjustesSonidoWidget.generated.h"

class UBorder;
class UTextBlock;
class UWidget;

/**
 * Pantalla "AJUSTES DE SONIDO" (se abre desde el selector con TAB / Y / triángulo), armada por código.
 * Cinco barras de 0 a 100 % en pasos de 10: GENERAL, MÚSICA, AMBIENTE, EFECTOS e INTERFAZ, más RESTABLECER y LISTO.
 * Los cambios se oyen al instante (UQuibarAudioSubsystem::FijarVolumen) y se guardan en este PC al salir,
 * así el kiosco conserva la mezcla aunque se apague o se cierre el juego.
 *
 * Abajo, una barra de ayuda con los glifos del dispositivo en uso (UQuibarGlifoWidget: teclado, Xbox o PlayStation).
 * Entrada: teclado (flechas, Enter/Espacio, Esc/Tab), mando (cruceta o palanca, A, B/Y) y ratón o toque
 * (los botones − y +, los segmentos de la barra y los dos botones de abajo).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarAjustesSonidoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Avisa que la pantalla se cerró (ya guardó); el selector devuelve el control. */
	FSimpleMulticastDelegate OnCerrado;

	/** Segundos sin tocar nada antes de guardar y cerrar sola (el personal se fue y el kiosco vuelve a su ciclo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Ajustes")
	float SegundosInactividad = 60.f;

	/** Guarda y cierra. */
	void Cerrar();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;

private:
	static constexpr int32 NumCanales = 5;
	static constexpr int32 NumSegmentos = 10;
	static constexpr int32 IndiceRestablecer = NumCanales;
	static constexpr int32 IndiceListo = NumCanales + 1;

	struct FFilaCanal
	{
		EQuibarCanalAudio Canal = EQuibarCanalAudio::General;
		TObjectPtr<UBorder> Fondo;
		TObjectPtr<UTextBlock> Etiqueta;
		TObjectPtr<UBorder> Menos;
		TObjectPtr<UBorder> Mas;
		TArray<TObjectPtr<UBorder>> Segmentos;
		TObjectPtr<UTextBlock> Porcentaje;
	};

	void Construir();
	void Refrescar();
	void Mover(int32 Delta);
	void Ajustar(int32 Fila, int32 Pasos);
	void FijarPaso(int32 Fila, int32 Paso);
	void Activar(int32 Indice);
	void Previsualizar(EQuibarCanalAudio Canal);
	void Sonar(EQuibarSonido Sonido);
	bool Pulsar(const FVector2D& PosPantalla);
	int32 PasoActual(int32 Fila) const;

	TArray<FFilaCanal> Filas;
	UPROPERTY() TObjectPtr<UBorder> BotonRestablecer;
	UPROPERTY() TObjectPtr<UBorder> BotonListo;
	UPROPERTY() TObjectPtr<UTextBlock> TxtAviso;
	UPROPERTY() TObjectPtr<UWidget> BarraAyuda;

	int32 Seleccion = 0;
	float Inactivo = 0.f;
	float Aviso = 0.f;
	bool bCerrado = false;
	/** Ambiente que sonaba al abrir: el menú no tiene ambiente, así que se pone el río para poder ajustarlo de oído. */
	EQuibarAmbiente AmbienteAlAbrir = EQuibarAmbiente::Ninguno;
};
