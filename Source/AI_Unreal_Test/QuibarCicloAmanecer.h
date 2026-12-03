#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarCicloAmanecer.generated.h"

class UMaterialParameterCollection;
class UMaterialInstanceDynamic;
class UTexture2D;
class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class AQuibarParedesCorredor;

/**
 * Ciclo noche -> amanecer -> día del nivel 3 (idea del generador "Descenso nocturno al amanecer"): el progreso del jugador por el
 * camino (0 = inicio, 1 = mirador) manda el amanecer. Mueve el sol/luna (DirectionalLight), la luz del cielo, la niebla, el degradado
 * del cielo (material con parámetros `ColorZenit` y `ColorHorizonte`), el disco del sol (actor con etiqueta `N3_SolOrbe`, parámetro
 * `Color`) y apaga las luces nocturnas (actores con etiqueta `N3_LuzNoche`, parámetro escalar `Intensidad`) al hacerse de día.
 * Se coloca UN actor de esta clase en el nivel. En el editor, "Aplicar progreso manual" previsualiza cualquier punto del ciclo.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarCicloAmanecer : public AActor
{
	GENERATED_BODY()

public:
	AQuibarCicloAmanecer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
#if WITH_EDITOR
	/** En el editor, cambiar `ProgresoManual` aplica el ciclo al momento (previsualización). */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Evento) override;
#endif

	/** Si es verdadero, el amanecer avanza con la posición del jugador por el camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer")
	bool bAtadoAlJugador = true;

	/** Progreso (0 = noche cerrada, 1 = día) usado por "Aplicar progreso manual" y cuando no hay jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0", ClampMax = "1"))
	float ProgresoManual = 0.78f;

	/** Dónde del camino (0..1) termina el ciclo y ya es de día completo. El generador usa 0,90. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0.1", ClampMax = "1"))
	float FinCiclo = 0.9f;

	/** El recorrido NO empieza en noche cerrada: el progreso va de este valor (0 = noche profunda) a 1. Evita el tramo inicial casi negro. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0", ClampMax = "0.5"))
	float ProgresoMinimo = 0.14f;

	/**
	 * Progreso del ciclo al llegar al final del camino. 0,6 = pleno día (de 0,52 a 0,88 el generador pasa del día al atardecer,
	 * y con 1 el nivel terminaba naranjo). Pedido 02-12-2026: empieza de noche y se hace de día de a poco, sin atardecer.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0.3", ClampMax = "1"))
	float ProgresoFinal = 0.6f;

	/** Curva del avance (>1 = la noche dura más al principio y el día llega hacia el final). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0.5", ClampMax = "3"))
	float CurvaAvance = 1.4f;

	/** Rapidez con la que el ciclo sigue al objetivo (evita saltos al reaparecer). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer", meta = (ClampMin = "0.1"))
	float SuavizadoCiclo = 1.5f;

	/** Intensidad de la luz principal de día / de noche (luna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float IntensidadSolDia = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float IntensidadLuna = 4.0f;

	/** Intensidad de la luz del cielo de noche / de día. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float CieloNoche = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float CieloDia = 1.8f;

	/** Densidad de la niebla de noche; de día se reduce a la mitad (como en el generador). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float DensidadNiebla = 0.02f;

	/** Altura del sol (grados sobre el horizonte) al amanecer y a pleno día. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float ElevacionAmanecer = 14.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float ElevacionDia = 42.f;

	/** Distancia (cm) a la que se dibuja el disco del sol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float DistanciaSol = 92000.f;

	/** Tinte (multiplicador, admite valores > 1) de cordillera, cerros, nubes y valle al amanecer / de día; de noche es blanco. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	FLinearColor TinteAnillosAlba = FLinearColor(2.2f, 1.3f, 0.9f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	FLinearColor TinteAnillosDia = FLinearColor(1.8f, 2.8f, 4.0f);

	/** Centro de la cúpula del fondo 360 (actor N3_Fondo_Cielo, radio 95000): sol y luna orbitan alrededor de este punto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	FVector CentroFondo = FVector(0.f, -1500.f, -1500.f);

	/** Colección de parámetros de material (`ColorZenit`, `ColorHorizonte`, `ColorSol`, `LuzNoche`) que leen el cielo, el sol y las luces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Amanecer")
	TObjectPtr<UMaterialParameterCollection> Coleccion;

	/** Intensidad del sol en el amanecer y en el atardecer (la luna de la noche usa `IntensidadLuna`, el día `IntensidadSolDia`). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float IntensidadSolAlba = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float IntensidadSolAtardecer = 3.2f;

	/** Luz del cielo en el amanecer y en el atardecer (noche = `CieloNoche`, día = `CieloDia`). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float CieloAlba = 1.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz")
	float CieloAtardecer = 2.0f;

	/** Texturas de los 6 anillos 2.5D por hora del día, índice = anillo * 4 + hora (0 noche, 1 amanecer, 2 día, 3 atardecer).
	 *  Anillos (etiqueta N4_R0..N4_R5): cielo, nubes, cordillera, cerros, colinas, represa. Material con parámetros TexA, TexB, Mezcla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Anillos")
	TArray<TSoftObjectPtr<UTexture2D>> TexturasAnillos;

	/** Aplica `ProgresoManual` ahora mismo (previsualización en el editor). */
	UFUNCTION(CallInEditor, Category = "Quibar|Amanecer")
	void AplicarProgresoManual();

	/** Progreso actual del ciclo (0..1), solo lectura. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Amanecer")
	float Progreso = 0.f;

private:
	/** Último progreso aplicado: si no cambia, no se vuelve a tocar sol, cielo, niebla ni materiales (cada cambio de luz rehace su proxy de render). */
	float UltimoAplicado = -1.f;
	UPROPERTY(Transient) TObjectPtr<ADirectionalLight> Sol;
	UPROPERTY(Transient) TObjectPtr<ASkyLight> LuzCielo;
	UPROPERTY(Transient) TObjectPtr<AExponentialHeightFog> Niebla;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> OrbesSol;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> OrbesLuna;	// actores con etiqueta N3_LunaOrbe
	UPROPERTY(Transient) TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> MatAnillos;	// anillo -> material dinámico

	float YInicio = 0.f;
	float YFin = 0.f;
	bool bBuscado = false;

	void Buscar();
	void Aplicar(float P);
	float ProgresoDelJugador() const;

	/** Vuelve a capturar la luz del cielo `Retardo` segundos reales después (funciona con el juego en pausa). */
	void ProgramarRecapturaCielo(float Retardo);
};
