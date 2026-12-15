#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarMisionWidget.generated.h"

class UButton;
class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UTextBlock;
class UWidget;

/**
 * Pantalla de misión ("¡AYUDA A QUÍBAR A ...!") que se muestra al empezar cada nivel (pack de Gemini "Briefing v2",
 * 25-11-2026): fondo del nivel, banner con el título, Quíbar señalando los 3 pasos de la misión, tabla de MEJORES PUNTAJES
 * (top 5 del nivel) y el botón ¡JUGAR!. Se arma por código sobre un lienzo de 1920x1080 escalado a pantalla completa;
 * las posiciones están medidas sobre los mockups del pack. Texturas en /Game/Quibar/Mision (T_Mision_*) y fondos
 * T_Carga_BG_N1..3 de /Game/Quibar/Carga.
 *
 * Teclado/mando: ESPACIO, ENTER o A = jugar; ESC o B = volver al selector (lo reenvía AQuibarPlayerController). También
 * se puede tocar el botón. Tras ¡JUGAR! puede mostrar la cuenta 3-2-1-¡YA! (niveles 2 y 3; el nivel 1 la hace su Blueprint).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarMisionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;

	/** Pone fondo, título, iconos y textos del nivel (1..3) y rellena la tabla de mejores tiempos. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Mision")
	void Preparar(int32 Nivel);

	/** Vuelve a leer el top 5 del nivel actual. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Mision")
	void RefrescarRecords();

	/** Arranca la cuenta 3-2-1-¡YA! (oculta la misión); al terminar emite OnCuentaTerminada. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Mision")
	void IniciarCuenta();

	/** Procesa una tecla o botón de mando; devuelve true si la consumió. */
	bool ProcesarTecla(const FKey& Tecla);

	/** Se pulsó ¡JUGAR! (por toque o tecla). */
	FSimpleMulticastDelegate OnJugar;

	/** Se pulsó ESC / B. */
	FSimpleMulticastDelegate OnVolver;

	/** Terminó la cuenta regresiva. */
	FSimpleMulticastDelegate OnCuentaTerminada;

	bool EstaEnCuenta() const { return bEnCuenta; }

private:
	void Construir();
	UImage* NuevaImagen(const TCHAR* Carpeta, const TCHAR* Textura);
	UCanvasPanelSlot* Colocar(UWidget* Hijo, FVector2D Posicion, FVector2D Tamano, FVector2D Alineacion = FVector2D::ZeroVector);
	UTextBlock* NuevoTexto(const FString& Texto, int32 Tamano, const FLinearColor& Color, ETextJustify::Type Justificacion,
		FVector2D Posicion, FVector2D Tamano2, FVector2D Alineacion);
	void NuevaTeclaControl(const FString& Texto, float X, float Ancho, bool bBoton, const FLinearColor& ColorBoton);

	UFUNCTION()
	void AlClicJugar();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Lienzo;

	/** Todo lo de la misión (menos el fondo): se oculta al empezar la cuenta. */
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Contenido;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Fondo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Vineta;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtTitulo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> IconosPaso[3];

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtPaso[3];

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtRecNombre[5];

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtRecPuntos[5];

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TxtCuenta;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BotonJugar;

	int32 NivelActual = 1;
	bool bEnCuenta = false;
	float TiempoCuenta = 0.f;
	int32 PasoCuenta = -1;
	float Desvanecer = 0.f;
	bool bYaJugo = false;
};
