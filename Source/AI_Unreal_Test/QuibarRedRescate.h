#pragma once

#include "CoreMinimal.h"
#include "QuibarCriatura.h"
#include "QuibarRedRescate.generated.h"

class UBoxComponent;
class UPointLightComponent;
class USceneComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimationAsset;
class UQuibarCortarRedWidget;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FQuibarPezLiberado);

/**
 * Meta del nivel 2: la red con el pez en peligro de extinción. Al llegar el jugador (contacto, o contacto + acción
 * si bRequiereAccion) la red se corta y cae, el pez se libera con un destello y nada río abajo.
 * Es una AQuibarCriatura (especie red_pesca_biobio), así que conserva la animación original del pez atrapado.
 * Dispara OnPezLiberado para que el nivel muestre su pantalla de fin.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarRedRescate : public AQuibarCriatura
{
	GENERATED_BODY()

public:
	AQuibarRedRescate();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Corta la red y libera al pez (no hace nada si ya está liberado). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Rescate")
	void Cortar();

	UFUNCTION(BlueprintPure, Category = "Quibar|Rescate")
	bool EstaLiberado() const { return bLiberado; }

	/** Final del nivel: el pez deja a Quíbar, salta y se aleja nadando río adelante hasta perderse de vista. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Rescate")
	void SoltarPez();

	/** Se dispara una vez, en cuanto se corta la red. */
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Rescate")
	FQuibarPezLiberado OnPezLiberado;

	/** Falso: basta tocar la red. Verdadero: hay que tocarla y pulsar una tecla de acción. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate")
	bool bRequiereAccion = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate")
	TArray<FKey> TeclasAccion;

	/** Verdadero: el pez liberado se queda con el nadador y lo sigue a su lado (lo lleva a salvo). Falso: huye río abajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate")
	bool bSeguirAlNadador = true;

	/** Dónde va el pez respecto al nadador (cm): X hacia atrás de donde mira, Y hacia la cámara, Z arriba. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate")
	FVector OffsetSeguimiento = FVector(260.f, 150.f, 130.f);

	/** Rapidez con que alcanza su sitio junto al nadador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate", meta = (ClampMin = "0.5"))
	float VelocidadSeguimiento = 3.5f;

	/** Distancia (cm de mundo) que nada el pez río abajo (-X) antes de perderse de vista. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate", meta = (ClampMin = "0"))
	float DistanciaHuida = 7000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate", meta = (ClampMin = "10"))
	float VelocidadHuida = 900.f;

	// --- Luces de la meta (llaman la atención) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Luz")
	float IntensidadFrente = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Luz")
	float IntensidadCielo = 60.f;

	// --- Minijuego para cortar la red ---
	/** Verdadero: al tocar la red hay que pulsar rápido para cortarla (no se corta al instante). Falso: comportamiento anterior. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Minijuego")
	bool bMinijuego = true;

	/** Falso: tras cortar la red Quíbar no celebra y puede seguir nadando en cuanto termina de cortar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Minijuego")
	bool bCelebrarAlLiberar = false;

	/** Pulsaciones seguidas necesarias para cortar la red. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Minijuego", meta = (ClampMin = "1"))
	int32 PulsacionesParaCortar = 12;

	/** Cuánto baja la barra por segundo si dejas de pulsar (fracción de la barra). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Minijuego", meta = (ClampMin = "0"))
	float DecaimientoProgreso = 0.25f;

	/** Cuánto tiembla la red al pulsar (cm de mundo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Minijuego", meta = (ClampMin = "0"))
	float SacudidaRed = 25.f;

	UFUNCTION(BlueprintPure, Category = "Quibar|Rescate")
	bool EstaCortando() const { return bCortando; }

	/** Empieza el minijuego (lo llama el contacto con la red). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Rescate")
	void IniciarMinijuego();

	// --- Llamar la atención sin agrandar el pez ---
	/** El pez forcejea en la red (ráfagas de sacudidas), para que se note que pide ayuda. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Atencion")
	bool bForcejear = true;

	/** Giro máximo (grados) de una sacudida fuerte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Atencion", meta = (ClampMin = "0", ClampMax = "45"))
	float AmplitudForcejeo = 16.f;

	/** Segundos entre ráfagas de forcejeo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Atencion", meta = (ClampMin = "0.5"))
	float PeriodoForcejeo = 2.2f;

	/** Color de las luces al pulso de alerta (se mezcla con el ámbar en cada latido). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Atencion")
	FLinearColor ColorAlerta = FLinearColor(1.f, 0.25f, 0.1f);

	// --- Pez atrapado (malla esqueletica nueva; reemplaza las piezas rigidas del pez antiguo) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Pez")
	TObjectPtr<USkeletalMesh> MallaPez;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Pez")
	TObjectPtr<UAnimationAsset> AnimacionPez;

	/** Escala del pez respecto a la red (la red ya lleva la escala del actor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Pez", meta = (ClampMin = "0.1"))
	float EscalaPez = 1.8f;

	/** Giro (yaw) de la malla para que la nariz mire a +X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|Pez")
	float YawMallaPez = -90.f;

	// --- PRUEBA (TEMPORAL: borrar antes de entregar) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|PRUEBA")
	bool bTeclaPrueba = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Rescate|PRUEBA")
	FKey TeclaPrueba = EKeys::K;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> LuzFrente;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> LuzCielo;

	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
		int32 Indice, bool bBarrido, const FHitResult& Hit);

	UFUNCTION()
	void AlSalir(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice);

private:
	void PosicionarLuces();
	void AplicarLiberacion(float Dt);
	void CrearNodoPez();
	void AplicarForcejeo(float Ahora);
	void ActualizarMinijuego(float Dt, APlayerController* PC);
	void QuitarBarra();

	UPROPERTY(Transient)
	TObjectPtr<UQuibarCortarRedWidget> Barra;

	bool bCortando = false;
	float Progreso = 0.f;
	float Sacudida = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Libre;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> PezPrevista;

	bool bLiberado = false;
	bool bSoltado = false;
	float TSoltado = 0.f;
	FVector PosSoltado = FVector::ZeroVector;
	int32 DirSoltado = 1;
	FVector DestinoSoltado = FVector::ZeroVector; // junto a la familia (bailan juntos); el pez ya no huye
	bool bPawnDentro = false;
	float TLiberado = 0.f;
};
