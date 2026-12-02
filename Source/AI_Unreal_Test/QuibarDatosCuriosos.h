#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** Un dato curioso para las pantallas de carga (viene de Datos_curiosos_Angostura_ampliado.docx). */
struct FQuibarDatoCurioso
{
	int32 Nivel;				// 1..3: nivel al que pertenece
	const TCHAR* Id;			// "1.01"
	const TCHAR* Nombre;		// "Treile"
	const TCHAR* Cientifico;	// "Vanellus chilensis"
	const TCHAR* Texto;			// el dato, escrito para niños
	int32 Foto;					// 1..28: /Game/Quibar/DatosCuriosos/T_Dato_XX
	const TCHAR* Credito;		// autor · fuente de la foto
};

/**
 * Banco de datos curiosos de las pantallas de carga y selector aleatorio sin repetición.
 *
 * Regla (pedido del 25-11-2026): al azar, pero sin repetir un dato mientras la sesión de juego siga en curso; cuando la
 * sesión termina (ganó, perdió, inactividad -> el kiosco vuelve al selector) se llama NuevaSesion() y ya pueden salir otra
 * vez los que habían salido. Los datos se eligen del nivel al que se va (o del actual); en el selector sale cualquiera.
 * El estado es estático: sobrevive al cambio de mapa.
 */
namespace QuibarDatosCuriosos
{
	int32 Cantidad();
	const FQuibarDatoCurioso& Dato(int32 Indice);

	/** Nivel (1..3) deducido del nombre del mapa ("lvl2", "/Game/lvl3"...); 0 si no es un nivel (selector). */
	int32 NivelDeMapa(const FString& NombreMapa);

	/** Elige un dato al azar entre los que no han salido en esta sesión (Nivel 0 = de cualquier nivel) y lo marca como visto. */
	int32 Elegir(int32 Nivel);

	/** Igual que Elegir(), pero lo deja guardado para que la pantalla de carga del mapa siguiente muestre el mismo dato. */
	int32 ElegirPendiente(int32 Nivel);

	/** Devuelve (y olvida) el dato dejado por ElegirPendiente(); -1 si no había. */
	int32 TomarPendiente();

	/** Empieza una sesión nueva: todos los datos vuelven a poder salir. */
	void NuevaSesion();

	/** Foto del dato (null si no existe). */
	UTexture2D* CargarFoto(int32 Indice);
}
