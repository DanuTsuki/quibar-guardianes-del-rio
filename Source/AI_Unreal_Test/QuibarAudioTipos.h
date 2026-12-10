#pragma once

#include "CoreMinimal.h"
#include "QuibarAudioTipos.generated.h"

class USoundBase;
class USoundConcurrency;

/**
 * Efectos de sonido del juego. Cada valor se asigna a un archivo en DA_BancoSonidos.
 * Añadir valores nuevos AL FINAL de su grupo (el banco guarda los nombres, no el número).
 */
UENUM(BlueprintType)
enum class EQuibarSonido : uint8
{
	Ninguno,

	// UI y menú
	UI_Mover,
	UI_Confirmar,
	UI_Bloqueado,
	UI_Tecla,
	Cuenta_Numero,
	Cuenta_Ya,

	// Jugador
	Salto,
	Aterrizaje,
	Paso,
	Tropiezo,
	Caida,
	Reaparecer,

	// Recolectables
	Pina,
	Basura,
	GanarVida,
	Reloj,

	// Tiempo
	TicTac,

	// Meta del nivel 1
	TiroBasura,
	BasuraEnTarro,
	Aplausos,

	// Jingles (suenan con AcentoMusical: bajan la música mientras duran)
	JingleVictoria,
	JingleCansado,
	JingleRecord,

	// Nivel 2 (río y sala)
	Chapuzon,
	Brazada,
	Burbujas,
	Succion,
	Chispazo,
	Carrete,
	Corte,
	Destello,
	Trampolin,
	Vapor,
	Pinchos,
	Rejilla,
	Mazas,
	Crujido,

	// Nivel 3 (bosque)
	Ramita,
	Quiebre,
	TroncoCae,
	TroncoRueda,
	ChapuzonGrande,
	RamitaVuela,
	NidoArmar,
	CantoLoica,
	JingleTriste,
	JinglePulgar,
	JingleFiesta,

	// UI (agregado después: EsSonidoUI lo incluye aparte)
	UI_Borrar,
};

/** Pistas de música. Solo suena una a la vez; el cambio es un fundido cruzado. */
UENUM(BlueprintType)
enum class EQuibarMusica : uint8
{
	Ninguna,
	Menu,
	Nivel1,
	Nivel1Urgente,
	Nivel2,
	Nivel2Sala,
	Nivel3,
	Nivel3Persecucion,
	Nivel2Urgente,
	Nivel3Urgente,
};

/** Bucles de ambiente (río, bosque…). Canal propio, independiente de la música. */
UENUM(BlueprintType)
enum class EQuibarAmbiente : uint8
{
	Ninguno,
	Rio,
	Bosque,
	BosqueNoche,
	Sala,
	Agua,
};

/** Un efecto de sonido del banco. */
USTRUCT(BlueprintType)
struct FQuibarEntradaSonido
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TObjectPtr<USoundBase> Sonido = nullptr;

	/** Otras tomas del mismo efecto (p. ej. pasos): cada vez se elige una al azar entre Sonido y estas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TArray<TObjectPtr<USoundBase>> Variantes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float Volumen = 1.f;

	/** Variación aleatoria de tono (+/-), para que un sonido repetido no suene idéntico. 0.05 = 5 %. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float VariacionTono = 0.04f;

	/** Sube el tono al repetirse seguido (combo de piñas). Ver PasoSemitonos/MaxPasos/ReinicioCombo del banco. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	bool bEscalonado = false;

	/** Sonido rápido/repetitivo: usa la concurrencia limitada del banco (2–3 instancias). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	bool bRapido = false;

	/** Concurrencia propia; si está vacía y bRapido, se usa ConcurrenciaRapidos del banco. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sonido")
	TObjectPtr<USoundConcurrency> Concurrencia = nullptr;
};

/** Una pista de música o ambiente del banco. */
USTRUCT(BlueprintType)
struct FQuibarEntradaPista
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pista")
	TObjectPtr<USoundBase> Sonido = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pista", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float Volumen = 1.f;
};
