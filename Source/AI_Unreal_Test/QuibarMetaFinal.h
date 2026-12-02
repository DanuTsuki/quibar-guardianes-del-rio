#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarMetaFinal.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UQuibarFinNivelWidget;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Meta del nivel 1 (reemplaza la lógica de BP_TarroBasura, que sigue poniendo solo la malla del tarro).
 * Al entrar el corredor: lo detiene (BP_QuibarRunner.LlegarMeta), lanza al tarro cada lata recogida con un arco,
 * suma puntos en pantalla y al final muestra el resumen con "Ir al Nivel 2" / "Jugar de nuevo".
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarMetaFinal : public AActor
{
	GENERATED_BODY()

public:
	/** Centro de la zona que dispara la meta (mundo). La barra de progreso mide hasta aquí. */
	FVector UbicacionZona() const;

	AQuibarMetaFinal();

	virtual void Tick(float DeltaTime) override;

	// --- Puntos ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Puntos")
	int32 PuntosPorLata = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Puntos")
	int32 PuntosPorPina = 5;

	/** Tiempo de referencia (s) del bono de rapidez: el límite de la dificultad Normal. Igual para todas las dificultades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Puntos")
	float TiempoReferencia = 95.f;

	/** Puntos por cada segundo ganado sobre el tiempo de referencia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Puntos")
	int32 PuntosPorSegundoSobrante = 1;

	// --- Lanzamiento ---
	/** Punto de caída de las latas, relativo a este actor (la boca del tarro). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento")
	FVector OffsetBoca = FVector(0.f, 0.f, 170.f);

	/** Altura extra del arco (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento")
	float AlturaArco = 280.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento", meta = (ClampMin = "0.1"))
	float DuracionVuelo = 0.8f;

	/** Todo el lanzamiento dura como máximo esto (segundos); con pocas latas va más pausado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento", meta = (ClampMin = "0.5"))
	float DuracionMaxLanzamiento = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento")
	float EscalaLata = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento")
	TObjectPtr<UStaticMesh> MallaLata;

	/** Actor del tarro (BP_TarroBasura) que da un salto al recibir cada lata. Opcional. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Lanzamiento")
	TObjectPtr<AActor> TarroVisual;

	// --- PRUEBA (TEMPORAL: borrar antes de entregar) ---
	/** Pulsar esta tecla manda al corredor justo antes de la meta, para probar el final sin recorrer el nivel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|PRUEBA")
	bool bTeclaPrueba = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|PRUEBA")
	FKey TeclaPrueba = EKeys::C;

	/** Distancia antes de la meta (cm, hacia atrás en el camino). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|PRUEBA", meta = (ClampMin = "0"))
	float DistanciaPrueba = 1500.f;

	/** Si no hay piñas/latas recogidas, pone unas de prueba para ver un resumen con datos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|PRUEBA")
	bool bDatosDePrueba = true;

	// --- Pantalla ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Pantalla")
	TSubclassOf<UQuibarFinNivelWidget> ClaseWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Pantalla")
	FName NivelSiguiente = TEXT("lvl2");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Meta|Pantalla")
	FName NivelInicio = TEXT("lvl1");

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
		int32 Indice, bool bBarrido, const FHitResult& Hit);

private:
	struct FVuelo
	{
		TWeakObjectPtr<UStaticMeshComponent> Lata;
		FVector Inicio = FVector::ZeroVector;
		FVector Fin = FVector::ZeroVector;
		float Edad = 0.f;
		FRotator Giro = FRotator::ZeroRotator;
	};

	void Iniciar(APawn* Corredor);
	void Lanzar();
	void Aterrizar(const FVuelo& Vuelo);
	void MostrarResumen();
	void SaltarAlFinal();

	bool bIniciada = false;
	bool bResumenMostrado = false;
	TWeakObjectPtr<APawn> Corredor;
	TWeakObjectPtr<UQuibarFinNivelWidget> Widget;

	TArray<FVuelo> Vuelos;
	int32 Latas = 0;
	int32 PorLanzar = 0;
	int32 Aterrizadas = 0;
	float Reloj = 0.f;
	float Intervalo = 0.4f;
	float ProximoLanzamiento = 0.f;
	float EsperaFinal = 0.f;

	float Pulso = 0.f;
	FVector EscalaBaseTarro = FVector::OneVector;

	int32 Pinas = 0;
	float TiempoLimite = 0.f;
	float TiempoRestante = 0.f;
};
