#include "QuibarAudioSubsystem.h"

#include "QuibarSaveSeguro.h"
#include "QuibarBancoSonidos.h"
#include "QuibarAjustesAudioSave.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogQuibarAudio, Log, All);

namespace
{
	const TCHAR* RutaBanco = TEXT("/Game/Quibar/Audio/DA_BancoSonidos.DA_BancoSonidos");

	bool EsSonidoUI(EQuibarSonido S)
	{
		return (S >= EQuibarSonido::UI_Mover && S <= EQuibarSonido::Cuenta_Ya) || S == EQuibarSonido::UI_Borrar;
	}

	/** Busca un valor de enum por su nombre corto ("Pina", "Nivel1"…), sin distinguir mayúsculas. */
	template <typename TEnum>
	bool EnumPorNombre(const FString& Nombre, TEnum& Salida)
	{
		const UEnum* E = StaticEnum<TEnum>();
		for (int32 i = 0; i < E->NumEnums() - 1; ++i)
		{
			if (E->GetNameStringByIndex(i).Equals(Nombre, ESearchCase::IgnoreCase))
			{
				Salida = static_cast<TEnum>(E->GetValueByIndex(i));
				return true;
			}
		}
		UE_LOG(LogQuibarAudio, Warning, TEXT("'%s' no es un valor de %s"), *Nombre, *E->GetName());
		return false;
	}

	template <typename TEnum>
	FString NombreEnum(TEnum Valor)
	{
		return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Valor));
	}

	UQuibarAudioSubsystem* AudioDesdeMundo(UWorld* Mundo)
	{
		return Mundo ? UQuibarAudioSubsystem::Obtener(Mundo) : nullptr;
	}
}

// ---------------------------------------------------------------------------------------------------------------

const TCHAR* UQuibarAudioSubsystem::SlotAjustes = TEXT("Quibar_AjustesAudio");

void UQuibarAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Volúmenes que el personal dejó en este PC (sobreviven a cerrar el juego o apagar el equipo).
	{
		// Carga segura (QuibarSaveSeguro): un archivo dañado no debe impedir que el juego abra.
		if (const UQuibarAjustesAudioSave* Guardado = Cast<UQuibarAjustesAudioSave>(QuibarSaveSeguro::Cargar(SlotAjustes)))
		{
			Ajustes = Guardado->Ajustes;
			UE_LOG(LogQuibarAudio, Log, TEXT("Ajustes de sonido cargados: general %.0f%%, música %.0f%%, ambiente %.0f%%, efectos %.0f%%, interfaz %.0f%%"),
				Ajustes.General * 100.f, Ajustes.Musica * 100.f, Ajustes.Ambiente * 100.f, Ajustes.Efectos * 100.f, Ajustes.Interfaz * 100.f);
		}
	}
}

void UQuibarAudioSubsystem::FijarVolumen(EQuibarCanalAudio Canal, float Valor)
{
	Ajustes.Valor(Canal) = FMath::Clamp(Valor, 0.f, 1.f);
	AplicarVolumenesCanales();
}

void UQuibarAudioSubsystem::AplicarVolumenesCanales()
{
	// Mínimo audible-cero en vez de 0 exacto: un bucle con volumen 0 puede virtualizarse y no volver al subirlo.
	const float FMusica = FMath::Max(Factor(EQuibarCanalAudio::Musica), 0.0001f);
	const float FAmbiente = FMath::Max(Factor(EQuibarCanalAudio::Ambiente), 0.0001f);
	for (int32 i = 0; i < 2; ++i)
	{
		if (CanalesMusica[i]) { CanalesMusica[i]->SetVolumeMultiplier(VolumenBaseMusica[i] * FMusica); }
		if (CanalesAmbiente[i]) { CanalesAmbiente[i]->SetVolumeMultiplier(VolumenBaseAmbiente[i] * FAmbiente); }
	}
}

void UQuibarAudioSubsystem::GuardarAjustes()
{
	UQuibarAjustesAudioSave* Guardado = Cast<UQuibarAjustesAudioSave>(UGameplayStatics::CreateSaveGameObject(UQuibarAjustesAudioSave::StaticClass()));
	if (!Guardado)
	{
		return;
	}
	Guardado->Ajustes = Ajustes;
	const bool bOk = QuibarSaveSeguro::Guardar(Guardado, SlotAjustes);
	UE_LOG(LogQuibarAudio, Log, TEXT("Ajustes de sonido %s (general %.0f%%, música %.0f%%, ambiente %.0f%%, efectos %.0f%%, interfaz %.0f%%)"),
		bOk ? TEXT("guardados") : TEXT("NO se pudieron guardar"), Ajustes.General * 100.f, Ajustes.Musica * 100.f,
		Ajustes.Ambiente * 100.f, Ajustes.Efectos * 100.f, Ajustes.Interfaz * 100.f);
}

void UQuibarAudioSubsystem::RestablecerAjustes()
{
	Ajustes = FQuibarAjustesAudio();
	AplicarVolumenesCanales();
	GuardarAjustes();
}

void UQuibarAudioSubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().ClearTimer(TimerJingle);
	}
	for (TObjectPtr<UAudioComponent>& C : CanalesMusica) { if (C) { C->Stop(); } }
	for (TObjectPtr<UAudioComponent>& C : CanalesAmbiente) { if (C) { C->Stop(); } }
	Super::Deinitialize();
}

UQuibarAudioSubsystem* UQuibarAudioSubsystem::Obtener(const UObject* Contexto)
{
	const UWorld* Mundo = GEngine ? GEngine->GetWorldFromContextObject(Contexto, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = Mundo ? Mundo->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UQuibarAudioSubsystem>() : nullptr;
}

bool UQuibarAudioSubsystem::AsegurarBanco()
{
	if (Banco)
	{
		return true;
	}
	if (bBancoBuscado)
	{
		return false;
	}
	bBancoBuscado = true;
	Banco = LoadObject<UQuibarBancoSonidos>(nullptr, RutaBanco);
	if (!Banco)
	{
		UE_LOG(LogQuibarAudio, Warning, TEXT("No existe %s: el juego queda sin sonido."), RutaBanco);
		return false;
	}
	if (Banco->MezclaBase)
	{
		UGameplayStatics::SetBaseSoundMix(GetGameInstance(), Banco->MezclaBase);
	}
	return true;
}

// --- Efectos ---------------------------------------------------------------------------------------------------

float UQuibarAudioSubsystem::CalcularTono(EQuibarSonido Sonido, const FQuibarEntradaSonido& Entrada)
{
	if (!Entrada.bEscalonado)
	{
		return 1.f + FMath::FRandRange(-Entrada.VariacionTono, Entrada.VariacionTono);
	}
	// Combo: cada repetición antes de ReinicioCombo sube PasoSemitonos, hasta MaxPasos.
	FCombo& C = Combos.FindOrAdd(Sonido);
	const double Ahora = FPlatformTime::Seconds();
	C.Paso = (Ahora - C.Ultimo > Banco->ReinicioCombo) ? 0 : FMath::Min(C.Paso + 1, Banco->MaxPasos);
	C.Ultimo = Ahora;
	return FMath::Pow(2.f, C.Paso * Banco->PasoSemitonos / 12.f);
}

void UQuibarAudioSubsystem::ReproducirSFX(EQuibarSonido Sonido)
{
	if (Sonido == EQuibarSonido::Ninguno || !AsegurarBanco())
	{
		return;
	}
	const FQuibarEntradaSonido* Entrada = Banco->Sonidos.Find(Sonido);
	if (!Entrada || !Entrada->Sonido)
	{
		return;
	}
	USoundConcurrency* Concurrencia = Entrada->Concurrencia ? Entrada->Concurrencia.Get()
		: (Entrada->bRapido ? Banco->ConcurrenciaRapidos.Get() : nullptr);
	const float Tono = CalcularTono(Sonido, *Entrada);
	USoundBase* Toma = Entrada->Sonido;
	if (Entrada->Variantes.Num() > 0)
	{
		const int32 i = FMath::RandRange(0, Entrada->Variantes.Num());
		if (i > 0 && Entrada->Variantes[i - 1])
		{
			Toma = Entrada->Variantes[i - 1];
		}
	}

	const float Volumen = Entrada->Volumen * Factor(EsSonidoUI(Sonido) ? EQuibarCanalAudio::Interfaz : EQuibarCanalAudio::Efectos);
	if (Volumen <= 0.f)
	{
		return;
	}
	UAudioComponent* AC = UGameplayStatics::CreateSound2D(GetGameInstance(), Toma, Volumen, Tono,
		0.f, Concurrencia, false, true);
	if (!AC)
	{
		return;
	}
	const bool bUI = EsSonidoUI(Sonido);
	if (USoundClass* Clase = bUI ? Banco->ClaseUI.Get() : Banco->ClaseSFX.Get())
	{
		AC->SoundClassOverride = Clase;
	}
	AC->bIsUISound = bUI;
	AC->Play();
	UE_LOG(LogQuibarAudio, Verbose, TEXT("SFX %s tono %.3f"), *NombreEnum(Sonido), Tono);
}

void UQuibarAudioSubsystem::ReiniciarCombo(EQuibarSonido Sonido)
{
	Combos.Remove(Sonido);
}

void UQuibarAudioSubsystem::AnunciarCaida()
{
	AnunciarDanio(EQuibarSonido::Caida);
}

void UQuibarAudioSubsystem::AnunciarDanio(EQuibarSonido Sonido)
{
	UltimaCaida = FPlatformTime::Seconds();
	ReproducirSFX(Sonido);
}

int32 UQuibarAudioSubsystem::ObtenerPasoCombo(EQuibarSonido Sonido) const
{
	const FCombo* C = Combos.Find(Sonido);
	return C ? C->Paso : 0;
}

// --- Música y ambiente -----------------------------------------------------------------------------------------

void UQuibarAudioSubsystem::CruzarPistas(TObjectPtr<UAudioComponent> (&ParCanales)[2], int32& Activo,
	const FQuibarEntradaPista* Entrada, USoundClass* Clase, float Fundido, float (&VolumenBase)[2], float FactorUsuario)
{
	// Saliente: se apaga con fundido (FadeOut detiene el componente al terminar).
	if (UAudioComponent* Saliente = ParCanales[Activo]; Saliente && Saliente->IsPlaying())
	{
		Fundido > 0.f ? Saliente->FadeOut(Fundido, 0.f) : Saliente->Stop();
	}
	if (!Entrada || !Entrada->Sonido)
	{
		return;
	}
	// Entrante: el otro canal de la pareja, creado una sola vez y persistente entre niveles.
	Activo = 1 - Activo;
	TObjectPtr<UAudioComponent>& Canal = ParCanales[Activo];
	if (!Canal)
	{
		Canal = UGameplayStatics::CreateSound2D(GetGameInstance(), Entrada->Sonido, 1.f, 1.f, 0.f, nullptr, true, false);
		if (!Canal)
		{
			return;
		}
	}
	Canal->Stop();
	Canal->SetSound(Entrada->Sonido);
	Canal->SoundClassOverride = Clase;
	VolumenBase[Activo] = Entrada->Volumen;
	Canal->SetVolumeMultiplier(Entrada->Volumen * FMath::Max(FactorUsuario, 0.0001f));
	Fundido > 0.f ? Canal->FadeIn(Fundido, 1.f) : Canal->Play();
}

void UQuibarAudioSubsystem::CambiarMusica(EQuibarMusica Pista, float Fundido)
{
	if (!AsegurarBanco())
	{
		return;
	}
	const UAudioComponent* Actual = CanalesMusica[MusicaActiva];
	if (Pista == MusicaActual && (Pista == EQuibarMusica::Ninguna || (Actual && Actual->IsPlaying())))
	{
		return;
	}
	const float F = Fundido < 0.f ? Banco->FundidoMusica : Fundido;
	CruzarPistas(CanalesMusica, MusicaActiva, Banco->Musica.Find(Pista), Banco->ClaseMusica, F, VolumenBaseMusica, Factor(EQuibarCanalAudio::Musica));
	MusicaActual = Pista;
	bMusicaAtenuada = false;
	UE_LOG(LogQuibarAudio, Log, TEXT("Música -> %s (fundido %.2f s)"), *NombreEnum(Pista), F);
}

void UQuibarAudioSubsystem::DetenerMusica(float Fundido)
{
	CambiarMusica(EQuibarMusica::Ninguna, Fundido);
}

void UQuibarAudioSubsystem::CambiarAmbiente(EQuibarAmbiente Ambiente, float Fundido)
{
	if (!AsegurarBanco() || Ambiente == AmbienteActual)
	{
		return;
	}
	const float F = Fundido < 0.f ? Banco->FundidoAmbiente : Fundido;
	CruzarPistas(CanalesAmbiente, AmbienteActivo, Banco->Ambientes.Find(Ambiente), Banco->ClaseSFX, F, VolumenBaseAmbiente, Factor(EQuibarCanalAudio::Ambiente));
	AmbienteActual = Ambiente;
}

void UQuibarAudioSubsystem::AcentoMusical(EQuibarSonido Jingle)
{
	if (!AsegurarBanco())
	{
		return;
	}
	const FQuibarEntradaSonido* Entrada = Banco->Sonidos.Find(Jingle);
	if (!Entrada || !Entrada->Sonido)
	{
		return;
	}
	ReproducirSFX(Jingle);

	if (UAudioComponent* Musica = CanalesMusica[MusicaActiva]; Musica && Musica->IsPlaying())
	{
		Musica->AdjustVolume(0.25f, Banco->AtenuacionJingle);
		bMusicaAtenuada = true;
	}
	float Duracion = Entrada->Sonido->GetDuration();
	if (Duracion <= 0.f || Duracion >= INDEFINITELY_LOOPING_DURATION)
	{
		Duracion = 3.f;
	}
	GetGameInstance()->GetTimerManager().SetTimer(TimerJingle, this, &UQuibarAudioSubsystem::RestaurarMusica, Duracion, false);
}

void UQuibarAudioSubsystem::RestaurarMusica()
{
	if (!bMusicaAtenuada)
	{
		return;
	}
	bMusicaAtenuada = false;
	if (UAudioComponent* Musica = CanalesMusica[MusicaActiva]; Musica && Musica->IsPlaying())
	{
		Musica->AdjustVolume(0.6f, 1.f);
	}
}

FString UQuibarAudioSubsystem::DescribirEstado() const
{
	auto Canal = [](const UAudioComponent* C)
	{
		return C ? FString::Printf(TEXT("%s%s"), C->Sound ? *C->Sound->GetName() : TEXT("-"),
			C->IsPlaying() ? TEXT(" (sonando)") : TEXT(" (parado)")) : FString(TEXT("sin crear"));
	};
	return FString::Printf(TEXT("Banco: %s | Música %s [A: %s | B: %s] activo %d | Ambiente %s | Combo piña %d"),
		Banco ? *Banco->GetName() : TEXT("NO CARGADO"), *NombreEnum(MusicaActual), *Canal(CanalesMusica[0]),
		*Canal(CanalesMusica[1]), MusicaActiva, *NombreEnum(AmbienteActual), ObtenerPasoCombo(EQuibarSonido::Pina));
}

// --- Consola (pruebas en PIE / kiosco) -------------------------------------------------------------------------

static FAutoConsoleCommandWithWorldAndArgs GCmdQuibarSFX(TEXT("Quibar.Audio.SFX"),
	TEXT("Quibar.Audio.SFX <Nombre> [veces]: reproduce un efecto del banco (veces > 1 prueba el combo de tono)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Mundo)
	{
		UQuibarAudioSubsystem* A = AudioDesdeMundo(Mundo);
		EQuibarSonido S;
		if (!A || Args.Num() < 1 || !EnumPorNombre(Args[0], S)) { return; }
		const int32 Veces = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 20) : 1;
		for (int32 i = 0; i < Veces; ++i)
		{
			A->ReproducirSFX(S);
			UE_LOG(LogQuibarAudio, Log, TEXT("SFX %s, paso de combo %d"), *Args[0], A->ObtenerPasoCombo(S));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GCmdQuibarMusica(TEXT("Quibar.Audio.Musica"),
	TEXT("Quibar.Audio.Musica <Nombre> [fundido]: fundido cruzado a una pista (Ninguna = detener)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Mundo)
	{
		UQuibarAudioSubsystem* A = AudioDesdeMundo(Mundo);
		EQuibarMusica M;
		if (!A || Args.Num() < 1 || !EnumPorNombre(Args[0], M)) { return; }
		A->CambiarMusica(M, Args.Num() > 1 ? FCString::Atof(*Args[1]) : -1.f);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCmdQuibarAmbiente(TEXT("Quibar.Audio.Ambiente"),
	TEXT("Quibar.Audio.Ambiente <Nombre>: cambia el bucle de ambiente (Ninguno = silencio)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Mundo)
	{
		UQuibarAudioSubsystem* A = AudioDesdeMundo(Mundo);
		EQuibarAmbiente Amb;
		if (!A || Args.Num() < 1 || !EnumPorNombre(Args[0], Amb)) { return; }
		A->CambiarAmbiente(Amb);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCmdQuibarJingle(TEXT("Quibar.Audio.Jingle"),
	TEXT("Quibar.Audio.Jingle <Nombre>: jingle con la música atenuada mientras dura."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Mundo)
	{
		UQuibarAudioSubsystem* A = AudioDesdeMundo(Mundo);
		EQuibarSonido S;
		if (!A || Args.Num() < 1 || !EnumPorNombre(Args[0], S)) { return; }
		A->AcentoMusical(S);
	}));

static FAutoConsoleCommandWithWorldAndArgs GCmdQuibarEstado(TEXT("Quibar.Audio.Estado"),
	TEXT("Quibar.Audio.Estado: muestra banco, pistas y combo en el log."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Mundo)
	{
		if (UQuibarAudioSubsystem* A = AudioDesdeMundo(Mundo))
		{
			UE_LOG(LogQuibarAudio, Log, TEXT("%s"), *A->DescribirEstado());
		}
	}));
