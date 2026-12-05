#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFlechaGuia.generated.h"

class APlayerCameraManager;
class APawn;
class AQuibarNadoGameMode;
class AQuibarRedRescate;
class UStaticMeshComponent;

/**
 * Flecha guía del nivel 2: flota sobre Quíbar y apunta siempre hacia el pez atrapado en la red (AQuibarRedRescate), que de
 * lejos es muy chico y no se entiende qué hay que hacer. Malla lowpoly facetada (SM_FlechaGuia, SourceArt/gen_flecha_guia.py)
 * que late y se balancea. Nunca se oculta por distancia ni por zona: sólo desaparece cuando el pez ya quedó libre
 * (o al terminar/agotarse la partida). Su tamaño se compensa con la distancia de la cámara (agua 32 m, tierra 13 m).
 * La crea AQuibarNadoGameMode al empezar el nivel 2; no hace falta colocarla en el mapa.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFlechaGuia : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFlechaGuia();

	virtual void Tick(float DeltaTime) override;

	/** Altura (cm) sobre el centro de Quíbar donde flota el centro de la flecha (con la cámara a la distancia de referencia). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha")
	float AlturaSobreNadador = 540.f;

	/** Cuánto se adelanta hacia la cámara (la cámara está en -Y) para no quedar tapada por el cuerpo de Quíbar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha")
	float AdelantoHaciaCamara = 250.f;

	/** Escala de la flecha con la cámara a DistanciaCamaraReferencia (la malla mide 100 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha", meta = (ClampMin = "0.1"))
	float Escala = 4.2f;

	/** Distancia de cámara (cm) para la que están pensados Escala/Altura/Adelanto; con otra distancia todo se reescala. Nadando: 3200. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha", meta = (ClampMin = "100"))
	float DistanciaCamaraReferencia = 3200.f;

	/** Balanceo vertical (cm) y rapidez del latido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha")
	float Balanceo = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha")
	float VelocidadLatido = 4.f;

	/** Rapidez con que gira hacia el pez (suavizado). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Flecha", meta = (ClampMin = "1"))
	float VelocidadGiro = 10.f;

protected:
	virtual void BeginPlay() override;

private:
	bool DebeMostrarse() const;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Malla;

	UPROPERTY(Transient)
	TObjectPtr<AQuibarRedRescate> Red;

	TWeakObjectPtr<AQuibarNadoGameMode> GameModeCache;
	TWeakObjectPtr<APawn> NadadorCache;
	TWeakObjectPtr<APlayerCameraManager> CamaraCache;

	FRotator RotActual = FRotator::ZeroRotator;
	float Reloj = 0.f;
	float Visible = 0.f; // 0..1, aparece y desaparece suave
};
