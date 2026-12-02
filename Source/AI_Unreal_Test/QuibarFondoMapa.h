#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFondoMapa.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

UENUM(BlueprintType)
enum class EQuibarModoCapaFondo : uint8
{
	Opaco,
	Mascara,
	Translucido
};

/** Una capa del fondo: un plano con textura, en las medidas (metros) del "estudio de nivel" `fondo_rio_biobio2.html`. */
USTRUCT(BlueprintType)
struct FQuibarCapaMapa
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Nombre;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UTexture2D> Textura = nullptr;

	/** Opaco = cielo y lecho; Máscara = siluetas (barato); Translúcido solo sol, nubes y primer plano. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EQuibarModoCapaFondo Modo = EQuibarModoCapaFondo::Mascara;

	/** Extensión del plano en metros del estudio: X (a lo largo del nivel) e Y (altura; 14 = superficie del agua). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float X0 = -100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float X1 = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Y0 = -20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Y1 = 14.f;

	/** Profundidad en metros detrás del plano del jugador (negativa = delante, hacia la cámara). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float D = 20.f;

	/** Si se pone, la capa usa esta malla (ya en coordenadas del mundo, con UV propios) en vez del plano plano: sirve para
	 *  deformar el lecho submarino y que su fondo coincida con el suelo real (colisión) del nivel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UStaticMesh> Malla = nullptr;

	/** Orden de dibujo entre translúcidos (mayor = más cerca de la cámara). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Orden = 0;
};

/**
 * Mapa del nivel 2: el paisaje 2.5D del río Biobío tal como sale del estudio `fondo_rio_biobio2.html` (cielo, sol,
 * nubes, cordillera, cerros, represa, valle, orillas, el corte del río con su lecho, el interior de la represa y un
 * primer plano bajo el agua). Cada capa es un plano a su profundidad real: el paralaje lo da la propia cámara del juego.
 * Todos los materiales son Unlit (sin luces ni sombras). El estudio usa metros con la superficie del agua en y=14; aquí
 * ese 14 es `ZAgua`. El mapa 3D antiguo (paredes y suelo de las 3 secciones) se oculta en juego pero conserva la
 * colisión; las plataformas, tuberías y demás cosas del nivel no se tocan.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFondoMapa : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFondoMapa();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	TArray<FQuibarCapaMapa> Capas;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	TObjectPtr<UMaterialInterface> MaterialOpaco;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	TObjectPtr<UMaterialInterface> MaterialMascara;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	TObjectPtr<UMaterialInterface> MaterialTranslucido;

	/** Z del mundo (cm) de la superficie del agua. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	float ZAgua = 1200.f;

	/** Altura (y, en metros del estudio) de la superficie del agua. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	float YAguaEstudio = 14.f;

	/** Y del mundo (cm) del plano del jugador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	float YJuego = 0.f;

	/** Tamaño global del fondo: 1 = medidas del estudio (1 unidad = 1 m, igual que el mapa 3D antiguo). Escala todas las capas
	 *  (tamaño y distancia) alrededor del punto del plano del jugador sobre la superficie del agua (X = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo", meta = (ClampMin = "0.1"))
	float EscalaMapa = 1.f;

	/** Brillo del color (los materiales no usan luces; la exposición del nivel 2 es manual). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo", meta = (ClampMin = "0"))
	float Brillo = 1.f;

	/** Actores del mapa 3D antiguo que se ocultan en juego (conservan colisión). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	TArray<TObjectPtr<AActor>> MapaAntiguoOculto;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fondo")
	bool bOcultarMapaAntiguo = true;

private:
	TArray<TObjectPtr<UStaticMeshComponent>> Planos;

	void Construir();
};
