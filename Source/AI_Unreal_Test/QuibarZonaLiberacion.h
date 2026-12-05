#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarZonaLiberacion.generated.h"

class AQuibarNadador;
class AQuibarRedRescate;
class UBoxComponent;
class UPointLightComponent;
class UPrimitiveComponent;

/**
 * Final del nivel 2: el punto del río, lejos de la represa, donde Quíbar suelta al pez que rescató.
 * Al llegar con el pez (la red ya cortada) el pez se libera y se aleja nadando, Quíbar celebra, el reloj se detiene
 * y sale la pantalla de cierre. No es una "meta": no hay línea ni cartel, solo un brillo suave del agua que invita a llegar.
 * Lleva la etiqueta "MetaNivel" para que la barra de progreso del HUD mida el camino hasta aquí.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarZonaLiberacion : public AActor
{
	GENERATED_BODY()

public:
	AQuibarZonaLiberacion();

	/** Red cuyo pez se lleva. Si se deja vacío se usa la primera AQuibarRedRescate del nivel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion")
	TObjectPtr<AQuibarRedRescate> Red;

	/** Las criaturas del nivel con esta etiqueta (la familia del pez) se ponen a bailar al soltar al pez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion")
	FName EtiquetaFamilia = TEXT("FamiliaPez");

	/** Semitamaño de la zona (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion")
	FVector Extension = FVector(350.f, 600.f, 600.f);

	/** Segundos entre soltar al pez y mostrar la pantalla de cierre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion", meta = (ClampMin = "0"))
	float RetardoPanel = 3.5f;

	/** Brillo suave del agua que marca el sitio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion")
	FLinearColor ColorBrillo = FLinearColor(0.35f, 0.9f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Liberacion")
	float IntensidadBrillo = 40.f;

	UFUNCTION(BlueprintPure, Category = "Quibar|Liberacion")
	bool EstaCompleta() const { return bCompleta; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

private:
	UFUNCTION()
	void AlEntrarZona(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void AlSalirZona(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	void IntentarCompletar(AQuibarNadador* Nadador);
	void MostrarPanel();

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	FTimerHandle TemporizadorPanel;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPointLightComponent> Brillo;

	TWeakObjectPtr<AQuibarNadador> NadadorEnZona;

	bool bCompleta = false;
};
