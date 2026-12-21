#pragma once

#include "CoreMinimal.h"

class USaveGame;

/**
 * Guardado y carga de SaveGame a prueba de archivos dañados (corte de luz, disco con fallas, archivo borrado a medias).
 *
 * Motivo (21-12-2026): con un .sav lleno de basura, LoadGameFromSlot hace que el motor se cierre al arrancar
 * («FName's 1023 max length exceeded»), y el kiosco no volvería a abrir. Aquí el archivo se valida ANTES de dárselo al motor.
 *
 * Qué hace:
 *  - Guardar: guarda con SaveGameToSlot, escribe una suma de control (.crc) y deja una copia del último archivo bueno (.bak).
 *  - Cargar: si el archivo no tiene el encabezado de Unreal («GVAS»), está truncado o su suma no coincide, lo aparta
 *    como .corrupto y restaura la copia; si tampoco hay copia buena, devuelve nullptr (el llamador crea un slot vacío).
 */
namespace QuibarSaveSeguro
{
	/** Slot cargado, o nullptr si no hay un archivo bueno. */
	USaveGame* Cargar(const FString& Slot);

	/** Guarda el slot y actualiza su suma de control y su copia de respaldo. */
	bool Guardar(USaveGame* Datos, const FString& Slot);

	/** Borra el slot y todas sus copias (para el reinicio de tablas que hace el personal). */
	void Borrar(const FString& Slot);

	/** Solo para pruebas: ¿el archivo del slot pasa la validación? */
	bool EsArchivoValido(const FString& Slot);
}
