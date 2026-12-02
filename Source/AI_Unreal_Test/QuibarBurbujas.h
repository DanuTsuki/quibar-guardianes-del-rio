#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarBurbujas.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;

/**
 * Burbujas del río del nivel 2: una sola malla instanciada (sin Niagara, un solo draw call).
 * Suben con balanceo suave, se desvanecen al nacer y al romper arriba y reaparecen abajo.
 * Las medidas son locales al actor (cm); el actor no debe rotarse.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarBurbujas : public AActor
{
	GENERATED_BODY()

public:
	AQuibarBurbujas();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

	/** Enciende o apaga las burbujas (oculta y deja de calcular). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Burbujas")
	void SetActivadas(bool bNuevas);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas")
	bool bActivadas = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "0", ClampMax = "1000"))
	int32 Cantidad = 250;

	/** Diámetro en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "1"))
	float TamanoMin = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "1"))
	float TamanoMax = 24.f;

	/** Velocidad de ascenso en cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "1"))
	float VelocidadMin = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "1"))
	float VelocidadMax = 180.f;

	/** Amplitud máxima del balanceo lateral (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas", meta = (ClampMin = "0"))
	float Balanceo = 35.f;

	// --- Zona (cm, locales) ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Zona", meta = (ClampMin = "100"))
	float Largo = 36000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Zona", meta = (ClampMin = "100"))
	float Ancho = 1300.f;

	/** Altura donde nacen (bajo el fondo, el terreno las tapa) y altura de la superficie donde rompen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Zona")
	float ZFondo = -8000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Zona")
	float ZSuperficie = 1190.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Zona")
	int32 Semilla = 7;

	// --- Aspecto ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Aspecto")
	FLinearColor ColorBurbuja = FLinearColor(0.52f, 0.81f, 0.93f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Aspecto", meta = (ClampMin = "0", ClampMax = "1"))
	float Opacidad = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Burbujas|Aspecto")
	TObjectPtr<UMaterialInterface> Material;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInstancedStaticMeshComponent> Instancias;

private:
	struct FBurbuja
	{
		float X0 = 0.f;
		float Y0 = 0.f;
		float Tamano = 10.f;
		float Velocidad = 100.f;
		float Fase = 0.f;		// progreso del ciclo 0..1
		float Balanceo = 20.f;
		float Desfase = 0.f;	// desfase del balanceo (rad)
	};

	void Reconstruir();
	void Actualizar(float Tiempo);

	TArray<FBurbuja> Datos;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Mid;
};
