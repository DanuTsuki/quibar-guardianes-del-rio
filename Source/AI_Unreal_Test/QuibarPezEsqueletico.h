#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPezEsqueletico.generated.h"

class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimationAsset;

/**
 * Pez (o criatura) del nivel 2 con malla esqueletica y animacion propia (GLB de /Game/Nivel2_Biobio/Peces/).
 * Reproduce `Animacion` en bucle y, si `VelocidadNado` > 0, patrulla de ida y vuelta hacia +X local del actor.
 * Opciones: subir/bajar, caminar por el fondo, picar al nadador, bailar (familia del pez rescatado) y cartel con el nombre.
 * Sin colision. Reemplaza a las AQuibarCriatura de piezas rigidas para los peces (01-12-2026).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPezEsqueletico : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPezEsqueletico();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Pez")
	TObjectPtr<USkeletalMeshComponent> Malla;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez")
	TObjectPtr<USkeletalMesh> MallaEsqueletica;

	/** Clip que se repite (normalmente el "Swim"/"Walk"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez")
	TObjectPtr<UAnimationAsset> Animacion;

	/** Giro (grados de yaw) que se suma a la malla para que la nariz mire a +X del actor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez")
	float YawMalla = -90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez", meta = (ClampMin = "0", ClampMax = "5"))
	float VelocidadAnimacion = 1.f;

	/** Cada pez empieza en un punto distinto del ciclo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez")
	bool bFaseAleatoria = true;

	/** cm/s hacia delante (+X local). 0 = nada en el sitio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Patrulla", meta = (ClampMin = "0"))
	float VelocidadNado = 0.f;

	/** Distancia de ida (cm) antes de dar la vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Patrulla", meta = (ClampMin = "0"))
	float Recorrido = 2000.f;

	/** Grados/s al dar la vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Patrulla", meta = (ClampMin = "10"))
	float VelocidadGiro = 90.f;

	// --- Subir y bajar ---
	/** Sube y baja alrededor de su altura inicial (cm hacia cada lado). 0 = no. Se combina con la patrulla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Vertical", meta = (ClampMin = "0"))
	float AmplitudVertical = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Vertical", meta = (ClampMin = "1"))
	float PeriodoVertical = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Vertical", meta = (ClampMin = "0", ClampMax = "1"))
	float FaseVertical = 0.f;

	/** Camina por el fondo en vez de nadar: se apoya en el suelo (rastreo hacia abajo) con la base de la malla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Suelo")
	bool bCaminarSuelo = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Suelo")
	float AlturaSobreSuelo = 0.f;

	/** Si no esta vacia, el rastreo solo cuenta estos actores (el resto se atraviesa). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Suelo")
	TArray<TObjectPtr<AActor>> ActoresSuelo;

	/** Al tocar al nadador le quita un corazon (AQuibarNadador::Picar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Pica")
	bool bPicaAlTocar = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Pica", meta = (ClampMin = "0"))
	float MargenPica = 40.f;

	// --- Baile ---
	/** Empieza a bailar: brinca, da volteretas, se sacude y mueve el cuerpo al triple de rapido. No se detiene. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Pez")
	void Bailar();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Baile", meta = (ClampMin = "0"))
	float AlturaBaile = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Baile", meta = (ClampMin = "0.2", ClampMax = "4"))
	float VelocidadBaile = 1.f;

	// --- Nombre (valor educativo) ---
	/** Texto del cartel sobre el pez. Vacio = sin cartel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Nombre")
	FText NombreVisible;

	/** Cartel en rojo (enemigos). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Nombre")
	bool bEnemigo = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Nombre")
	float AlturaNombre = 50.f;

	/** El cartel solo se ve si el nadador esta a menos de esta distancia (cm, plano de la pantalla). 0 = siempre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Pez|Nombre", meta = (ClampMin = "0"))
	float DistanciaNombre = 2600.f;

	/** Para AQuibarEtiquetasWidget: texto, color, punto del mundo sobre el pez y distancia al nadador. false = sin cartel. */
	bool ObtenerCartel(FText& Texto, FColor& Color, FVector& Pos, float& Distancia) const;

private:
	void AplicarMalla();
	void ComprobarPica();
	void SeguirSuelo(float Dt);
	void AplicarBaile(float Dt);

	FVector Inicio = FVector::ZeroVector;
	float Avance = 0.f;
	float GiroHecho = 0.f;
	bool bGirando = false;

	float DistanciaPies = 0.f;
	bool bPiesMedidos = false;
	float TimerSuelo = 0.f;
	float ZObjetivoSuelo = 0.f;
	bool bTieneSuelo = false;

	float ZNombre = 0.f;

	bool bBailando = false;
	float TBaile = 0.f;
	FVector PosBaile = FVector::ZeroVector;
	FVector EscalaBaile = FVector::OneVector;
	float YawBaile = 0.f;
};
