#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "QuibarSaveGame.generated.h"

USTRUCT(BlueprintType)
struct FRecordData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Nombre = TEXT("ANONIMO");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TiempoSegundos = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Pinas = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Basura = 0;
	/** Puntaje final (ya con el multiplicador de dificultad): es lo que ordena la tabla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Puntos = 0;
	/** 0 fácil, 1 normal, 2 difícil. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Dificultad = 1;
	/** Nombre del mapa (lvl1, lvl2): cada nivel tiene su propia tabla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Nivel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FDateTime Fecha;
};

/** Récords locales: top 5 por nivel, ordenados por puntaje (desempata el menor tiempo). Slot "Quibar_Records_v2". */
UCLASS()
class AI_UNREAL_TEST_API UQuibarSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxRecords = 5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Records")
	TArray<FRecordData> Records;

	/** Carga el slot o crea uno vacío. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Records")
	static UQuibarSaveGame* Cargar();

	/** Inserta si entra en el top 5 de su nivel y guarda. Devuelve la posición (1..5) o 0 si no clasifica. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Records")
	static int32 GuardarRecord(const FRecordData& Nuevo);

	/** Top 5 del nivel indicado (vacío = todos), mayor puntaje primero. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Records")
	static TArray<FRecordData> ObtenerTopRecords(const FString& Nivel = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Quibar|Records")
	static void BorrarRecords();

	/** "m:ss" para mostrar tiempos. */
	UFUNCTION(BlueprintPure, Category = "Quibar|Records")
	static FText FormatearTiempo(float Segundos);
};
