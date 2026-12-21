#include "QuibarSaveSeguro.h"

#include "GameFramework/SaveGame.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogQuibarSave, Log, All);

namespace
{
	/** Misma ruta que usa el motor: <Saved>/SaveGames/<Slot>.sav */
	FString RutaSlot(const FString& Slot)
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (Slot + TEXT(".sav"));
	}

	FString RutaCrc(const FString& Archivo) { return Archivo + TEXT(".crc"); }

	/** Encabezado de Unreal, tamaño mínimo y, si hay suma de control, que coincida. */
	bool ArchivoBueno(const FString& Archivo)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Archivo) || Bytes.Num() < 32)
		{
			return false;
		}
		if (Bytes[0] != 'G' || Bytes[1] != 'V' || Bytes[2] != 'A' || Bytes[3] != 'S')
		{
			return false;
		}
		FString Texto;
		if (FFileHelper::LoadFileToString(Texto, *RutaCrc(Archivo)))
		{
			const uint32 Esperada = static_cast<uint32>(FCString::Strtoui64(*Texto.TrimStartAndEnd(), nullptr, 10));
			return Esperada == FCrc::MemCrc32(Bytes.GetData(), Bytes.Num());
		}
		return true; // archivo de una versión anterior (sin suma): basta con el encabezado
	}

	void EscribirCrc(const FString& Archivo)
	{
		TArray<uint8> Bytes;
		if (FFileHelper::LoadFileToArray(Bytes, *Archivo) && Bytes.Num() >= 32)
		{
			const FString Crc = FString::Printf(TEXT("%u"), FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()));
			FFileHelper::SaveStringToFile(Crc, *RutaCrc(Archivo));
		}
	}

	void Apartar(const FString& Archivo)
	{
		IFileManager& FM = IFileManager::Get();
		FM.Move(*(Archivo + TEXT(".corrupto")), *Archivo, true, true);
		FM.Delete(*RutaCrc(Archivo), false, true, true);
	}
}

bool QuibarSaveSeguro::EsArchivoValido(const FString& Slot)
{
	return ArchivoBueno(RutaSlot(Slot));
}

USaveGame* QuibarSaveSeguro::Cargar(const FString& Slot)
{
	IFileManager& FM = IFileManager::Get();
	const FString Principal = RutaSlot(Slot);
	const FString Copia = Principal + TEXT(".bak");

	if (FM.FileExists(*Principal))
	{
		if (ArchivoBueno(Principal))
		{
			return UGameplayStatics::LoadGameFromSlot(Slot, 0);
		}
		UE_LOG(LogQuibarSave, Warning, TEXT("Slot '%s': archivo dañado; se aparta como .corrupto"), *Slot);
		Apartar(Principal);
	}

	if (FM.FileExists(*Copia) && ArchivoBueno(Copia))
	{
		FM.Copy(*Principal, *Copia, true, true);
		EscribirCrc(Principal);
		UE_LOG(LogQuibarSave, Warning, TEXT("Slot '%s': restaurado desde la copia de respaldo"), *Slot);
		return UGameplayStatics::LoadGameFromSlot(Slot, 0);
	}
	return nullptr;
}

bool QuibarSaveSeguro::Guardar(USaveGame* Datos, const FString& Slot)
{
	if (!Datos || !UGameplayStatics::SaveGameToSlot(Datos, Slot, 0))
	{
		return false;
	}
	const FString Principal = RutaSlot(Slot);
	if (FPaths::FileExists(Principal))
	{
		EscribirCrc(Principal);
		if (ArchivoBueno(Principal)) // solo se copia un archivo que acaba de quedar bien
		{
			IFileManager& FM = IFileManager::Get();
			FM.Copy(*(Principal + TEXT(".bak")), *Principal, true, true);
			EscribirCrc(Principal + TEXT(".bak"));
		}
	}
	return true;
}

void QuibarSaveSeguro::Borrar(const FString& Slot)
{
	UGameplayStatics::DeleteGameInSlot(Slot, 0);
	IFileManager& FM = IFileManager::Get();
	const FString Principal = RutaSlot(Slot);
	for (const TCHAR* Sufijo : { TEXT(".crc"), TEXT(".bak"), TEXT(".bak.crc"), TEXT(".corrupto") })
	{
		FM.Delete(*(Principal + Sufijo), false, true, true);
	}
}
