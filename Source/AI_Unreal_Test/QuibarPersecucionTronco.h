#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarPersecucionTronco.generated.h"

class UBoxComponent;
class UCameraComponent;
class UStaticMeshComponent;
class AQuibarPersonajeLibre;

/**
 * Persecución del tronco (nivel 3, estilo Crash Bandicoot / Indiana Jones), con mini cinemática:
 *  1. Al entrar el jugador en `ZonaInicio` la cámara gira por delante de Quíbar y mira hacia atrás; el tronco cae del aire
 *     `DistanciaOrigen` cm detrás (sobre el camino) y empieza a rodar tras él, siguiendo SIEMPRE la línea central del corredor
 *     (`AQuibarParedesCorredor`). El tronco rueda con su eje de lado a lado del camino: nunca queda "de lado" ni atravesado.
 *  2. El jugador corre (arriba = acercarse a la cámara). Si el tronco lo alcanza, lo aplasta: `Caer` (pierde una vida y reaparece).
 *  3. A `DistanciaCine` cm antes del primer hueco que queda por delante comienza la cinemática: se bloquean los controles,
 *     Quíbar corre solo hasta el borde y da un salto automático hasta `DestinoSalto` (la primera piedra) mientras una cámara lateral
 *     muestra cómo el tronco llega al borde y cae al agua. Después la cámara vuelve a la normal y se devuelve el control.
 * El actor se coloca en el centro de la zona de inicio (la zona se extiende en X/Y mundo con `ExtensionZona`).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPersecucionTronco : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPersecucionTronco();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaInicio;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> CamaraCine;

	/** Distancia (cm, por el camino) detrás del punto de la zona desde la que cae el tronco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "200"))
	float DistanciaOrigen = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float AlturaCaida = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float VelocidadInicial = 600.f;

	/** Bastante más rápido que el jugador (700): acorta distancia mientras corre y, si tropieza, casi lo alcanza. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float VelocidadMaxima = 880.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float Aceleracion = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float Gravedad = 2400.f;

	/** Cuánto (cm) bajo su punto de partida cae el tronco al despeñarse antes de desaparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "100"))
	float ProfundidadCaida = 2500.f;

	/** Segundos tras terminar (o aplastar al jugador) hasta poder activarse de nuevo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float TiempoReinicio = 6.f;

	/** Escala de la malla (SM_N4_tronco: 294 cm de diámetro, 698 de largo en Y). Con Y = 0,84 el largo (≈5,9 m) cubre el ancho del camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco")
	FVector EscalaMalla = FVector(1.f, 0.84f, 1.f);

	/** Mitad del ancho (X, Y) y alto de la zona de inicio en el mundo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco")
	FVector ExtensionZona = FVector(800.f, 60.f, 500.f);

	/** Cuántos cm antes del borde del hueco empieza la cinemática del salto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine", meta = (ClampMin = "300"))
	float DistanciaCine = 600.f;

	/** Duración (s) del salto automático. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine", meta = (ClampMin = "0.3"))
	float TiempoSalto = 0.6f;

	/** Punto (mundo) donde aterriza el salto: el centro del personaje sobre la primera piedra del hueco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine")
	FVector DestinoSalto = FVector::ZeroVector;

	/** Dónde reaparece el jugador si el tronco lo aplasta (mundo). Si es cero: 8 m antes de la zona de inicio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine")
	FVector DestinoAplastado = FVector::ZeroVector;

	/** Cámara de la cinemática: cm al costado (negativo = izquierda del avance) y altura sobre el borde del hueco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine")
	float DesfaseLateralCine = -1100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Cine")
	float AlturaCine = 450.f;

	/** Tras aplastar al jugador el tronco sigue rodando (pasa por encima) estos segundos y luego se encoge hasta desaparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0"))
	float TiempoArrollar = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tronco", meta = (ClampMin = "0.05"))
	float TiempoEncoger = 0.45f;

private:
	enum class EFase : uint8 { Espera, Cayendo, Persiguiendo, CineCorrer, CineSalto, Despenando, Arrollando, Terminado };
	EFase Fase = EFase::Espera;
	/** Segundos entre que el tronco empieza a despeñarse y su chapuzón en el agua. */
	float RetardoChapuzonTronco = 0.9f;
	bool bCineActiva = false;

	// Ruta (línea central del corredor)
	TArray<FVector> Ruta;
	TArray<float> Acum;	// distancia acumulada hasta cada punto
	void ConstruirRuta();
	void PuntoEn(float S, FVector& OutPos, FVector& OutTan) const;
	float ProyectarS(const FVector& P) const;

	float STrigger = 0.f, SOrigen = 0.f, SBorde = 0.f, SSalto = 0.f, SCine = 0.f;
	bool bHayHueco = false;

	// Estado del tronco
	float SLog = 0.f;
	float Velocidad = 0.f;
	float VelocidadCine = 0.f;
	float ZVertical = 0.f;
	float AlturaSobreSuelo = 0.f;
	FVector VelDespenar = FVector::ZeroVector;
	FVector PosDespenar = FVector::ZeroVector;
	float ZInicioDespenar = 0.f;
	float AnguloRodar = 0.f;
	float SignoRodar = 1.f;
	float Radio = 147.f;
	float Reloj = 0.f;
	float RelojCine = 0.f;
	bool bJugadorDentroAntes = false;
	bool bSaltado = false;

	AQuibarPersonajeLibre* Jugador() const;
	void Reiniciar();
	void PonerTronco(float S, float ZExtra);
	void TerminarCine(AQuibarPersonajeLibre* J);
	void Cancelar(AQuibarPersonajeLibre* J);
	/** Música de persecución y sonidos del tronco según el paso de una fase a otra. */
	void SonarCambioFase(EFase Antes);
	void ActualizarCamaraCine();
};
