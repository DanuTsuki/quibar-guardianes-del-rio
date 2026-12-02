#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarLucesPeligro.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;

/**
 * Hilera de luces naranjas parpadeantes (como las balizas de "zona peligrosa") para ambientar un tramo del nivel,
 * p. ej. la sala seca con electricidad. Se reparten a lo largo del eje X del actor y parpadean en cadena.
 * Sin sombras y con pocas luces: el kiosco lleva una GPU integrada.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarLucesPeligro : public AActor
{
	GENERATED_BODY()

public:
	AQuibarLucesPeligro();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

	/** Cuántas luces (repartidas a lo largo de Largo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "1", ClampMax = "16"))
	int32 Cantidad = 8;

	/** Largo (cm) que cubren, centrado en el actor, a lo largo de X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0"))
	float Largo = 7600.f;

	/** Desplazamiento (cm) de las luces respecto al actor en Y (negativo = hacia la cámara, para que alumbren el escenario). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	float DesplazamientoY = -500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	FLinearColor Color = FLinearColor(1.f, 0.42f, 0.04f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0"))
	float Intensidad = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "100"))
	float Radio = 2000.f;

	/** Segundos de un parpadeo completo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0.2"))
	float PeriodoParpadeo = 1.2f;

	/**
	 * Resplandor visible de cada baliza (un disco aditivo naranja que mira a la cámara). Es lo que se nota de verdad:
	 * una luz naranja casi no se ve sobre las paredes azules de la sala (el azul no refleja el rojo).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces")
	bool bResplandor = true;

	/** Diámetro del resplandor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "50"))
	float TamanoResplandor = 900.f;

	/** Brillo del resplandor (multiplica el color; 6 = franco sobre fondo oscuro). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0"))
	float BrilloResplandor = 7.f;

	/** Desfase inicial de toda la hilera (en ciclos, 0..1): 0,5 en la hilera de arriba hace que alterne con la de abajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0", ClampMax = "1"))
	float FaseInicial = 0.f;

	/** Desfase entre luces vecinas (0 = todas a la vez; 0,25 = parpadeo en cadena que recorre la sala). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luces", meta = (ClampMin = "0", ClampMax = "1"))
	float DesfaseCadena = 0.f;

private:
	void CrearLuces();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Luces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Resplandores;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MidResplandores;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MaterialResplandor;

	UPROPERTY()
	TObjectPtr<UStaticMesh> MallaPlano;
};
