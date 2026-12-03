#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarFinNivelWidget.generated.h"

class UWidget;
class UButton;
class UCanvasPanel;
class UTextBlock;
class UTexture2D;

/** Datos del resumen que se muestra al terminar el nivel. */
USTRUCT(BlueprintType)
struct FQuibarResumenFin
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) float TiempoSegundos = 0.f;
	UPROPERTY(BlueprintReadWrite) int32 SegundosRestantes = 0;
	UPROPERTY(BlueprintReadWrite) int32 Pinas = 0;
	UPROPERTY(BlueprintReadWrite) int32 Latas = 0;
	UPROPERTY(BlueprintReadWrite) int32 PuntosPinas = 0;
	UPROPERTY(BlueprintReadWrite) int32 PuntosLatas = 0;
	UPROPERTY(BlueprintReadWrite) int32 BonoTiempo = 0;
	/** Dificultad (0 fácil, 1 normal, 2 difícil), multiplicador, puntos antes del multiplicador y total final. */
	UPROPERTY(BlueprintReadWrite) int32 Dificultad = 1;
	UPROPERTY(BlueprintReadWrite) float Multiplicador = 1.f;
	UPROPERTY(BlueprintReadWrite) int32 PuntosBase = 0;
	UPROPERTY(BlueprintReadWrite) int32 Total = 0;
	/** Posición 1..5 en la tabla local, 0 si no entró. */
	UPROPERTY(BlueprintReadWrite) int32 Posicion = 0;
};

/**
 * Pantalla de fin de nivel, construida por código (sin asset WBP):
 * 1) marcador de latas y puntos mientras se tiran al tarro (cada lata suma y muestra un "+N" flotante),
 * 2) resumen con puntos que se van sumando,
 * 3) dos opciones: ir al nivel siguiente o jugar de nuevo (botón táctil, teclado o mando).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarFinNivelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Nivel al que lleva "Siguiente" y nivel de arranque del kiosco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|FinNivel")
	FName NivelSiguiente = TEXT("lvl2");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|FinNivel")
	FName NivelInicio = TEXT("lvl1");

	/** Segundos sin elegir antes de volver al inicio del kiosco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|FinNivel")
	float EsperaSinElegir = 40.f;

	/** Muestra el marcador. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|FinNivel")
	void Configurar(int32 InTotalLatas, int32 InPuntosPorLata);

	/** Una lata cayó en el tarro: +puntos, contador y "+N" flotante. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|FinNivel")
	void SumarLata();

	/** Cambia el marcador por el resumen final. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|FinNivel")
	void MostrarResumen(const FQuibarResumenFin& Resumen);

protected:
	// --- Variantes por nivel (las sobrescribe UQuibarFinNivel2Widget); se llaman al construir, antes de tocar propiedades ---
	virtual FString TituloNivel() const { return TEXT("¡NIVEL 1 COMPLETADO!"); }
	/** Si es false no hay fila de piñas (el nivel 2 solo cuenta vasos). */
	virtual bool UsaFilaPinas() const { return true; }
	virtual FString EtiquetaLatas() const { return TEXT("Latas al tarro"); }
	virtual UTexture2D* IconoLatas() const;
	/** Texto del botón "Siguiente" (todos los botones vuelven al selector del kiosco). */
	virtual FString TextoSiguiente() const { return TEXT("Ir al Nivel 2"); }

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION()
	void AlPulsarSiguiente();

	UFUNCTION()
	void AlPulsarRepetir();

	void Construir();
	void IrANivel(FName Nivel, bool bReiniciarPartida);
	void EnlazarElementos();
	/** Si Marcador es un Widget Blueprint propio (WBP_MarcadorLatas), toma de él TxtLatas y TxtPuntos por nombre. */
	void EnlazarMarcador();

	// Elementos de la pantalla. Si existe un Widget Blueprint hijo (WBP_FinNivel) se enlazan por NOMBRE;
	// si no existe, Construir() arma una versión por código con los mismos nombres.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UCanvasPanel> Raiz;		// lienzo donde salen los "+N"
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Marcador;		// marcador durante el lanzamiento
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TxtLatas;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TxtPuntos;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> PanelResumen;	// tablero del resumen
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Fila0;		// Tiempo de carrera
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Fila1;		// Piñas
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Fila2;		// Latas
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Fila3;		// Tiempo que sobró
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Valor0;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Valor1;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Valor2;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Valor3;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> PlacaTotal;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TxtTotal;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TxtPosicion;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> Zorro;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UWidget> PanelBotones;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UButton> BtnSiguiente;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional)) TObjectPtr<UButton> BtnRepetir;

private:
	UPROPERTY() TArray<TObjectPtr<UWidget>> Filas;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> Valores;

	struct FPopup
	{
		TWeakObjectPtr<UTextBlock> Texto;
		float Edad = 0.f;
	};
	TArray<FPopup> Popups;

	int32 TotalLatas = 0;
	int32 Latas = 0;
	int32 PuntosPorLata = 10;
	float PuntosObjetivo = 0.f;
	float PuntosMostrados = -1.f;
	float Rebote = 0.f;

	bool bResumen = false;
	bool bBotonesListos = false;
	bool bSaliendo = false;
	float Reloj = 0.f;
	int32 FilasVisibles = 0;
	int32 TotalFinal = 0;
};
