#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFinalNido.generated.h"

class AQuibarLoica;
class UBoxComponent;
class UCameraComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Final del nivel 3. Al entrar el jugador en la zona: lo detiene, lee cuántas ramitas juntó (`Elementos`), las "deja" volando hasta
 * el sitio del nido y construye el nido según la cantidad:
 *   menos de `UmbralNido2` (15)  -> nido 1 (horroroso), la Loica llega y llora;
 *   de 15 a `UmbralNido3` (30)   -> nido 2 (normal), la Loica se sienta y da el pulgar arriba;
 *   más de 30                    -> nido 3 (mansión), la Loica llega y hace breakdance.
 * El nido y el ave se colocan en `PuntoNido` (relativo a este actor), con escala `EscalaNido` y girados `GiroNido` (180° = de cara a la cámara).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFinalNido : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFinalNido();

	virtual void Tick(float DeltaTime) override;

	/** Con menos de este número de ramitas: nido 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	int32 UmbralNido2 = 15;

	/** Con más de este número de ramitas: nido 3 (de UmbralNido2 a UmbralNido3, nido 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	int32 UmbralNido3 = 30;

	/** Dónde queda el nido respecto a este actor (cm). Por defecto 7 m por delante del camino (-Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FVector PuntoNidoRelativo = FVector(0.f, -700.f, 0.f);

	/** Agranda nido y ave a la vez (1 = tamaño del generador: nido de ~1 a 2 m, ave de ~30 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0.1"))
	float EscalaNido = 3.f;

	/** Giro (grados) del nido y el ave: 180 = el frente del ave mira a +Y, hacia la cámara que viene por el camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	float GiroNido = 180.f;

	/** Segundos que tardan en llegar las ramitas al nido antes de que aparezca. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0.2"))
	float DuracionRamitas = 1.6f;

	/** Cantidad máxima de ramitas que se dibujan volando (por rendimiento). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0", ClampMax = "50"))
	int32 MaxRamitasVolando = 16;

	/** Punto de vista de la cámara del final, en metros del modelo (x derecha, y arriba, z hacia donde mira el ave), relativo al nido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Camara")
	FVector VistaCamaraM = FVector(2.2f, 2.0f, 7.0f);

	/** Segundos que tarda la cámara del jugador en pasar a la del final. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Camara", meta = (ClampMin = "0"))
	float MezclaCamara = 0.8f;

	/** Segundos que se ve la escena del final (desde que aparece el nido) antes de volver al selector de niveles. 0 = no vuelve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0"))
	float SegundosAntesDeVolver = 12.f;

	/** Prueba en el editor: si es 1..3, al empezar el juego muestra ese nido de inmediato (sin recoger nada). 0 = normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|PRUEBA", meta = (ClampMin = "0", ClampMax = "3"))
	int32 ForzarNido = 0;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PuntoNido;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Nido;

	/** Cámara cinemática: mira al nido y sigue al ave desde que llega volando hasta que baila, llora o da el pulgar. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camara;

private:
	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit);

	void Empezar(int32 Ramitas);
	void MostrarNido();

	UPROPERTY() TObjectPtr<UStaticMesh> MallaNido[3];
	UPROPERTY() TObjectPtr<UStaticMesh> MallaRamita;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Volando;
	UPROPERTY() TObjectPtr<AQuibarLoica> Loica;

	enum class EFase : uint8 { Espera, Ramitas, Nido };
	EFase Fase = EFase::Espera;
	int32 NidoElegido = 1;
	bool bAveLlego = false;
	bool bVolvio = false;
	float Reloj = 0.f;
	FVector Origen = FVector::ZeroVector;
	TArray<float> Retardos;
};
