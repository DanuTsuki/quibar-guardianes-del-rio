#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "QuibarAudioTipos.h"
#include "QuibarBancoSonidos.generated.h"

class USoundClass;
class USoundMix;
class USoundConcurrency;

/**
 * Banco de sonidos del juego (asset DA_BancoSonidos en /Game/Quibar/Audio).
 * Para cambiar un sonido se edita solo este asset; el código pide sonidos por enum a UQuibarAudioSubsystem.
 */
UCLASS(BlueprintType)
class AI_UNREAL_TEST_API UQuibarBancoSonidos : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Efectos")
	TMap<EQuibarSonido, FQuibarEntradaSonido> Sonidos;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Música")
	TMap<EQuibarMusica, FQuibarEntradaPista> Musica;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ambiente")
	TMap<EQuibarAmbiente, FQuibarEntradaPista> Ambientes;

	// --- Mezcla ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mezcla")
	TObjectPtr<USoundClass> ClaseMusica = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mezcla")
	TObjectPtr<USoundClass> ClaseSFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mezcla")
	TObjectPtr<USoundClass> ClaseUI = nullptr;

	/** Mezcla base del kiosco (volúmenes por clase). Se aplica al cargar el banco. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mezcla")
	TObjectPtr<USoundMix> MezclaBase = nullptr;

	/** Concurrencia para sonidos rápidos (piñas, basura, burbujas, pasos): máx. 2–3 a la vez. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mezcla")
	TObjectPtr<USoundConcurrency> ConcurrenciaRapidos = nullptr;

	// --- Tiempos ---

	/** Duración del fundido cruzado entre pistas de música (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0.0"))
	float FundidoMusica = 0.8f;

	/** Duración del fundido del ambiente (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0.0"))
	float FundidoAmbiente = 1.5f;

	/** Volumen relativo de la música mientras suena un jingle (0–1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiempos", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AtenuacionJingle = 0.25f;

	// --- Combo de tono (piñas seguidas) ---

	/** Semitonos que sube cada repetición seguida. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0.0"))
	float PasoSemitonos = 1.f;

	/** Repeticiones máximas que suben el tono (después se queda arriba). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0"))
	int32 MaxPasos = 8;

	/** Segundos sin repetir que reinician el combo al tono base. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combo", meta = (ClampMin = "0.1"))
	float ReinicioCombo = 1.5f;
};
