#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "QuibarAudioTipos.h"
#include "QuibarAudioSubsystem.generated.h"

class UAudioComponent;
class USoundClass;
class UQuibarBancoSonidos;

/**
 * Servicio de audio del juego (uno por GameInstance, sobrevive a los cambios de nivel).
 * - Efectos: ReproducirSFX(EQuibarSonido). Variación de tono, combo de tono (piñas seguidas) y
 *   concurrencia limitada para sonidos rápidos se resuelven aquí, no en Blueprint.
 * - Música y ambiente: dos UAudioComponent por canal que se alternan para un fundido cruzado real.
 * - Jingles: AcentoMusical baja la música mientras suena el jingle y luego la recupera.
 * Los sonidos se definen en /Game/Quibar/Audio/DA_BancoSonidos (UQuibarBancoSonidos).
 * Consola: Quibar.Audio.SFX <Nombre> [veces], Quibar.Audio.Musica <Nombre> [fundido],
 *          Quibar.Audio.Ambiente <Nombre>, Quibar.Audio.Jingle <Nombre>, Quibar.Audio.Estado.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** Acceso rápido desde cualquier actor/widget (nullptr si no hay GameInstance). */
	static UQuibarAudioSubsystem* Obtener(const UObject* Contexto);

	/** Reproduce un efecto del banco (2D). No hace nada si el efecto no tiene sonido asignado. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio")
	void ReproducirSFX(EQuibarSonido Sonido);

	/** Fundido cruzado a otra pista. Fundido < 0 usa FundidoMusica del banco. Ninguna = detener. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio", meta = (AdvancedDisplay = "Fundido"))
	void CambiarMusica(EQuibarMusica Pista, float Fundido = -1.f);

	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio", meta = (AdvancedDisplay = "Fundido"))
	void DetenerMusica(float Fundido = -1.f);

	/** Fundido cruzado del bucle de ambiente. Ninguno = silencio. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio", meta = (AdvancedDisplay = "Fundido"))
	void CambiarAmbiente(EQuibarAmbiente Ambiente, float Fundido = -1.f);

	/** Suena un jingle corto y la música baja (AtenuacionJingle) hasta que termina. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio")
	void AcentoMusical(EQuibarSonido Jingle);

	/** Vuelve el combo de tono de un efecto a su tono base (p. ej. al tropezar). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio")
	void ReiniciarCombo(EQuibarSonido Sonido);

	UFUNCTION(BlueprintPure, Category = "Quibar|Audio")
	EQuibarMusica ObtenerMusicaActual() const { return MusicaActual; }

	UFUNCTION(BlueprintPure, Category = "Quibar|Audio")
	int32 ObtenerPasoCombo(EQuibarSonido Sonido) const;

	/** Suena la caída y la recuerda: el corazón que quita no debe sonar además como tropiezo. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio")
	void AnunciarCaida();

	/** Suena un daño (descarga, mordida, pinchos…) y lo recuerda igual que una caída: la vida que quite no suena dos veces. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Audio")
	void AnunciarDanio(EQuibarSonido Sonido);

	/** true si hubo una caída hace menos de Segundos. */
	bool CaidaReciente(float Segundos = 1.5f) const { return FPlatformTime::Seconds() - UltimaCaida < Segundos; }

	/** Resumen para la consola (Quibar.Audio.Estado). */
	FString DescribirEstado() const;

private:
	/** Carga el banco y aplica la mezcla base la primera vez. Devuelve false si falta el banco. */
	bool AsegurarBanco();

	/** Alterna el canal activo de una pareja y hace el fundido cruzado. */
	void CruzarPistas(TObjectPtr<UAudioComponent> (&Canales)[2], int32& Activo, const FQuibarEntradaPista* Entrada,
		USoundClass* Clase, float Fundido);

	float CalcularTono(EQuibarSonido Sonido, const FQuibarEntradaSonido& Entrada);
	void RestaurarMusica();

	UPROPERTY(Transient)
	TObjectPtr<UQuibarBancoSonidos> Banco;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CanalesMusica[2];

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> CanalesAmbiente[2];

	int32 MusicaActiva = 0;
	int32 AmbienteActivo = 0;
	EQuibarMusica MusicaActual = EQuibarMusica::Ninguna;
	EQuibarAmbiente AmbienteActual = EQuibarAmbiente::Ninguno;
	bool bBancoBuscado = false;
	bool bMusicaAtenuada = false;
	FTimerHandle TimerJingle;
	double UltimaCaida = -1000.0;

	struct FCombo
	{
		int32 Paso = 0;
		double Ultimo = -1000.0;
	};
	TMap<EQuibarSonido, FCombo> Combos;
};
