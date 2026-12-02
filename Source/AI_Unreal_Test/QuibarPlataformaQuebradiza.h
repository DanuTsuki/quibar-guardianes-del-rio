#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPlataformaQuebradiza.generated.h"

class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Una pieza (tablón) de la plataforma: su malla y su posición local respecto al origen del actor. */
USTRUCT(BlueprintType)
struct FQuibarPiezaQuebradiza
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	TObjectPtr<UStaticMesh> Malla = nullptr;

	/** Posición local (cm). El origen de la malla es el centro de su cara superior. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	FVector Posicion = FVector::ZeroVector;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FQuibarPlataformaRota);

/**
 * Plataforma que se rompe: al pisarla tiembla `TiempoAntesDeRomper` segundos y luego sus piezas caen una tras otra
 * (empezando por las más cercanas a quien la pisó). Pasado `TiempoRegreso` vuelve a aparecer en su sitio.
 * Hasta 8 piezas (Pieza0..Pieza7). Las piezas del set del nivel 3 (SM_P_cornisa_bN_s, SM_P_laja_bN_s, SM_P_tierra_bN_s) traen
 * el origen en la cara superior, por eso `Posicion` es solo el desplazamiento del tablón dentro de la plataforma.
 * Detecta al jugador por overlap con `ZonaPie` (un ACharacter controlado por el jugador, en el suelo).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlataformaQuebradiza : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPlataformaQuebradiza();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	TArray<FQuibarPiezaQuebradiza> Piezas;

	/** Segundos entre el primer pisotón y el momento en que empieza a caer (tiembla durante ese tiempo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0"))
	float TiempoAntesDeRomper = 1.2f;

	/** Segundos entre que cae una pieza y la siguiente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0"))
	float RetardoEntrePiezas = 0.1f;

	/** Segundos que pasan rota antes de volver a aparecer. 0 = no vuelve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0"))
	float TiempoRegreso = 4.f;

	/** Amplitud de la sacudida (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0"))
	float Sacudida = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "0"))
	float Gravedad = 2400.f;

	/** Profundidad (cm) a la que desaparecen las piezas al caer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma", meta = (ClampMin = "100"))
	float ProfundidadCaida = 3000.f;

	/** Mitad del tamaño (cm) de la zona de pisada; si es cero se calcula con las piezas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Plataforma")
	FVector ZonaExtension = FVector::ZeroVector;

	UPROPERTY(BlueprintAssignable, Category = "Quibar|Plataforma")
	FQuibarPlataformaRota AlRomperse;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaPie;

	/** Colisión del suelo: UNA caja fija que cubre todas las piezas (las piezas son solo visuales). Así el temblor no mueve la colisión
	 *  ni hay rendijas entre tablones (antes el personaje perdía el suelo y se quedaba en "cayendo" sin poder saltar). Se quita al empezar a caer. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Suelo;

private:
	static constexpr int32 MaxPiezas = 8;

	enum class EFase : uint8 { Reposo, Aviso, Cayendo, Roto };

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Componentes;

	struct FEstadoPieza
	{
		FVector Velocidad = FVector::ZeroVector;
		FVector Giro = FVector::ZeroVector;	// grados/s (pitch, yaw, roll)
		FVector PosicionActual = FVector::ZeroVector;
		FRotator RotacionActual = FRotator::ZeroRotator;
		float Retardo = 0.f;
		bool bCae = false;
	};
	TArray<FEstadoPieza> Estado;

	EFase Fase = EFase::Reposo;
	float Reloj = 0.f;
	float ReinicioEn = 0.f;	// tiempo que lleva rota
	float Aparicion = 1.f;	// 0..1 al reaparecer

	void IniciarAviso(const FVector& Punto);
	void IniciarCaida();
	void Restaurar();
	void PonerPiezas();
};
