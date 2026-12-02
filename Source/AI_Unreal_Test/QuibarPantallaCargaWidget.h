#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarPantallaCargaWidget.generated.h"

class UCanvasPanelSlot;
class UImage;
class UProgressBar;
class USizeBox;
class UTextBlock;

/**
 * Pantalla de carga del juego (pack de Gemini "Pantalla de carga v4", 25-11-2026): fondo low-poly del nivel, placa con el
 * nombre del nivel, sticker 3D de Quíbar con anillo giratorio y resplandor, "CARGANDO..." con barra de progreso y una
 * tarjeta "¿SABÍAS QUE...?" con foto, nombre, nombre científico, dato y crédito (QuibarDatosCuriosos).
 *
 * Se arma por código sobre un lienzo de 1920x1080 (las posiciones son las del HTML de referencia
 * `Assets/00_Visor_Interactivo_Pantalla_Carga.html`) escalado a pantalla completa. Texturas en /Game/Quibar/Carga
 * (T_Carga_*), fuentes en SourceArt/pantalla_carga. La usan UQuibarTransicionBase (cambio de mapa) y UQuibarFundidoWidget (tubo).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarPantallaCargaWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;

	/**
	 * Elige fondo y título según el nivel (1..3; 0 = selector / parque), muestra el dato curioso IndiceDato y sortea
	 * uno de los dos stickers de Quíbar. Titulo vacío = el nombre del nivel.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Carga")
	void Preparar(int32 Nivel, int32 IndiceDato, const FText& Titulo);

	/** La barra sube de Desde a Hasta (0..1) en Segundos (aceleración suave al final). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Carga")
	void IniciarProgreso(float Desde, float Hasta, float Segundos);

	/** Fija la barra sin animar. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Carga")
	void PonerProgreso(float Valor);

private:
	void Construir();
	UImage* NuevaImagen(const TCHAR* Textura);
	UCanvasPanelSlot* Colocar(UWidget* Hijo, FVector2D Posicion, FVector2D Tamano, FVector2D Alineacion = FVector2D::ZeroVector);
	UTextBlock* NuevoTexto(const FString& Texto, int32 Tamano, const FLinearColor& Color, ETextJustify::Type Justificacion, FVector2D Posicion, FVector2D Tamano2, FVector2D Alineacion);

	UPROPERTY(Transient)
	TObjectPtr<class UCanvasPanel> Lienzo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Fondo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Resplandor;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Anillo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Sticker;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Pina;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Foto;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Barra;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtTitulo;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtCargando;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtNombre;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtCientifico;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtDato;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtCredito;

	UCanvasPanelSlot* SlotPina = nullptr;

	float Reloj = 0.f;
	float ProgresoDesde = 0.f;
	float ProgresoHasta = 0.f;
	float ProgresoDuracion = 0.f;
	float ProgresoTiempo = 0.f;
	float Progreso = 0.f;
};
