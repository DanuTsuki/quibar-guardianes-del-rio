#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFauna.generated.h"

class UStaticMeshComponent;

/**
 * Animal de ambientación (fauna low-poly de Angostura). Arma en `OnConstruction` la jerarquía de partes rígidas de la especie
 * (datos en `QuibarFaunaDatos`, malla `/Game/Quibar/Fauna/Mallas/F_<Especie>_<Hueso>`) y reproduce sus animaciones por clave.
 * Camina entre los puntos de `Ruta` (ida y vuelta) con la animación de "caminar" y, al llegar a un extremo, se detiene a
 * "comer"/animación de reposo un rato. Sin colisión; pensado para ir detrás de la cerca del pasillo.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFauna : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFauna();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Huala, Pimpollo, Tagua, GarzaGrande, GarzaCuca, PatoJergon, MartinPescador, Vaca, Oveja, Caballo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna")
	FName Especie = TEXT("Vaca");

	/** Tamaño relativo al modelo original (los modelos miden ~1 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (ClampMin = "0.1"))
	float Escala = 1.8f;

	/** Puntos del recorrido en coordenadas LOCALES del actor (ida y vuelta). Con menos de 2 puntos el animal no camina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (MakeEditWidget = true))
	TArray<FVector> Ruta;

	/** Velocidad al caminar (cm/s). 0 = la de la especie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (ClampMin = "0"))
	float Velocidad = 0.f;

	/** Segundos que se queda comiendo en cada extremo (mín/máx). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna")
	FVector2D PausaSegundos = FVector2D(4.f, 9.f);

	/** Lejos de la cámara (cm) el animal deja de animarse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (ClampMin = "0"))
	float DistanciaAnimacion = 9000.f;

	/** Giro de cuerpo (grados) para corregir el frente del modelo si hiciera falta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna")
	float AjusteYaw = 0.f;

	/** Muestra el nombre del animal flotando encima (educativo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna")
	bool bMostrarNombre = true;

	/** Texto del cartel; vacío = nombre común de la especie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna")
	FText NombreMostrado;

	/** Tamaño de las letras del cartel (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (ClampMin = "5"))
	float TamanoNombre = 50.f;

	/** Lejos de la cámara (cm) el cartel se oculta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Fauna", meta = (ClampMin = "0"))
	float DistanciaNombre = 4500.f;

private:
	TObjectPtr<class UTextRenderComponent> TextoNombre;
	TObjectPtr<class UTextRenderComponent> TextoSombra;

	enum class EEstado : uint8 { Caminar, Comer };

	TArray<TObjectPtr<USceneComponent>> Partes;
	TObjectPtr<USceneComponent> RaizModelo;
	int32 IndiceEspecie = INDEX_NONE;
	int32 AnimCaminar = 0;
	int32 AnimComer = 1;
	float VelocidadEspecie = 150.f;

	TArray<FVector> RutaMundo;
	EEstado Estado = EEstado::Caminar;
	int32 PuntoDestino = 1;
	float TiempoAnim = 0.f;
	float TiempoEstado = 0.f;
	float YawActual = 0.f;
	bool bYawInicializado = false;

	void Construir();
	void Evaluar(int32 IndiceAnim, float Tiempo);
	void CambiarA(EEstado Nuevo);
};
