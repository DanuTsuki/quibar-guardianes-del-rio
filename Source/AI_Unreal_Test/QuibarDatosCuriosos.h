#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/**
 * Un dato curioso de las pantallas de carga: texto, especie y su imagen.
 * Viene de Contenidos/contenidos_educativos.json (editable por el personal) o, si falta o está roto, del banco
 * interno generado desde Datos_curiosos_Angostura_ampliado.docx (QuibarDatosCuriososDatos.inl).
 */
struct FQuibarDatoCurioso
{
	int32 Nivel = 0;		// 1..3: nivel al que pertenece
	FString Id;				// "1.01"
	FString Nombre;			// "Treile"
	FString Cientifico;		// "Vanellus chilensis"
	FString Texto;			// el dato, escrito para niños
	FString Imagen;			// ruta absoluta de la imagen externa (vacía = sin archivo)
	int32 Foto = 0;			// 1..28: foto interna /Game/Quibar/DatosCuriosos/T_Dato_XX (respaldo; 0 = ninguna)
	FString Credito;		// autor · fuente de la imagen
};

/**
 * Banco de datos curiosos de las pantallas de carga y selector aleatorio sin repetición.
 *
 * Regla (pedido del 25-11-2026): al azar, pero sin repetir un dato mientras la sesión de juego siga en curso; cuando la
 * sesión termina (ganó, perdió, inactividad -> el kiosco vuelve al selector) se llama NuevaSesion() y ya pueden salir otra
 * vez los que habían salido. Los datos se eligen del nivel al que se va (o del actual); en el selector sale cualquiera.
 * El estado es estático: sobrevive al cambio de mapa.
 *
 * Contenidos editables (08-12-2026): el banco se lee de "Contenidos/contenidos_educativos.json" junto al ejecutable
 * (o en la carpeta del proyecto). Cada dato lleva su imagen (jpg/png en Contenidos/imagenes). Se relee al empezar
 * cada sesión si el archivo cambió; el resultado de la última lectura queda en Contenidos/registro_contenidos.txt.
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

	/** Empieza una sesión nueva: todos los datos vuelven a poder salir (y se relee el JSON si cambió). */
	void NuevaSesion();

	/** Imagen del dato: el archivo externo o, si no se puede leer, la foto interna (null si no hay ninguna). */
	UTexture2D* CargarFoto(int32 Indice);

	/** Carpeta Contenidos en uso (vacía si no existe ninguna). */
	FString CarpetaContenidos();
}
