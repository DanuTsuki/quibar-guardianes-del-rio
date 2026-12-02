#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "QuibarAnimadorTierra.generated.h"

class UAnimSequence;
class UUserWidget;
class UCharacterMovementComponent;
class USkeletalMeshComponent;

/**
 * Elige el clip de Quíbar en tierra según el estado del corredor (BP_QuibarRunner), sin Animation Blueprint:
 * quieto = Idle_Land, corriendo = Run (velocidad de reproducción según la velocidad real), salto = Jump_Start y
 * Jump_Loop, aterrizaje = Jump_Land, tropiezo = Stumble (variable `Tropezando` del BP), caída a la zanja = Jump_Loop
 * (variable `VelCaida`). La meta llama a Lanzar() (Throw) y Celebrar() (Celebrate_Land).
 * Reimpone el modo de animación de un solo clip cada cuadro: el BP todavía llama a SetAnimInstanceClass(ABP_Unarmed),
 * que es del Manny y no sirve con Quíbar.
 */
UCLASS(ClassGroup = (Quibar), meta = (BlueprintSpawnableComponent))
class AI_UNREAL_TEST_API UQuibarAnimadorTierra : public UActorComponent
{
	GENERATED_BODY()

public:
	UQuibarAnimadorTierra();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Lanza algo (la meta lo llama por cada lata). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Animacion")
	void Lanzar();

	/** Celebra en bucle hasta que se llame a Liberar(). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Animacion")
	void Celebrar();

	UFUNCTION(BlueprintCallable, Category = "Quibar|Animacion")
	void Liberar();

	/** Por debajo de esta velocidad horizontal (cm/s) se considera quieto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion", meta = (ClampMin = "0"))
	float VelocidadMinCarrera = 60.f;

	/** Velocidad (cm/s) a la que Run se reproduce a su ritmo original. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion", meta = (ClampMin = "1"))
	float VelocidadReferencia = 550.f;

	/**
	 * El BP despega antes de que se detecte el salto, así que el "agacharse" de Jump_Start ya no tiene sentido:
	 * el clip arranca en esta fracción de su duración (0 = desde el principio) y va más rápido.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Salto", meta = (ClampMin = "0", ClampMax = "0.9"))
	float InicioSaltoFraccion = 0.45f;

	/** Velocidad de reproducción de Jump_Start (1 = original). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Salto", meta = (ClampMin = "0.5", ClampMax = "5"))
	float RitmoSaltoInicio = 2.5f;

	/** Si el personaje toca el suelo corriendo, salta directo a Run sin reproducir Jump_Land (que se queda atrás). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Salto")
	bool bOmitirAterrizajeCorriendo = true;

	/** Velocidad de reproducción de Jump_Land (1 = original), solo cuando aterriza quieto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Salto", meta = (ClampMin = "0.5", ClampMax = "5"))
	float RitmoAterrizaje = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimIdle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimCorrer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimSaltoInicio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimSaltoAire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimAterrizar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimTropiezo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimLanzar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimCelebrar;

	/** Caída final (sin vidas): se reproduce una vez y se queda congelada en el último cuadro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Clips")
	TObjectPtr<UAnimSequence> AnimDesplome;

	/** Panel que se muestra tras la caída final (WBP_QuibarCaida). Vacío = no se muestra nada. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Caida")
	TSubclassOf<UUserWidget> ClasePanelCaida;

	/** Panel que se muestra al agotarse el TIEMPO con vidas ("¡Quíbar se cansó!"). Vacío = no se muestra nada. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Caida")
	TSubclassOf<UUserWidget> ClasePanelCansado;

	/** Segundos entre que se acaba el tiempo y aparece el panel de cansancio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Caida", meta = (ClampMin = "0"))
	float RetardoPanelCansado = 1.2f;

	/** Segundos entre que Quíbar cae y aparece el panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Caida", meta = (ClampMin = "0"))
	float RetardoPanelCaida = 1.6f;

	/** Velocidad de la caída final (menor = más pesada y tosca). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Animacion|Caida", meta = (ClampMin = "0.1", ClampMax = "3"))
	float RitmoDesplome = 0.8f;

private:
	enum class EEstado : uint8 { Suelo, Despegue, Aire, Aterrizando, Tropiezo, Lanzando, Celebrando, Desplomado };

	void Reproducir(UAnimSequence* Clip, bool bBucle, float Ritmo = 1.f);
	void CambiarEstado(EEstado Nuevo, UAnimSequence* Clip, bool bBucle, float Ritmo = 1.f, float InicioFraccion = 0.f);
	void Aterrizar(float Rapidez);
	void MostrarPanelCaida();
	void MostrarPanelCansado();
	void MostrarPanelDe(TSubclassOf<UUserWidget> Clase);
	bool bPanelCansadoPedido = false;
	bool LeerBool(const FProperty* P, const UObject* Objeto = nullptr) const;
	int32 LeerEntero(const FProperty* P, const UObject* Objeto) const;
	float LeerFloat(const FProperty* P) const;

	TWeakObjectPtr<USkeletalMeshComponent> Malla;
	TWeakObjectPtr<UCharacterMovementComponent> Mov;
	const FProperty* PropTropezando = nullptr;
	const FProperty* PropVelCaida = nullptr;
	const FProperty* PropAgotado = nullptr; // BP_QuibarGameInstance
	const FProperty* PropVidas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ClipActual;

	FTimerHandle TimerPanelCaida;
	EEstado Estado = EEstado::Suelo;
	float TiempoEstado = 0.f;
	bool bEnAireAntes = false;
	bool bTropezandoAntes = false;
	bool bEnZanjaAntes = false;
};
