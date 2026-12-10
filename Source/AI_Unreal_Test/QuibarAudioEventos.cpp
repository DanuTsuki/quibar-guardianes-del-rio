#include "QuibarAudioEventos.h"

#include "QuibarAudioSubsystem.h"
#include "QuibarGIAcceso.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Distancia recorrida en el suelo entre dos pasos (cm). */
	constexpr float DistanciaEntrePasos = 230.f;
	/** Velocidad mínima en el suelo para que suenen pasos (cm/s). */
	constexpr float VelocidadPasos = 150.f;
	/** Velocidad vertical mínima al despegar para contar como salto (cm/s). */
	constexpr float VelocidadSalto = 250.f;
	/** Tiempo mínimo en el aire para que suene el aterrizaje (s). */
	constexpr float AireAterrizaje = 0.25f;
	/** Nadando (nivel 2): velocidad mínima y segundos entre brazadas. */
	constexpr float VelocidadBrazada = 120.f;
	constexpr float IntervaloBrazada = 0.75f;
}

bool UQuibarAudioEventos::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Mundo = Cast<UWorld>(Outer);
	return Mundo && (Mundo->WorldType == EWorldType::Game || Mundo->WorldType == EWorldType::PIE);
}

TStatId UQuibarAudioEventos::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UQuibarAudioEventos, STATGROUP_Tickables);
}

int32 UQuibarAudioEventos::NivelDeMapa(const UWorld* Mundo)
{
	const FString Mapa = Mundo ? UGameplayStatics::GetCurrentLevelName(Mundo, true) : FString();
	for (int32 N = 1; N <= 3; ++N)
	{
		if (Mapa.Equals(FString::Printf(TEXT("lvl%d"), N), ESearchCase::IgnoreCase))
		{
			return N;
		}
	}
	return 0;
}

FQuibarAudioNivel UQuibarAudioEventos::ConfigDeNivel(int32 Nivel)
{
	FQuibarAudioNivel C;
	switch (Nivel)
	{
	case 1:
		C.Base = EQuibarMusica::Nivel1; C.Urgente = EQuibarMusica::Nivel1Urgente; C.Ambiente = EQuibarAmbiente::Rio;
		C.AlSumarElementos = EQuibarSonido::Pina; C.AlSumarBasura = EQuibarSonido::Basura;
		break;
	case 2:
		C.Base = EQuibarMusica::Nivel2; C.Urgente = EQuibarMusica::Nivel2Urgente; C.Ambiente = EQuibarAmbiente::Agua;
		C.AlSumarElementos = EQuibarSonido::Pina; C.AlSumarBasura = EQuibarSonido::Burbujas;
		break;
	case 3:
		C.Base = EQuibarMusica::Nivel3; C.Urgente = EQuibarMusica::Nivel3Urgente; C.Ambiente = EQuibarAmbiente::BosqueNoche;
		C.AlSumarElementos = EQuibarSonido::Ramita; C.AlSumarBasura = EQuibarSonido::Basura;
		break;
	default:
		break;	// selector y otros mapas: música de menú, sin ambiente
	}
	return C;
}

void UQuibarAudioEventos::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Nivel = NivelDeMapa(&InWorld);
	Config = ConfigDeNivel(Nivel);
	bPrimeraLectura = true;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(&InWorld))
	{
		Audio->CambiarMusica(Config.Base);
		Audio->CambiarAmbiente(Config.Ambiente);
	}
}

void UQuibarAudioEventos::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Nivel == 0)
	{
		return;
	}
	UWorld* Mundo = GetWorld();
	UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(Mundo);
	const UGameInstance* GI = Mundo ? Mundo->GetGameInstance() : nullptr;
	if (!Audio || !GI)
	{
		return;
	}
	ObservarPartida(*Audio, GI);
	ObservarJugador(*Audio, DeltaTime);
}

void UQuibarAudioEventos::ObservarPartida(UQuibarAudioSubsystem& Audio, const UObject* GI)
{
	const int32 NuevosElementos = QuibarGI::LeerInt(GI, TEXT("Elementos"));
	const int32 NuevasLatas = QuibarGI::LeerInt(GI, TEXT("Basura"));
	const int32 NuevasVidas = QuibarGI::LeerInt(GI, TEXT("Vidas"));
	const bool bNuevoAgotado = QuibarGI::LeerBool(GI, TEXT("Agotado"));
	const bool bNuevaMeta = QuibarGI::LeerBool(GI, TEXT("Meta"));
	const float Restante = QuibarGI::LeerFloat(GI, TEXT("TiempoRestante"));

	if (!bPrimeraLectura)
	{
		if (NuevosElementos > Elementos) { Audio.ReproducirSFX(Config.AlSumarElementos); }
		if (NuevosElementos < Elementos) { Audio.ReiniciarCombo(Config.AlSumarElementos); }
		if (NuevasLatas > Latas) { Audio.ReproducirSFX(Config.AlSumarBasura); }
		if (NuevasVidas > Vidas) { Audio.ReproducirSFX(EQuibarSonido::GanarVida); }
		// Si el daño ya sonó (tropiezo, caída, descarga, mordida…), la vida perdida no lo repite.
		if (NuevasVidas < Vidas && !Audio.CaidaReciente() && FPlatformTime::Seconds() - UltimoTropiezo > 1.5)
		{
			Audio.ReproducirSFX(EQuibarSonido::Tropiezo);
			Audio.ReiniciarCombo(Config.AlSumarElementos);
		}
		if (bNuevoAgotado && !bAgotado)
		{
			Audio.DetenerMusica(1.f);
			Audio.AcentoMusical(EQuibarSonido::JingleCansado);
		}
		if (!bNuevoAgotado && bAgotado)
		{
			Audio.CambiarMusica(Config.Base);
		}
	}

	// Música urgente y tic-tac de los últimos segundos (solo con la partida en curso y la pista base del nivel;
	// la sala del nivel 2 y la persecución del nivel 3 conservan su pista).
	const bool bEnCurso = !bNuevaMeta && !bNuevoAgotado && Restante > 0.f;
	const EQuibarMusica Actual = Audio.ObtenerMusicaActual();
	if (bEnCurso && Restante <= SegundosUrgencia && Actual == Config.Base && Config.Urgente != EQuibarMusica::Ninguna)
	{
		Audio.CambiarMusica(Config.Urgente);
	}
	else if ((!bEnCurso || Restante > SegundosUrgencia) && Actual == Config.Urgente && Actual != EQuibarMusica::Ninguna && !bNuevoAgotado)
	{
		Audio.CambiarMusica(Config.Base);
	}
	const int32 Segundo = FMath::CeilToInt(Restante);
	if (bEnCurso && Restante <= SegundosTicTac && Segundo != SegundoTicTac && !bPrimeraLectura)
	{
		Audio.ReproducirSFX(EQuibarSonido::TicTac);
	}
	SegundoTicTac = Segundo;

	Elementos = NuevosElementos;
	Latas = NuevasLatas;
	Vidas = NuevasVidas;
	bAgotado = bNuevoAgotado;
	bMeta = bNuevaMeta;
	bPrimeraLectura = false;
}

void UQuibarAudioEventos::ObservarJugador(UQuibarAudioSubsystem& Audio, float Dt)
{
	const ACharacter* Pj = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	const UCharacterMovementComponent* Mov = Pj ? Pj->GetCharacterMovement() : nullptr;
	if (!Mov)
	{
		return;
	}

	// Tropiezo del corredor del nivel 1 (BP_QuibarRunner.Tropezando); en el nivel 3 lo dispara AQuibarPersonajeLibre.
	const bool bTropieza = QuibarGI::LeerBool(Pj, TEXT("Tropezando"));
	if (bTropieza && !bTropezando && !Audio.CaidaReciente())
	{
		Audio.ReproducirSFX(EQuibarSonido::Tropiezo);
		Audio.ReiniciarCombo(Config.AlSumarElementos);
		UltimoTropiezo = FPlatformTime::Seconds();
	}
	bTropezando = bTropieza;

	const bool bAire = Mov->IsFalling();
	const FVector V = Mov->Velocity;
	if (bAire && !bEnAire && V.Z > VelocidadSalto && !bMeta)
	{
		Audio.ReproducirSFX(EQuibarSonido::Salto);
	}
	if (!bAire && bEnAire && TiempoEnAire >= AireAterrizaje && !Audio.CaidaReciente(0.5f))
	{
		Audio.ReproducirSFX(EQuibarSonido::Aterrizaje);
		DistanciaPaso = 0.f;
	}
	TiempoEnAire = bAire ? TiempoEnAire + Dt : 0.f;
	bEnAire = bAire;

	const float Rapidez = V.Size2D();
	if (bMeta)
	{
		return;
	}
	// Pasos solo caminando de verdad (el nadador en el agua va en modo vuelo).
	if (Mov->IsMovingOnGround() && Rapidez > VelocidadPasos)
	{
		DistanciaPaso += Rapidez * Dt;
		if (DistanciaPaso >= DistanciaEntrePasos)
		{
			DistanciaPaso = 0.f;
			Audio.ReproducirSFX(EQuibarSonido::Paso);
		}
	}
	// Brazadas nadando (nivel 2).
	if (Mov->MovementMode == MOVE_Flying && V.Size() > VelocidadBrazada)
	{
		TiempoBrazada += Dt;
		if (TiempoBrazada >= IntervaloBrazada)
		{
			TiempoBrazada = 0.f;
			Audio.ReproducirSFX(EQuibarSonido::Brazada);
		}
	}
	else
	{
		TiempoBrazada = IntervaloBrazada * 0.6f;	// la primera brazada llega pronto al empezar a nadar
	}
}
