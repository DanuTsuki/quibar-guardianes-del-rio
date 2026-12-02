#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarFinalWidget.generated.h"

class UWidget;

/**
 * Pantalla de cierre del nivel 2: el pez quedó libre en un río lejos de la represa. Armada por código (sin WBP):
 * título, mensaje y "Volver a jugar". Espacio, Enter o el botón inferior del mando vuelven al inicio (nivel 1 = atracción).
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarFinalWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FString Titulo = TEXT("¡Lo lograste!");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FString Mensaje = TEXT("Quíbar llevó al pez a un río seguro,\nlejos de la represa. ¡Ahora puede nadar libre!");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FString Indicacion = TEXT("Pulsa ESPACIO para volver a jugar");

	/** Nivel que se abre al terminar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FName NivelSiguiente = TEXT("lvl1");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0"))
	float DuracionEntrada = 0.6f;

	UFUNCTION(BlueprintCallable, Category = "Quibar|Final")
	void Continuar();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& Geometria, float Dt) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometria, const FKeyEvent& Evento) override;

private:
	void Construir();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> Tarjeta;

	float Tiempo = 0.f;
	bool bSaliendo = false;
};
