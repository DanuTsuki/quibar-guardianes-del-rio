#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuibarElectricidad.generated.h"

class AQuibarNadador;
class UBoxComponent;
class UPointLightComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** Descarga eléctrica: Quíbar reaparece sobre la plataforma, en el extremo `Destino`, y queda un breve enfriamiento. */
namespace QuibarElectricidad
{
	void Descargar(AQuibarNadador* Nadador, const FVector& Destino);

	/** Mueve `Num` chispas (barritas luminosas de vida corta) dentro de la caja `Centro`±`Extension`, en el espacio del componente. */
	void AnimarChispas(const TArray<TObjectPtr<UStaticMeshComponent>>& Chispas, float Tiempo, const FVector& Centro, const FVector& Extension, int32 Num, float Alcance);
}

/**
 * Plataforma con cables que se electrifican a pulsos (Plat_13_Pasarela_Electrificada_Pulsos).
 * Ciclo: `TiempoActivo` s con electricidad + `TiempoApagado` s sin ella; `Fase` (s) desfasa el ciclo para intercalar varias.
 * Antes de encenderse parpadea `TiempoAviso` s. Mientras está activa, quien pise la zona de descarga reaparece en el extremo del que venía.
 * La malla trae 2 secciones: 0 = estructura, `IndiceMaterialEnergia` = cables.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlataformaElectrica : public AActor
{
	GENERATED_BODY()

public:
	AQuibarPlataformaElectrica();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0.2"))
	float TiempoActivo = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0.2"))
	float TiempoApagado = 3.f;

	/** Segundos que se adelanta el ciclo respecto al reloj del nivel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	float Fase = 0.f;

	/** Parpadeo previo al encendido. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0"))
	float TiempoAviso = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	int32 IndiceMaterialEnergia = 1;

	/** Semilargo (cm) de la plataforma y margen sin electricidad en cada extremo, para que el que reaparece no reciba otra descarga. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	float MediaLongitud = 290.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	float MargenSeguro = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatEstructura;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatActivo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatAviso;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatApagado;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Malla;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaDescarga;

	/** Chispas y luz que aparecen mientras está activa. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Chispas;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> Luz;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0", ClampMax = "16"))
	int32 NumChispas = 16;

	UFUNCTION(BlueprintPure, Category = "Quibar|Electricidad")
	bool EstaActiva() const { return bActiva; }

protected:
	virtual void BeginPlay() override;

private:
	void Aplicar(int32 Estado);

	float Reloj = 0.f;
	float Enfriamiento = 0.f;
	int32 EstadoVisual = -1; // 0 apagada, 1 aviso, 2 activa
	bool bActiva = false;
};

/**
 * Plataforma fija con una barra eléctrica que la recorre de punta a punta (Plat_15_Barrido_De_Arco_Viajero).
 * Solo la barra (`Barra`) electrocuta, siempre; la plataforma (`Base`) es segura. Quien la toca reaparece en el extremo contrario a la barra.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarBarridoElectrico : public AActor
{
	GENERATED_BODY()

public:
	AQuibarBarridoElectrico();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	/** Segundos de un viaje de ida y vuelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0.5"))
	float Periodo = 4.f;

	/** Desfase del ciclo (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0", ClampMax = "1"))
	float Fase = 0.f;

	/** Semilargo (cm) de la plataforma y semiancho de la barra: la barra se mueve entre -(MediaLongitud-MediaBarra) y +(…). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	float MediaLongitud = 340.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	float MediaBarra = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatEstructura;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad")
	TObjectPtr<UMaterialInterface> MatBarra;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Barra;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ZonaBarra;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Chispas;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> Luz;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Electricidad", meta = (ClampMin = "0", ClampMax = "16"))
	int32 NumChispas = 12;

protected:
	virtual void BeginPlay() override;

private:
	float Reloj = 0.f;
	float Enfriamiento = 0.f;
};
