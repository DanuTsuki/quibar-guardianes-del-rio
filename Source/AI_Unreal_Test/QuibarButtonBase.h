#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarButtonBase.generated.h"

class UButton;
class UTextBlock;
class UImage;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnQuibarClick);
DECLARE_MULTICAST_DELEGATE(FOnQuibarClickNative);

/** Base de los botones del menú: escala al presionar (0.96) y al ganar foco (1.06). */
UCLASS(Abstract)
class AI_UNREAL_TEST_API UQuibarButtonBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Boton")
	FOnQuibarClick OnClick;
	FOnQuibarClickNative OnClickNative;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	FText Texto;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float EscalaPresionado = 0.96f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float EscalaFoco = 1.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float VelocidadEscala = 18.f;

	/** Relleno normal (#12474D) y seleccionado (#2EC4D6). Naranja CTA = #FF8A1F en la instancia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	FLinearColor ColorFondo = FLinearColor::FromSRGBColor(FColor(18, 71, 77, 217));
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	FLinearColor ColorFondoSeleccionado = FLinearColor::FromSRGBColor(FColor(46, 196, 214, 255));
	/** Color del borde del relleno (turquesa por defecto; blanco para el botón ¡JUGAR!). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	FLinearColor ColorBorde = FLinearColor::FromSRGBColor(FColor(46, 196, 214, 230));
	/** Si se asigna, el relleno usa esta textura (y la seleccionada) en vez de un color plano. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	TObjectPtr<UTexture2D> TexturaNormal;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	TObjectPtr<UTexture2D> TexturaSeleccionada;
	/** Si el botón se usa con SetSeleccionado: el elegido crece y los demás se atenúan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float EscalaSeleccionado = 1.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float OpacidadNoSeleccionado = 0.7f;
	/** Deshabilitado y atenuado ("Pronto"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	bool bBloqueado = false;

	/** Tamaño de la fuente de la etiqueta (0 = el definido en el widget). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	float TamanoFuente = 0.f;
	/** Latido suave en reposo (para el botón ¡JUGAR!). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Boton")
	bool bPulsar = false;

	UFUNCTION(BlueprintCallable, Category = "Quibar|Boton")
	void SetSeleccionado(bool bSel);

	/** Da foco de usuario (gamepad/teclado) al botón interno. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Boton")
	void EnfocarPara(APlayerController* PC);

	UFUNCTION(BlueprintCallable, Category = "Quibar|Boton")
	void SetHabilitado(bool bHabilitado);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> Boton;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Etiqueta;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UImage> Fondo;
	/** Anillo turquesa; solo visible con foco de teclado/gamepad. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidget> IndicadorFoco;

	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

private:
	UFUNCTION() void ManejarClick();
	UFUNCTION() void ManejarPresionado();
	UFUNCTION() void ManejarSoltado();

	void AplicarColor();

	bool bSeleccionado = false;
	bool bUsaSeleccion = false;
	bool bPresionado = false;
	bool bConFoco = false;
	float EscalaActual = 1.f;
	float TiempoPulso = 0.f;
};
