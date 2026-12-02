#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPlataformaTrampa.generated.h"

class AQuibarNadador;
class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Una de las 12 plataformas del set "Zona Tuberías Angostura" (Plat_01..Plat_12) para la sala a pie del nivel 2.
 * El FBX no trae animación: el comportamiento se programa aquí según `Indice`:
 *  1 pinchos retráctiles · 2 pinchos bajo la tubería (fijos) · 3 rodillo giratorio · 4 dos trampas alternadas · 5 válvula + pinchos laterales
 *  6 rejilla quebradiza (se cae al pisarla) · 7 elevador · 8 trampolín · 9 cinta transportadora + pinchos · 10 puente con mazas
 *  11 balancín · 12 isla con collar de pinchos giratorio.
 * Piezas (mallas SM_PlatNN_*): Base (con colisión), PeligroA/PeligroB (pinchos; el daño lo dan esferas, sin colisión) y Extra
 * (volante de la 5, tablero del balancín de la 11). Origen = centro de la superficie de pisada.
 * Los pinchos hacen reaparecer a Quíbar sobre la plataforma, del lado del que venía.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlataformaTrampa : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPlataformaTrampa();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Número de plataforma del set (1..12): decide el comportamiento. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Indice = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Mallas")
	TObjectPtr<UStaticMesh> MallaBase;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Mallas")
	TObjectPtr<UStaticMesh> MallaPeligroA;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Mallas")
	TObjectPtr<UStaticMesh> MallaPeligroB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Mallas")
	TObjectPtr<UStaticMesh> MallaExtra;

	/** Desfase del ciclo (s), para no sincronizar varias trampas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	float Desfase = 0.f;

	// --- Pinchos retráctiles (1 y 4) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Pinchos", meta = (ClampMin = "0.1"))
	float TiempoReposo = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Pinchos", meta = (ClampMin = "0"))
	float TiempoAviso = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Pinchos", meta = (ClampMin = "0.1"))
	float TiempoArriba = 1.2f;

	/** Desde cuánto de subida (0..1) los pinchos hacen daño. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Pinchos", meta = (ClampMin = "0", ClampMax = "1"))
	float UmbralDanio = 0.5f;

	// --- Movimientos ---
	/** Grados por segundo del rodillo (3) y del collar (12). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float VelocidadGiro = 140.f;

	/** Amplitud (grados) y periodo (s) de las mazas del puente (10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float AmplitudPendulo = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento", meta = (ClampMin = "0.5"))
	float PeriodoPendulo = 2.6f;

	/** Carrera (cm) y periodo (s) del elevador (7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float AmplitudElevador = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento", meta = (ClampMin = "0.5"))
	float PeriodoElevador = 4.5f;

	/** Velocidad vertical (cm/s) con que el trampolín (8) lanza a Quíbar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float FuerzaRebote = 1350.f;

	/** Velocidad (cm/s, hacia +X) de la cinta transportadora (9). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float VelocidadCinta = 170.f;

	/** Segundos que tiembla la rejilla (6) antes de caer y que tarda en volver. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento", meta = (ClampMin = "0.1"))
	float TiempoQuebrar = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento", meta = (ClampMin = "1"))
	float TiempoRegreso = 4.f;

	/** Inclinación máxima (grados) del balancín (11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma|Movimiento")
	float InclinacionMax = 12.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PeligroA;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PeligroB;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Extra;

	/** Volumen sobre la superficie de pisada: detecta que Quíbar está encima. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaPie;

private:
	float AlturaCiclo(float Tiempo) const;
	bool EstaEncima(const AQuibarNadador* N) const;
	bool PinchosTocan(const UStaticMeshComponent* Comp, int32 Slot, const AQuibarNadador* N) const;
	void Danar(AQuibarNadador* N);

	float Reloj = 0.f;
	float EnfriamientoDanio = 0.f;
	float EnfriamientoRebote = 0.f;
	FVector Origen = FVector::ZeroVector;
	float MediaLongitud = 300.f;
	float SignoInclinacion = 1.f;
	float InclinacionActual = 0.f;

	// Rejilla quebradiza
	int32 EstadoRejilla = 0; // 0 firme, 1 temblando, 2 cayendo, 3 oculta
	float TiempoRejilla = 0.f;
};
