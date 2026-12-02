#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarGuardianCaida.generated.h"

class ACharacter;

/**
 * Guardián de caídas del nivel 1 (`BP_QuibarRunner`, que sigue en Blueprint).
 *
 * Problemas que resuelve:
 *  1. Falsas caídas: el Blueprint comparaba la Z con la última posición "segura", que dejaba de actualizarse en cualquier
 *     pendiente (velocidad vertical != 0). Al bajar una cuesta (ir hacia atrás) la Z quedaba >100 cm bajo esa posición
 *     y se disparaba `Caer` sobre suelo firme. Aquí el "último suelo" se actualiza siempre que el personaje pisa suelo
 *     caminable, así solo cuenta como caída estar EN EL AIRE y muy por debajo de él.
 *  2. Bucle de caídas: se reaparecía en la misma posición vieja. Aquí se guarda un historial de puntos firmes (no en bordes)
 *     y cada caída repetida en `VentanaReincidencia` segundos retrocede más puntos; siempre se comprueba que haya suelo.
 *  3. La caída ahora cuesta vidas (`BP_QuibarGameInstance.QuitarVida`), así que un bucle termina en Game Over.
 *
 *  4. Aterrizar y caminar BAJO el mapa: el agua bajo el puente tiene colisión y queda a ~4 m del camino (menos que
 *     `UmbralCaida`). Si hay un `AQuibarParedesCorredor` en el nivel, su línea central es el camino: estar más de
 *     `UmbralBajoCamino` por debajo de él, o fuera de su ancho, es caída aunque se esté pisando suelo.
 *
 * Usa la animación y el temporizador del Blueprint (`Caer` -> `Reaparecer`); solo le escribe `PosSegura` justo antes.
 * Colocar UN actor en el nivel; busca al peón del jugador solo.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarGuardianCaida : public AActor
{
	GENERATED_BODY()

public:
	AQuibarGuardianCaida();

	virtual void Tick(float DeltaSeconds) override;

	/** Cuántos cm bajo el último suelo pisado (estando en el aire) cuenta como caída. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "100"))
	float UmbralCaida = 450.f;

	/** Cuántos cm bajo la altura del camino (pies) cuenta como caída, se esté en el aire o pisando algo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "50"))
	float UmbralBajoCamino = 140.f;

	/** Cuántos cm más allá del borde del camino cuenta como haberse salido del mapa. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	float MargenLateral = 150.f;

	/** Segundos mínimos en el aire antes de dar la caída (evita falsos positivos por escalones). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	float TiempoMinimoAire = 0.35f;

	/** Segundos tras reaparecer en los que no se evalúan caídas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	float InmunidadTrasReaparecer = 1.5f;

	/** Distancia horizontal (cm) entre puntos del historial de reaparición. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "50"))
	float PasoHistorial = 200.f;

	/** Máximo de puntos guardados. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "4"))
	int32 MaxHistorial = 80;

	/** Puntos del historial que se retrocede en la 1.ª caída (para no reaparecer al borde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	int32 RetrocesoBase = 2;

	/** Puntos extra que se retroceden por cada caída repetida en la ventana de reincidencia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "1"))
	int32 RetrocesoPorReincidencia = 4;

	/** Si cae otra vez dentro de estos segundos cuenta como reincidencia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "1"))
	float VentanaReincidencia = 25.f;

	/** Vidas que quita cada caída (0 = no quita). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0", ClampMax = "3"))
	int32 VidasPorCaida = 1;

	/** Segundos máximos esperando a que el Blueprint termine `Reaparecer`; luego se fuerza el teletransporte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "1"))
	float TiempoMaximoReaparicion = 4.f;

	/** Dibuja el historial y el último suelo (depuración). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida")
	bool bDepurar = false;

	/** Número de caídas dadas en esta partida (lectura para pruebas). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Caida")
	int32 CaidasTotales = 0;

protected:
	virtual void BeginPlay() override;

private:
	enum class EEstado : uint8 { Normal, Reapareciendo };

	/** Hay suelo bajo P (alcance cm) en un punto y en 4 puntos alrededor (descarta bordes y vacíos). */
	bool EsPuntoFirme(const FVector& P, float Alcance, float Radio) const;
	bool HaySueloBajo(const FVector& P, float Alcance) const;

	/** Línea central y semiancho del camino a partir del `AQuibarParedesCorredor` del nivel (si lo hay). */
	void CargarCamino();
	/** El personaje está bajo el camino o fuera de su ancho (false si no hay camino definido). */
	bool EstaFueraDelCamino(const ACharacter* Pj) const;

	void RegistrarSuelo(ACharacter* Pj);
	void DarCaida(ACharacter* Pj);
	/** Elige el punto de reaparición `Retroceso` puntos atrás en el historial (con suelo firme) y recorta el historial hasta él. */
	FVector ElegirPuntoReaparicion(ACharacter* Pj, int32 Retroceso);
	void TerminarReaparicion(ACharacter* Pj);

	TWeakObjectPtr<ACharacter> Personaje;
	TArray<FVector> Historial;
	TArray<FVector> Camino;
	float SemiAncho = 0.f;

	EEstado Estado = EEstado::Normal;
	float UltimoSueloZ = 0.f;
	bool bTengoSuelo = false;
	float TiempoEnAire = 0.f;
	float TiempoReloj = 0.f;
	float InicioReaparicion = 0.f;
	float FinInmunidad = 0.f;
	float UltimaCaida = -1000.f;
	int32 Reincidencias = 0;
	FVector PuntoReaparicion = FVector::ZeroVector;
};
