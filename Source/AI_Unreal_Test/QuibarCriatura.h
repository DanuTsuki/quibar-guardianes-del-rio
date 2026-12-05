#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarCriatura.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class UTextRenderComponent;

/** Una pieza animada de una criatura (pivote en el origen del nodo del GLB). Datos generados en QuibarFaunaDatos.inl. */
struct FQuibarParteDef
{
	const TCHAR* Nombre;
	int32 Padre;        // índice en la misma criatura, -1 = raíz
	FVector LocReposo;  // cm, espacio del padre
	FQuat RotReposo;
	FVector FoldLoc;    // transformación fija de nodos intermedios sin animar (se aplica después de la animada)
	FQuat FoldRot;
	int32 OffRot;       // posición en nado.bin (4 floats por cuadro) o -1 si no se anima
	int32 OffLoc;       // idem (3 floats por cuadro)
};

struct FQuibarCriaturaDef
{
	const TCHAR* Especie;
	TArray<FQuibarParteDef> Partes;
};

/**
 * Criatura del río del nivel 2 (peces, enemigos, red, hilos). Monta el cuerpo y sus piezas animadas desde
 * /Game/Nivel2_Biobio/Fauna/<Especie>/ y reproduce la animación original "Escena_Nado" del GLB (24 fps, lineal)
 * leída de Content/Quibar/Fauna/nado.bin. Sin esqueleto: solo mueve los componentes con pivote.
 * Opcionalmente patrulla de ida y vuelta. Orientación: la nariz mira a +X local del actor.
 * Especies: pocha_lagos, carmelita_conce, bagre_grande, pejerrey_chileno, trucha_arcoiris, trucha_cafe, carpa_comun,
 * enemigo_trucha_feroz, enemigo_pancora_biobio, enemigo_vison_invasor, enemigo_ave_zambullidora,
 * red_pesca_biobio, hilo_anzuelo_1, hilo_anzuelo_2, anzuelo_solo.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarCriatura : public AActor
{
	GENERATED_BODY()

public:
	AQuibarCriatura();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }

	/** Nombre de la carpeta/especie (ver lista arriba). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura")
	FName Especie = TEXT("pocha_lagos");

	/** Reproduce la animación de aletas y cola. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura")
	bool bAnimar = true;

	/** 1 = velocidad original del GLB. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura", meta = (ClampMin = "0", ClampMax = "5"))
	float VelocidadAnimacion = 1.f;

	/** Si es verdad, cada criatura empieza en un punto distinto del ciclo (no nadan sincronizadas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura")
	bool bFaseAleatoria = true;

	/** cm/s hacia delante (+X local). 0 = nada en el sitio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Patrulla", meta = (ClampMin = "0"))
	float VelocidadNado = 0.f;

	/** Distancia de ida (cm) antes de dar la vuelta y volver al punto de partida. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Patrulla", meta = (ClampMin = "0"))
	float Recorrido = 3000.f;

	/** Velocidad de giro al dar la vuelta (grados/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Patrulla", meta = (ClampMin = "10"))
	float VelocidadGiro = 90.f;

	/** Camina por el fondo en vez de nadar: se apoya en el suelo (rastreo hacia abajo) y mueve las patas al avanzar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Suelo")
	bool bCaminarSuelo = false;

	/** Separación extra (cm) entre las puntas de las patas y el suelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Suelo")
	float AlturaSobreSuelo = 0.f;

	/** Actores que cuentan como suelo. Si hay alguno, el resto (plantas, rocas) se ignora y el cangrejo no los sube. Vacío = cualquier superficie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Suelo")
	TArray<TObjectPtr<AActor>> ActoresSuelo;

	/** Pasos por segundo (ciclos completos de las patas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Suelo", meta = (ClampMin = "0"))
	float FrecuenciaPaso = 2.5f;

	/** Giro máximo (grados) de cada pata al caminar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Suelo", meta = (ClampMin = "0", ClampMax = "60"))
	float AmplitudPaso = 22.f;

	// --- Baile ---
	/** Empieza a bailar como loca: brinca, da volteretas, se sacude y mueve las aletas al triple de rápido. No se detiene. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Criatura")
	void Bailar();

	/** Altura (cm) de cada brinco del baile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Baile", meta = (ClampMin = "0"))
	float AlturaBaile = 260.f;

	/** Rapidez del baile (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Baile", meta = (ClampMin = "0.2", ClampMax = "4"))
	float VelocidadBaile = 1.f;

	// --- Subir y bajar ---
	/** Sube y baja alrededor de su altura inicial (cm hacia cada lado). 0 = no sube ni baja. Se combina con la patrulla horizontal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Vertical", meta = (ClampMin = "0"))
	float AmplitudVertical = 0.f;

	/** Segundos de un ciclo completo arriba-abajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Vertical", meta = (ClampMin = "1"))
	float PeriodoVertical = 8.f;

	/** Desfase del ciclo (0..1), para que varias criaturas no suban y bajen a la vez. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Vertical", meta = (ClampMin = "0", ClampMax = "1"))
	float FaseVertical = 0.f;

	// --- Nombre (valor educativo) ---
	/** Muestra el nombre de la especie sobre la criatura. Los aparejos (red, hilos, anzuelos) nunca llevan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre")
	bool bMostrarNombre = true;

	/** Texto del cartel. Vacío = nombre común de la especie (tabla interna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre")
	FText NombreVisible;

	/** Separación (cm) entre la parte alta de la criatura y el cartel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre")
	float AlturaNombre = 50.f;

	/** El cartel solo se ve si el nadador está a menos de esta distancia (cm, plano de la pantalla). 0 = siempre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre", meta = (ClampMin = "0"))
	float DistanciaNombre = 2600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre")
	FColor ColorNombre = FColor(255, 244, 200);

	/** Color del cartel de los enemigos (especies "enemigo_*"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Nombre")
	FColor ColorNombreEnemigo = FColor(255, 60, 50);

	/** Para el widget de carteles (AQuibarEtiquetasWidget): texto, color, punto del mundo sobre la criatura y distancia al nadador. false = sin cartel. */
	bool ObtenerCartel(FText& Texto, FColor& Color, FVector& Pos, float& Distancia) const;

	// --- Picar ---
	/** Si el nadador la toca, lo pica: pierde una vida (AQuibarNadador::Picar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Picar")
	bool bPicaAlTocar = false;

	/** Distancia extra (cm) alrededor del cuerpo que cuenta como contacto (se suma al tamaño del nadador). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Criatura|Picar", meta = (ClampMin = "0"))
	float MargenPica = 40.f;

protected:
	void Construir();
	void ComprobarPica();
	void AplicarBaile(float Dt);

	bool bBailando = false;
	float TBaile = 0.f;
	FVector PosBaile = FVector::ZeroVector;
	FVector EscalaBaile = FVector::OneVector;
	float YawBaile = 0.f;
	void CrearNombre();

	FText TextoCartel;
	bool bTieneCartel = false;
	float ZNombre = 0.f;	// altura del cartel sobre el origen del actor
	void Evaluar(float Tiempo);
	void SeguirSuelo(float Dt);

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Raiz;

	/** [0] = Cuerpo; [i + 1] = pieza i de la definición de la especie. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Componentes;

	const FQuibarCriaturaDef* Def = nullptr;
	float Reloj = 0.f;

	FVector Origen = FVector::ZeroVector;
	float YawBase = 0.f;
	float YawObjetivo = 0.f;

	/** Por pieza (índice de Def->Partes): fase de la pata en el ciclo (rad), o -1 si no es pata. Se rearma en Construir. */
	TArray<float> FasePata;
	float RelojPaso = 0.f;
	/** Distancia del origen del actor a las puntas de las patas (cm), medida en reposo. */
	float DistanciaPies = 0.f;
	bool bPiesMedidos = false;
	float TimerSuelo = 0.f;
	float ZObjetivoSuelo = 0.f;
	bool bTieneSuelo = false;
};
