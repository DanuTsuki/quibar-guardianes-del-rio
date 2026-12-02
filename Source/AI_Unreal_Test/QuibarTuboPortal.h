#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarTuboPortal.generated.h"

class AQuibarNadador;
class AQuibarRedRescate;
class UBoxComponent;
class UQuibarFundidoWidget;

/**
 * Boca de un tubo que lleva a otra zona. Al entrar el nadador: fundido a negro, teletransporte a `Destino`
 * (en el agua o en la zona seca, según `bDestinoEnTierra`) y fundido de vuelta. Sin control durante el cambio.
 * El `Destino` es cualquier actor (p. ej. un TargetPoint): el nadador aparece en su ubicación.
 *
 * Opciones del tubo de entrada de la sala central:
 *  - `RedRequerida`: el tubo está tapado (muro invisible `Bloqueo` en la boca) hasta que se libera el pez de esa red.
 *  - `PuntoEntrada`: al acercarse (zona del portal) el nadador sigue solo, nadando hasta ese punto dentro del tubo, mientras
 *    el fundido a negro es muy corto: simula entrar al tubo (< 1 s) en vez de una pantalla de carga.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarTuboPortal : public AActor
{
	GENERATED_BODY()

public:
	AQuibarTuboPortal();

	/** Dónde aparece el nadador. Para zona seca, el punto va a la altura de los pies + ~100 cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal")
	TObjectPtr<AActor> Destino;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal")
	bool bDestinoEnTierra = true;

	/** Título de la pantalla de carga. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal")
	FText Mensaje = FText::FromString(TEXT("Entrando al tubo"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal", meta = (ClampMin = "0.05"))
	float DuracionFundido = 0.6f;

	/** Segundos que se queda en negro con "Cargando...". 0 = abre enseguida. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal", meta = (ClampMin = "0"))
	float DuracionCarga = 5.f;

	/** Muestra el texto "Cargando..." en el negro (apagado, el cambio es solo un parpadeo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal")
	bool bMostrarCargando = true;

	/** Semitamaño de la zona que activa el portal (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal")
	FVector ExtensionZona = FVector(200.f, 400.f, 200.f);

	// --- Entrada automática ---

	/** Si se asigna, el nadador entra solo hasta este punto (dentro del tubo) al tocar la zona. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Automatico")
	TObjectPtr<AActor> PuntoEntrada;

	/** Velocidad (cm/s) a la que nada solo hasta PuntoEntrada: la del nado normal, para que parezca que sigue nadando. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Automatico", meta = (ClampMin = "100"))
	float VelocidadGuia = 650.f;

	// --- Tapado hasta rescatar al pez ---

	/** Si se asigna, el tubo está cerrado hasta que se corte esta red. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Rescate")
	TObjectPtr<AQuibarRedRescate> RedRequerida;

	/** Posición (relativa al portal) y semitamaño del muro invisible que tapa la boca del tubo mientras esté cerrado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Rescate")
	FVector PosicionBloqueo = FVector(1000.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Rescate")
	FVector ExtensionBloqueo = FVector(60.f, 700.f, 320.f);

	/** Segundos tras cortar la red (la celebración) hasta devolver el control y abrir el tubo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Portal|Rescate", meta = (ClampMin = "0"))
	float EsperaTrasRescate = 2.4f;

	UFUNCTION(BlueprintPure, Category = "Quibar|Portal")
	bool EstaAbierto() const { return bAbierto; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void AlEntrar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Resultado);

	UFUNCTION()
	void AlLiberarse();

	void Abrir();
	void PasoFundido();
	void CambiarZona();
	void TerminarCambio();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Bloqueo;

	UPROPERTY(Transient)
	TObjectPtr<UQuibarFundidoWidget> Fundido;

	UPROPERTY(Transient)
	TObjectPtr<AQuibarNadador> Viajero;

	FTimerHandle Temporizador;
	bool bEnCurso = false;
	bool bAbierto = true;
};
