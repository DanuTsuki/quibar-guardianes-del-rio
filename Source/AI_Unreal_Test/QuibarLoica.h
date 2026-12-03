#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarLoica.generated.h"

class USceneComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Escenas de la Loica chilena (final del nivel 3). Llorar = nido 1, Pulgar = nido 2 (like), Bailar = nido 3 (breakdance), Volar = solo el vuelo. */
UENUM(BlueprintType)
enum class EQuibarEscenaLoica : uint8
{
	Llorar UMETA(DisplayName = "Llorar (nido 1)"),
	Pulgar UMETA(DisplayName = "Pulgar arriba (nido 2)"),
	Bailar UMETA(DisplayName = "Bailar (nido 3)"),
	Volar UMETA(DisplayName = "Solo vuelo")
};

/**
 * Pajarito Loica chilena articulado (16 piezas con pivotes, de `quibar_pajarito_loica_biobio_tier1.glb`, ver SourceArt/glb2loica.py)
 * con las animaciones del generador web portadas a C++ (el GLB solo trae la malla, las animaciones eran código JS): vuelo de llegada,
 * llanto con alas en los ojos, sentado con pulgar arriba y breakdance. La matemática se hace en el espacio glTF (Y arriba, +Z al frente,
 * metros) y se convierte a Unreal al aplicar (x, -z, y) × `UnidadCm`; el frente del ave mira a -Y del actor.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarLoica : public AActor
{
	GENERATED_BODY()

public:
	AQuibarLoica();

	virtual void Tick(float DeltaTime) override;

	/** Empieza la escena desde cero (opcionalmente con el vuelo de llegada de 1,35 s antes de la reacción). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Loica")
	void Reproducir(EQuibarEscenaLoica NuevaEscena, bool bNuevoConVuelo = true);

	/** Detiene la animación y esconde al ave. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Loica")
	void Ocultar();

	/** Escena que se reproduce sola al empezar el juego (útil para probar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Loica")
	bool bAutoReproducir = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Loica")
	EQuibarEscenaLoica EscenaInicial = EQuibarEscenaLoica::Llorar;

	/** Centímetros por metro del modelo (el generador exporta con 50x = escala de juego). La escala del actor lo agranda aún más. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Loica", meta = (ClampMin = "1"))
	float UnidadCm = 50.f;

	/** Z (metros del modelo) donde aterriza en el vuelo; 0.04 en el nido normal/llanto y 0.42 en el escenario del baile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Loica")
	float AterrizajeZ = 0.04f;

	/** Agranda solo al ave (no el nido) alrededor de su centro, manteniendo los pies a la misma altura. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Loica", meta = (ClampMin = "0.2"))
	float EscalaAve = 1.0f;

	/** Posición actual del ave en el mundo (la usa la cámara del final). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Loica")
	FVector PosicionAve() const;

	/** Segundos desde el último Reproducir (incluye el vuelo de llegada). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Loica")
	float TiempoEscena() const { return Tiempo; }

	/** Duración de un ciclo completo de la escena actual, contando el vuelo de llegada (llanto 2,8 s, pulgar 2,6 s, baile 4,8 s). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Loica")
	float DuracionCiclo() const;

protected:
	virtual void BeginPlay() override;

private:
	enum EPieza : int32
	{
		P_Cuerpo, P_Cabeza, P_OjoI, P_OjoD, P_LagrimaI, P_LagrimaD, P_PicoInf,
		P_AlaI, P_PuntaAlaI, P_PulgarI, P_AlaD, P_PuntaAlaD, P_PulgarD,
		P_Cola, P_PataI, P_PataD, P_Num
	};

	UPROPERTY() TObjectPtr<USceneComponent> RaizAve;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Piezas;

	// Pose actual (espacio glTF, metros / radianes)
	FVector Pos[P_Num];
	FQuat Rot[P_Num];
	FVector Esc[P_Num];
	bool bVis[P_Num];
	FVector RaizPos = FVector::ZeroVector;
	FQuat RaizRot = FQuat::Identity;

	// Partículas (lágrimas y chispas), simuladas en el espacio del nido (glTF, metros) como en el generador web
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PoolComps;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> PoolMats;
	struct FParticula { FVector Pos = FVector::ZeroVector; FVector Vel = FVector::ZeroVector; float Vida = 0.f; bool bLagrima = false; };
	TArray<FParticula> Particulas;
	int32 IdxPadre[P_Num];
	float Dt = 0.f;

	void CrearPool();
	void LimpiarParticulas();
	void Emitir(bool bLagrima, const FVector& Origen, const FVector* VelOverride = nullptr);
	void ActualizarParticulas(float DeltaTime);
	/** Punto local de una pieza -> espacio del nido (sube por la cadena de pivotes hasta la raíz del ave). */
	FVector ANido(int32 Pieza, const FVector& Local) const;

	EQuibarEscenaLoica Escena = EQuibarEscenaLoica::Llorar;
	bool bConVuelo = true;
	bool bActiva = false;
	float Tiempo = 0.f;

	void PoseNeutra();
	void Aplicar();
	void AnimVuelo(float T01, float ZAterrizaje);
	void AnimLlorar(float T);
	void AnimPulgar(float T);
	void AnimBailar(float T);

	FVector CabezaACuerpo(const FVector& P) const;
	void ApuntarAla(float Signo, const FVector& PuntaLocal, const FVector& HombroBase, const FVector& Objetivo, const FVector& CaraN, FVector& OutPos, FQuat& OutRot) const;
};
