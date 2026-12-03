#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarLucesEmisivas.generated.h"

class AStaticMeshActor;
class UMaterialParameterCollection;
class UPointLightComponent;

/**
 * Luces reales para las piezas brillantes de una malla combinada (nivel 3: faroles en `SM_N5_faroles`, enjambres en
 * `SM_N5_luciernagas`). El emisivo del material solo brilla, no ilumina: este actor agrupa los vértices de la malla del actor
 * `Fuente` en montoncitos de `TamanoGrupo` cm y pone una luz puntual (sin sombras, barata en Forward) en el centro de cada uno.
 * Las posiciones se calculan en el editor (botón "Calcular puntos" o al colocarlo) y se guardan en `Puntos`.
 * Con `Coleccion` se apagan al amanecer siguiendo el parámetro `LuzNoche` del ciclo (AQuibarCicloAmanecer).
 * `Parpadeo` > 0 hace que cada luz respire a su propio ritmo (luciérnagas).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarLucesEmisivas : public AActor
{
	GENERATED_BODY()

public:
	AQuibarLucesEmisivas();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	/** Actor con la malla cuyas piezas brillantes reciben luz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	TObjectPtr<AStaticMeshActor> Fuente;

	/** Vértices a menos de esta distancia (cm) se juntan en una sola luz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "20"))
	float TamanoGrupo = 300.f;

	/** Tope de luces (rendimiento del all-in-one); si hay más grupos se reparten a lo largo de la lista. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0", ClampMax = "128"))
	int32 MaxLuces = 48;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	FLinearColor Color = FLinearColor(1.f, 0.62f, 0.28f);

	/**
	 * Intensidad de cada luz de noche. Con `bCaidaSuave` (por defecto) es la iluminación del centro del charco de luz, en la misma
	 * escala que la luna (~1,3): no hay punto quemado junto al farol y llega igual de lejos. Sin caída suave, candelas.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0"))
	float Intensidad = 5.f;

	/**
	 * Caída suave (sin cuadrado inverso): la luz física se quema cerca de la fuente (a 3 m daba ~25 veces la luz de la luna) y
	 * se apaga rápido; con la caída suave el charco es parejo hasta `Radio` y se puede bajar el brillo sin perder alcance.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	bool bCaidaSuave = true;

	/** Exponente de la caída suave (2 = borde suave; más alto = se concentra en el centro). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0.5", ClampMax = "16"))
	float ExponenteCaida = 2.f;

	/** Brillo especular (0..1): bajo = sin reflejos encandilantes en tablas y rocas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0", ClampMax = "1"))
	float Especular = 0.25f;

	/** Alcance (cm) de cada luz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "50"))
	float Radio = 1200.f;

	/** Se suma a la altura del centro de cada grupo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	float AlturaExtra = 0.f;

	/** 0 = luz fija; 1 = cada luz respira entre apagada y llena (luciérnagas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0", ClampMax = "1"))
	float Parpadeo = 0.f;

	/** Ciclos de parpadeo por segundo (cada luz con su propio desfase). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0"))
	float VelocidadParpadeo = 0.6f;

	/** Colección del ciclo noche -> día: las luces se multiplican por su escalar `LuzNoche` (1 de noche, 0 de día). Vacía = siempre encendidas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	TObjectPtr<UMaterialParameterCollection> Coleccion;

	/** Centros de los grupos (mundo, cm). Se rellenan en el editor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Luces")
	TArray<FVector> Puntos;

	/** Recalcula `Puntos` a partir de la malla de `Fuente`. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Quibar|Luces")
	void CalcularPuntos();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> Luces;
	TArray<float> Desfases;
	float Reloj = 0.f;
	float UltimaNoche = -1.f;
	float UltimaIntensidad = -1.f;
};
