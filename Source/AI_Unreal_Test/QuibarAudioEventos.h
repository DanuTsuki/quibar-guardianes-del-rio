#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuibarAudioTipos.h"
#include "QuibarAudioEventos.generated.h"

class UQuibarAudioSubsystem;

/** Lo que suena por defecto en cada nivel (ver ConfigDeNivel en el .cpp). */
struct FQuibarAudioNivel
{
	EQuibarMusica Base = EQuibarMusica::Menu;
	EQuibarMusica Urgente = EQuibarMusica::Ninguna;
	EQuibarAmbiente Ambiente = EQuibarAmbiente::Ninguno;
	EQuibarSonido AlSumarElementos = EQuibarSonido::Ninguno;	// GI.Elementos sube
	EQuibarSonido AlSumarBasura = EQuibarSonido::Ninguno;		// GI.Basura sube
};

/**
 * Conecta el juego con UQuibarAudioSubsystem sin tocar los Blueprints (uno por mundo de juego).
 * - Al empezar cada mapa elige música y ambiente (lvl1 marcha + río, lvl2 acuática + agua, lvl3 bosque + noche, otros: menú).
 * - En los tres niveles observa el estado común de BP_QuibarGameInstance (Elementos, Basura, Vidas, TiempoRestante,
 *   Agotado, Meta): recolectables, vidas, música urgente (≤15 s), tic-tac (≤10 s) y cansado.
 * - Observa al personaje del jugador: salto, aterrizaje, pasos (en el suelo), brazadas (nadando) y BP_QuibarRunner.Tropezando.
 * Lo propio de cada nivel (caídas, anzuelo, red, tubos, plataformas, tronco, nido, meta) lo dispara su clase C++.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarAudioEventos : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** 1, 2 o 3 según el mapa (lvlN); 0 en el selector u otros mapas. */
	static int32 NivelDeMapa(const UWorld* Mundo);
	static FQuibarAudioNivel ConfigDeNivel(int32 Nivel);

	/** Segundos restantes en que la música pasa a la versión urgente. */
	static constexpr float SegundosUrgencia = 15.f;
	/** Segundos restantes en que empieza el tic-tac. */
	static constexpr float SegundosTicTac = 10.f;

private:
	void ObservarPartida(UQuibarAudioSubsystem& Audio, const UObject* GI);
	void ObservarJugador(UQuibarAudioSubsystem& Audio, float Dt);

	int32 Nivel = 0;
	FQuibarAudioNivel Config;
	bool bPrimeraLectura = true;

	// Último estado leído del Game Instance
	int32 Elementos = 0;
	int32 Latas = 0;
	int32 Vidas = 0;
	bool bAgotado = false;
	bool bMeta = false;
	int32 SegundoTicTac = -1;

	// Jugador
	bool bTropezando = false;
	double UltimoTropiezo = -1000.0;
	bool bEnAire = false;
	float TiempoEnAire = 0.f;
	float DistanciaPaso = 0.f;
	float TiempoBrazada = 0.f;
};
