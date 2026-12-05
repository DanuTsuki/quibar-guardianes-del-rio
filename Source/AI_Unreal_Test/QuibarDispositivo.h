#pragma once

#include "CoreMinimal.h"

class UTexture2D;

/** Familia del último dispositivo con el que se jugó (decide qué glifos de botones se muestran). */
enum class EQuibarDispositivo : uint8
{
	Teclado,
	Xbox,			// XInput (lo lee Unreal) y mandos genéricos sin familia conocida
	PlayStation,	// PS3/PS4/PS5 (SDL3, ver QuibarMandos)
	Nintendo		// Switch Pro / Joy-Con (SDL3); usa los glifos de Xbox con A/B en su sitio físico
};

/** Acción de la interfaz cuyo botón se dibuja. */
enum class EQuibarAccionUi : uint8
{
	Aceptar,	// Espacio / Enter · A · X (PlayStation)
	Volver,		// Esc · B · círculo (PlayStation)
	Mover		// Flechas · cruceta (Xbox) · palanca izquierda (PlayStation)
};

/**
 * Detecta el dispositivo con el que se está jugando: un procesador de entrada de Slate mira cada tecla o eje y recuerda si vino
 * del teclado, de un mando XInput (Xbox) o de un mando leído por SDL3 (PlayStation, Nintendo...). Al arrancar, sin entrada
 * aún, elige el mando conectado (si hay) o el teclado. Las pantallas consultan `Actual()` cada cuadro y cambian sus glifos.
 */
namespace QuibarDispositivo
{
	/** Registra el procesador de entrada (al arrancar el módulo, cuando Slate ya existe). */
	void Registrar();
	void Quitar();

	EQuibarDispositivo Actual();

	/**
	 * Familia del mando para las barras "tecla / botón del mando": el último mando usado; si se juega con teclado, el mando
	 * conectado (PlayStation si lo lee SDL3) o Xbox por defecto. Nunca devuelve Teclado.
	 */
	EQuibarDispositivo MandoActual();

	/** Contador que sube cada vez que cambia el dispositivo (para refrescar sin comparar cada cuadro). */
	uint32 Version();

	/** Lo llama QuibarMandos al abrir un mando SDL3: asocia su identificador de dispositivo con su familia. */
	void RegistrarMandoSdl(int32 IdDispositivo, EQuibarDispositivo Familia);
	void QuitarMandoSdl(int32 IdDispositivo);

	/** Textura del glifo de una acción para un dispositivo (nullptr si falta) y su tamaño de diseño en px. */
	UTexture2D* Glifo(EQuibarAccionUi Accion, EQuibarDispositivo Dispositivo, FVector2D& OutTamano);

	/** Texto corto de la acción para el dispositivo (p. ej. "ESPACIO", "botón A", "botón X"). */
	FString Nombre(EQuibarAccionUi Accion, EQuibarDispositivo Dispositivo);
}
