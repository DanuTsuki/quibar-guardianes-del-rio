#pragma once

#include "CoreMinimal.h"

/**
 * Mandos que Unreal no lee por si solo (PS4, PS5, Switch y genericos reconocidos por SDL3).
 * Los mandos XInput (Xbox, o PS3 con DsHidMini) los sigue leyendo Unreal y aqui se ignoran.
 * Entrega las teclas Gamepad_* estandar, asi que el resto del juego no cambia.
 */
namespace QuibarMandos
{
	/** Registra el dispositivo de entrada; llamar al arrancar el modulo. */
	void Registrar();

	/** Quita el registro; llamar al cerrar el modulo. */
	void Quitar();
}
