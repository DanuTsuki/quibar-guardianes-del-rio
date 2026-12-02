#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarTroncoRodante.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FQuibarTroncoGolpea, AActor*, Jugador);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FQuibarTroncoEvento);

/**
 * Tronco gigante que cae y persigue al jugador (estilo Indiana Jones) hasta llegar a un hueco, por donde se despeña.
 *  1. Espera oculto en el lugar donde se coloca el actor (el suelo del sendero) hasta que el jugador entra en `ZonaActivacion`.
 *  2. Aparece `AlturaCaida` cm más arriba y cae al suelo.
 *  3. Rueda acelerando hacia el jugador (giro limitado a `TasaGiro` grados/s), siguiendo la altura del suelo con trazas hacia abajo.
 *  4. Si bajo su centro no hay suelo (hueco), sigue con su velocidad, cae y desaparece al pasar `ProfundidadCaida`.
 *  5. Tras `TiempoReinicio` queda listo para activarse otra vez.
 * Al alcanzar al jugador lo empuja (LaunchCharacter), aplica `Danio` por ApplyDamage y avisa con `AlGolpearJugador`.
 * Malla: SM_P_tronco_main_s (origen en el centro del tronco; el eje del tronco va por Y local, así que rueda hacia +X local).
 * La escala del actor puede ser distinta en Y (largo): con Y grande el tronco tapa todo el ancho del sendero; el golpe se calcula
 * contra el eje completo del tronco, no solo contra su centro.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarTroncoRodante : public AActor
{
	GENERATED_BODY()

public:
	AQuibarTroncoRodante();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Zona (cajón fijo en el mundo) que dispara el tronco al entrar el jugador. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaActivacion;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

	/** Altura (cm) desde la que cae al activarse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float AlturaCaida = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float VelocidadInicial = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float VelocidadMaxima = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float Aceleracion = 300.f;

	/** Grados por segundo con los que gira hacia el jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float TasaGiro = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float Gravedad = 2400.f;

	/** Profundidad (cm) bajo el suelo inicial a la que desaparece tras caer por un hueco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "100"))
	float ProfundidadCaida = 4000.f;

	/** Si el jugador se aleja más de esto (cm), el tronco se rinde y se reinicia. 0 = nunca. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float DistanciaMaxima = 9000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float TiempoReinicio = 5.f;

	/** Radio del tronco (cm); 0 = se calcula de la malla y la escala. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float Radio = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco|Golpe", meta = (ClampMin = "0"))
	float Danio = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco|Golpe", meta = (ClampMin = "0"))
	float EmpujeHorizontal = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco|Golpe", meta = (ClampMin = "0"))
	float EmpujeVertical = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco|Golpe", meta = (ClampMin = "0"))
	float EnfriamientoGolpe = 1.2f;

	UPROPERTY(BlueprintAssignable, Category = "Quibar|Tronco")
	FQuibarTroncoGolpea AlGolpearJugador;

	UPROPERTY(BlueprintAssignable, Category = "Quibar|Tronco")
	FQuibarTroncoEvento AlActivarse;

	UPROPERTY(BlueprintAssignable, Category = "Quibar|Tronco")
	FQuibarTroncoEvento AlCaerEnHueco;

private:
	enum class EFase : uint8 { Espera, Cayendo, Rodando, Despenando, Terminado };

	EFase Fase = EFase::Espera;
	FVector PuntoInicio = FVector::ZeroVector;
	FVector VelocidadVertical = FVector::ZeroVector;
	FVector VelocidadHorizontal = FVector::ZeroVector;
	float Rumbo = 0.f;			// yaw en grados
	float Velocidad = 0.f;
	float AnguloRodar = 0.f;
	float RadioEfectivo = 100.f;
	float MedioLargo = 0.f;			// mitad del largo del tronco a lo largo de su eje (Y local), con escala
	float SignoRodar = 1.f;
	float CooldownGolpe = 0.f;
	float RelojFase = 0.f;
	bool bJugadorDentroAntes = false;

	bool BuscarSuelo(const FVector& Centro, float& OutZ) const;
	void Activar();
	void Reiniciar();
	void Rodar(float Dt);
	void ComprobarGolpe(float Dt);
};
