#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarSombraSimple.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * Sombra circular bajo el personaje del jugador (14-12-2026). Reemplaza a las sombras dinámicas en el perfil
 * Bajo (r.ShadowQuality 0), para que se siga viendo dónde cae Quíbar al saltar. Se encoge y aclara con la altura.
 * Solo aparece si el nivel tiene un sol que proyecta sombras (niveles 1 y 3; el 2 no usa sombras).
 * La crea UQuibarAmbienteSubsystem; material /Game/Quibar/Materiales/M_SombraSimple (parámetro "Opacidad").
 */
UCLASS(NotPlaceable)
class AI_UNREAL_TEST_API AQuibarSombraSimple : public AActor
{
	GENERATED_BODY()

public:
	AQuibarSombraSimple();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Diámetro de la sombra con el personaje en el suelo (cm). */
	UPROPERTY(EditAnywhere, Category = "Quibar|Sombra")
	float Diametro = 190.f;

	/** Intensidad en el suelo (material Modulate: >1 oscurece más el centro). */
	UPROPERTY(EditAnywhere, Category = "Quibar|Sombra")
	float OpacidadMax = 1.3f;

	/** Altura sobre el suelo (cm) a la que la sombra llega a su tamaño y opacidad mínimos. */
	UPROPERTY(EditAnywhere, Category = "Quibar|Sombra")
	float AlturaMax = 600.f;

	/** Distancia máxima hacia abajo que se busca el suelo (cm). */
	UPROPERTY(EditAnywhere, Category = "Quibar|Sombra")
	float DistanciaBusqueda = 2000.f;

private:
	bool DebeMostrarse();

	UPROPERTY(VisibleAnywhere, Category = "Quibar|Sombra")
	TObjectPtr<UStaticMeshComponent> Plano;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	bool bNivelConSombras = false;
	float TiempoRevision = 0.f;
};
