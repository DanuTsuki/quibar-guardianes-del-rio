#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPeligroPesca.generated.h"

class AQuibarNadador;
class UBoxComponent;
class UUserWidget;

/**
 * Aparejo de pesca peligroso (nivel 2): si el nadador se acerca demasiado al anzuelo/hilo/red (ObjetoPesca), este lo agarra
 * y se lo lleva hacia arriba fuera del agua; después aparece un panel de "perdiste" (reinicia con Espacio / mando).
 * La zona de agarre se calcula sola a partir de los límites de ObjetoPesca más Margen.
 * Se coloca un actor por aparejo y se asigna ObjetoPesca (p. ej. una AQuibarCriatura hilo_anzuelo_1).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPeligroPesca : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPeligroPesca();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Aparejo que se mueve con el nadador al llevárselo (anzuelo, hilo, red...). Vacío = solo la zona. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca")
	TObjectPtr<AActor> ObjetoPesca;

	/** Distancia extra (cm) alrededor del aparejo que cuenta como "acercarse demasiado". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca", meta = (ClampMin = "0"))
	float Margen = 220.f;

	/** Segundos que tarda el aparejo en enganchar al nadador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca", meta = (ClampMin = "0.05"))
	float DuracionAgarre = 0.6f;

	/** Cuánto sube (cm) el aparejo con el nadador colgado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca", meta = (ClampMin = "0"))
	float AlturaSubida = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca", meta = (ClampMin = "0.1"))
	float DuracionSubida = 2.4f;

	/** Segundos entre que termina la subida y aparece el panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca", meta = (ClampMin = "0"))
	float RetardoPanel = 0.3f;

	/** Panel de "perdiste" (hijo de UQuibarCaidaWidget). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca")
	TSubclassOf<UUserWidget> ClasePanelPerdido;

	/** Anzuelos sueltos ("anzuelo_solo") traen solo un trozo de hilo: se les añade un hilo recto hasta la superficie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo")
	bool bHiloAutomatico = true;

	/** Grosor del hilo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo", meta = (ClampMin = "0.5"))
	float GrosorHilo = 3.f;

	/** Altura (cm) de la superficie del agua; el hilo sigue un poco más arriba, fuera del encuadre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo")
	float ZSuperficie = 1200.f;

	/** Desplazamiento en X (cm) del hilo respecto al centro del anzuelo, para encajar con el cabo del modelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo")
	float DesplazamientoHiloX = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo")
	FLinearColor ColorHilo = FLinearColor(0.75f, 0.92f, 1.f);

	/** El hilo también agarra: la zona va desde el anzuelo hasta la superficie, así que hay que pasar por debajo del anzuelo (solo los anzuelos sueltos tienen ese hilo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo")
	bool bZonaHastaSuperficie = false;

	/** Si toca el hilo por encima del anzuelo, se queda quieto y el anzuelo sube por el hilo a esta velocidad (cm/s) hasta engancharlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pesca|Hilo", meta = (ClampMin = "50"))
	float VelocidadGancho = 1100.f;

	/** Evento para Blueprint: el nadador fue agarrado. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Quibar|Pesca")
	void AlAgarrar(AQuibarNadador* Nadador);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

private:
	enum class EFase : uint8 { Espera, Alzando, Agarrando, Subiendo, Fin };

	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit);

	void MostrarPanel();
	void CrearHilo();

	EFase Fase = EFase::Espera;
	float Tiempo = 0.f;
	TWeakObjectPtr<AQuibarNadador> Presa;
	FVector InicioPresa = FVector::ZeroVector;
	FVector PuntoGancho = FVector::ZeroVector;
	FVector InicioObjeto = FVector::ZeroVector;
	float SubidaGancho = 0.f;	// cuánto debe subir el anzuelo hasta alcanzar al nadador que tocó el hilo
	FTimerHandle TimerPanel;
};
