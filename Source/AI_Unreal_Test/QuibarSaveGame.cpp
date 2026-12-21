#include "QuibarSaveGame.h"
#include "QuibarSaveSeguro.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Slot nuevo (05-11-2026): los récords anteriores guardaban solo el tiempo y no se pueden comparar por puntaje.
	const TCHAR* SlotRecords = TEXT("Quibar_Records_v2");

	// A es mejor que B: más puntos; a igualdad, menos tiempo.
	bool EsMejor(const FRecordData& A, const FRecordData& B)
	{
		return A.Puntos > B.Puntos
			|| (A.Puntos == B.Puntos && A.TiempoSegundos < B.TiempoSegundos);
	}
}

UQuibarSaveGame* UQuibarSaveGame::Cargar()
{
	// Carga segura: un .sav dañado (corte de luz, disco con fallas) cerraba el juego al arrancar; ahora se aparta y se
	// restaura la copia del último archivo bueno, o se parte con la tabla vacía.
	if (UQuibarSaveGame* Existente = Cast<UQuibarSaveGame>(QuibarSaveSeguro::Cargar(SlotRecords)))
	{
		return Existente;
	}
	return Cast<UQuibarSaveGame>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
}

int32 UQuibarSaveGame::GuardarRecord(const FRecordData& Nuevo)
{
	UQuibarSaveGame* Datos = Cargar();

	// Posición dentro de los récords del mismo nivel (la lista global se mantiene ordenada).
	int32 Puesto = 1;
	int32 Idx = 0;
	for (; Idx < Datos->Records.Num(); ++Idx)
	{
		if (Datos->Records[Idx].Nivel != Nuevo.Nivel)
		{
			continue;
		}
		if (EsMejor(Nuevo, Datos->Records[Idx]))
		{
			break;
		}
		++Puesto;
	}
	if (Puesto > MaxRecords)
	{
		return 0;
	}

	FRecordData Copia = Nuevo;
	if (Copia.Fecha.GetTicks() == 0)
	{
		Copia.Fecha = FDateTime::Now();
	}
	Datos->Records.Insert(Copia, Idx);

	// Máximo 5 por nivel: se descartan los que quedan fuera.
	int32 Contados = 0;
	for (int32 i = 0; i < Datos->Records.Num();)
	{
		if (Datos->Records[i].Nivel == Nuevo.Nivel && ++Contados > MaxRecords)
		{
			Datos->Records.RemoveAt(i);
		}
		else
		{
			++i;
		}
	}

	QuibarSaveSeguro::Guardar(Datos, SlotRecords);
	return Puesto;
}

TArray<FRecordData> UQuibarSaveGame::ObtenerTopRecords(const FString& Nivel)
{
	TArray<FRecordData> Lista;
	for (const FRecordData& R : Cargar()->Records)
	{
		if (Nivel.IsEmpty() || R.Nivel == Nivel)
		{
			Lista.Add(R);
		}
	}
	Lista.Sort(EsMejor);
	if (Lista.Num() > MaxRecords)
	{
		Lista.SetNum(MaxRecords);
	}
	return Lista;
}

FText UQuibarSaveGame::FormatearTiempo(float Segundos)
{
	const int32 Total = FMath::Max(0, FMath::RoundToInt(Segundos));
	return FText::FromString(FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60));
}

void UQuibarSaveGame::BorrarRecords()
{
	QuibarSaveSeguro::Borrar(SlotRecords);
}
