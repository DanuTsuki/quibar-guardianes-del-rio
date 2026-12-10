#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarFinNivelWidget.h"
#include "QuibarFinalNido.generated.h"

class AQuibarLoica;
class UBoxComponent;
class UCameraComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UQuibarFinNivelWidget;

/**
 * Final del nivel 3. Al entrar el jugador en la zona: lo detiene, lee cuántas ramitas juntó (`Elementos`), las "deja" volando hasta
 * el sitio del nido y construye el nido según la cantidad:
 *   menos de `UmbralNido2` (15)  -> nido 1 (horroroso), la Loica llega y llora;
 *   de 15 a `UmbralNido3` (30)   -> nido 2 (normal), la Loica se sienta y da el pulgar arriba;
 *   más de 30                    -> nido 3 (mansión), la Loica llega y hace breakdance.
 * El nido y el ave se colocan en `PuntoNido` (relativo a este actor), con escala `EscalaNido` y girados `GiroNido` (180° = de cara a la cámara).
 * La Loica anida en el suelo: con `bApoyarEnSuelo` el nido baja hasta el terreno. El breakdance no se hace dentro del nido sino en
 * `PuntoBaile` (en lvl3, el pedestal de la plaza, a un lado del nido) para que se vea bien.
 * Cuando el ave termina un ciclo completo de su reacción aparece el resumen de puntaje (`ClasePanelFinal`).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarFinalNido : public AActor
{
	GENERATED_BODY()

public:
	AQuibarFinalNido();

	virtual void Tick(float DeltaTime) override;

	/** Con menos de este número de ramitas: nido 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	int32 UmbralNido2 = 15;

	/** Con más de este número de ramitas: nido 3 (de UmbralNido2 a UmbralNido3, nido 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	int32 UmbralNido3 = 30;

	/** Dónde queda el nido respecto a este actor (cm). Por defecto 7 m por delante del camino (-Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FVector PuntoNidoRelativo = FVector(0.f, -700.f, 0.f);

	/** Dónde baila la Loica en el nido 3 (cm, relativo a este actor), fuera del nido para que se vea. Solo con `bBaileFueraDelNido`. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	FVector PuntoBaileRelativo = FVector(0.f, -700.f, 0.f);

	/** El breakdance (nido 3) se hace en `PuntoBaileRelativo` y no dentro del nido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	bool bBaileFueraDelNido = true;

	/** Al empezar, baja el nido y el punto de baile hasta el suelo que tengan debajo (traza de visibilidad). La Loica anida en el suelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	bool bApoyarEnSuelo = true;

	/** Agranda nido y ave a la vez (1 = tamaño del generador: nido de ~1 a 2 m, ave de ~30 cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0.1"))
	float EscalaNido = 3.f;

	/** Giro (grados) del nido y el ave: 180 = el frente del ave mira a +Y, hacia la cámara que viene por el camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	float GiroNido = 180.f;

	/** Segundos que tardan en llegar las ramitas al nido antes de que aparezca. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0.2"))
	float DuracionRamitas = 1.6f;

	/** Cantidad máxima de ramitas que se dibujan volando (por rendimiento). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0", ClampMax = "50"))
	int32 MaxRamitasVolando = 16;

	/** Punto de vista de la cámara del final, en metros del modelo (x derecha, y arriba, z hacia donde mira el ave), relativo al nido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Camara")
	FVector VistaCamaraM = FVector(2.2f, 2.0f, 7.0f);

	/** Con el baile fuera del nido la cámara se aleja este factor para que entren el nido y el pedestal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Camara", meta = (ClampMin = "0.5"))
	float AlejarCamaraBaile = 1.45f;

	/** Segundos que tarda la cámara del jugador en pasar a la del final. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Camara", meta = (ClampMin = "0"))
	float MezclaCamara = 0.8f;

	/** Segundos extra tras el primer ciclo completo de la animación del ave antes de mostrar el resumen de puntaje. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0"))
	float PausaTrasCiclo = 0.3f;

	/** Cinemática final: tras el ciclo del ave la cámara se aleja y sube y mira a la represa del fondo antes del resumen. 0 = sin cinemática. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica", meta = (ClampMin = "0"))
	float DuracionPanorama = 4.f;

	/** Segundos quieto mirando la represa antes de que aparezca el resumen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica", meta = (ClampMin = "0"))
	float PausaPanorama = 1.2f;

	/** Punto (mundo, cm) al que mira la cámara al final: la represa del anillo de fondo (lvl3: al frente, hacia −Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica")
	FVector PuntoRepresa = FVector(0.f, -40000.f, 2500.f);

	/**
	 * Toma final centrada en el "foco" (punto medio entre Quíbar y la Loica): la cámara termina `AlejamientoPanorama` cm detrás
	 * del foco (lado contrario a la represa) y `SubidaPanorama` cm por encima, mirando a un punto entre el foco y la represa
	 * (`MezclaMiradaRepresa`: 0 = a los personajes, 1 = a la represa). Así salen los dos personajes abajo y la represa al fondo.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica")
	float AlejamientoPanorama = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica")
	float SubidaPanorama = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica", meta = (ClampMin = "0", ClampMax = "1"))
	float MezclaMiradaRepresa = 0.14f;

	/** Campo de visión al final de la toma (la cámara del nido usa 60°). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Cinematica", meta = (ClampMin = "30", ClampMax = "110"))
	float FOVPanorama = 82.f;

	/** Pantalla de resumen (tiempo, ramitas, total, puesto). Por defecto UQuibarFinNivel3Widget o WBP_FinNivel3 si existe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final")
	TSubclassOf<UQuibarFinNivelWidget> ClasePanelFinal;

	/** Respaldo: segundos de escena final (desde que aparece el nido) antes de volver al selector si no hay pantalla de resumen. 0 = no vuelve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final", meta = (ClampMin = "0"))
	float SegundosAntesDeVolver = 12.f;

	/** Puntos por cada ramita recogida (récord del nivel 3, mismas reglas que los niveles 1 y 2: QuibarPuntaje.h). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Puntaje", meta = (ClampMin = "0"))
	int32 PuntosPorRamita = 5;

	/** Tiempo límite de la dificultad Normal del nivel 3: los segundos ganados sobre él dan bono. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Puntaje", meta = (ClampMin = "1"))
	float TiempoReferencia = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|Puntaje", meta = (ClampMin = "0"))
	int32 PuntosPorSegundoSobrante = 1;

	/** Prueba en el editor: si es 1..3, al empezar el juego muestra ese nido de inmediato (sin recoger nada). 0 = normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Final|PRUEBA", meta = (ClampMin = "0", ClampMax = "3"))
	int32 ForzarNido = 0;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> Zona;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PuntoNido;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PuntoBaile;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Nido;

	/** Cámara cinemática: mira al nido y sigue al ave desde que llega volando hasta que baila, llora o da el pulgar. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camara;

private:
	UFUNCTION()
	void AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit);

	void Empezar(int32 Ramitas);
	void MostrarNido();
	void GuardarRecord(int32 Ramitas);
	void MostrarPanelFinal();
	/** Baja el componente hasta el suelo que tiene debajo (ignora este actor, el ave y al jugador). */
	void ApoyarEnSuelo(USceneComponent* Punto);
	bool BailaFuera() const { return bBaileFueraDelNido && NidoElegido == 3; }
	/** Punto al que mira la cámara: el nido, o entre el nido y el pedestal cuando el ave baila fuera. */
	FVector CentroEscena() const;

	UPROPERTY() TObjectPtr<UStaticMesh> MallaNido[3];
	UPROPERTY() TObjectPtr<UStaticMesh> MallaRamita;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Volando;
	UPROPERTY() TObjectPtr<AQuibarLoica> Loica;

	enum class EFase : uint8 { Espera, Ramitas, Nido };
	EFase Fase = EFase::Espera;
	int32 NidoElegido = 1;
	bool bAveLlego = false;
	/** Ramitas que ya sonaron al salir volando hacia el nido. */
	int32 RamitasSonadas = 0;
	bool bVolvio = false;
	bool bPanelMostrado = false;
	/** Cinemática hacia la represa en curso (empieza al terminar el ciclo del ave). */
	bool bPanorama = false;
	float RelojPanorama = 0.f;
	FVector PanoInicioPos = FVector::ZeroVector;
	FRotator PanoInicioRot = FRotator::ZeroRotator;
	FVector PanoFoco = FVector::ZeroVector;
	float PanoInicioFOV = 60.f;
	void EmpezarPanorama();
	/** Resumen calculado al llegar (con el puesto en la tabla); se muestra al terminar el ciclo del ave. */
	FQuibarResumenFin Resumen;
	float Reloj = 0.f;
	FVector Origen = FVector::ZeroVector;
	TArray<float> Retardos;
};
