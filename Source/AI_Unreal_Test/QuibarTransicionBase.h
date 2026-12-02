#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarTransicionBase.generated.h"

class UImage;
class UTextBlock;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UQuibarPantallaCargaWidget;

/**
 * Transición entre mapas: el círculo se cierra hasta apagar la pantalla, aparece la pantalla de carga (pack de Gemini:
 * fondo del nivel, Quíbar, barra y dato curioso con foto, ver UQuibarPantallaCargaWidget) y se abre el mapa; en el mapa
 * nuevo el widget vuelve a mostrar la carga (con el mismo dato) y abre el círculo.
 * La lógica está aquí; el aspecto vive en `WBP_Transicion` (/Game/Selector/UI), editable en el diseñador.
 *
 * Widgets del hijo (opcionales, nombres exactos): Img_Iris (usa el material del iris, parámetro "Radio"),
 * PanelCarga (cualquier widget: fondo + texto de carga) y Txt_Dato (TextBlock con el dato interesante).
 * Cada mapa que quiera transicionar debe crear uno (lo hacen AQuibarSelectorController y AQuibarPlayerController).
 */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarTransicionBase : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Cierra el círculo, muestra la carga y abre el mapa (nombre o ruta, p. ej. "lvl1"). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Transicion")
	void IrAMapa(FName Mapa, const FString& Opciones = TEXT(""));

	/** True mientras la transición está en curso (los controladores ignoran la entrada). */
	static bool EstaOcupada() { return bOcupada; }

	/** Material del iris (UI, translúcido) con el parámetro escalar "Radio". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Transicion")
	TObjectPtr<UMaterialInterface> MaterialIris;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Transicion", meta = (ClampMin = "0.1"))
	float SegundosCerrar = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Transicion", meta = (ClampMin = "0.1"))
	float SegundosAbrir = 0.8f;

	/** Segundos que se ve la pestaña de carga en cada mapa (salida y entrada). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Transicion", meta = (ClampMin = "0"))
	float SegundosCarga = 3.f;

	/** Radio con el círculo completamente abierto (1.2 cubre toda la pantalla 16:9). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Transicion")
	float RadioAbierto = 1.2f;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Iris;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PanelCarga;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Dato;

private:
	enum class EEstado : uint8 { Reposo, Cerrando, CargaSalida, CargaEntrada, Abriendo };

	void PonerRadio(float R);
	void MostrarCarga(bool bVer);

	/**
	 * Pone la pantalla de carga (UQuibarPantallaCargaWidget) cubriendo el panel de carga y la prepara: Nivel de destino
	 * (fondo y título), dato curioso y tramo de la barra de progreso (la salida llena la primera mitad, la llegada la segunda).
	 */
	void PonerPantallaCarga(int32 Nivel, int32 Dato, float ProgresoDesde, float ProgresoHasta);

	UPROPERTY(Transient)
	TObjectPtr<UQuibarPantallaCargaWidget> PantallaCarga;

	/** Dato y nivel mostrados en la carga de salida; el mapa siguiente muestra el mismo dato. */
	int32 IndiceDato = -1;
	int32 NivelDestino = 0;

	/** La próxima escena empieza con la pantalla apagada y la carga visible. */
	static bool bEntrada;
	static bool bOcupada;

	EEstado Estado = EEstado::Reposo;
	float T = 0.f;
	FName Destino;
	FString OpcionesDestino;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID;
};
