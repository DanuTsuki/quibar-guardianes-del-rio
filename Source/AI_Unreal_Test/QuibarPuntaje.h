#pragma once

#include "CoreMinimal.h"
#include "QuibarFinNivelWidget.h"
#include "QuibarSelectorController.h"

/**
 * Reglas de puntaje (05-11-2026). Una sola fuente para el nivel 1 y el 2.
 *
 *  Puntos base = objetos recogidos + bono de rapidez.
 *  Bono de rapidez = segundos que se ganaron sobre el TIEMPO DE REFERENCIA (el límite de Normal), no sobre el límite propio.
 *      Así dos jugadores que terminan en el mismo tiempo reciben el mismo bono sin importar la dificultad:
 *      Fácil ya no gana más por tener más tiempo.
 *  Total = Puntos base x multiplicador de dificultad (Fácil x1, Normal x1,25, Difícil x1,5).
 *      Con la misma partida, Difícil siempre da más puntos que Normal y Fácil.
 *  La tabla de posiciones se ordena por Total (desempata el menor tiempo).
 */
namespace QuibarPuntaje
{
	inline float Multiplicador(int32 Dificultad)
	{
		static const float Factores[3] = { 1.0f, 1.25f, 1.5f };
		return Factores[FMath::Clamp(Dificultad, 0, 2)];
	}

	inline FString NombreDificultad(int32 Dificultad)
	{
		static const TCHAR* Nombres[3] = { TEXT("Fácil"), TEXT("Normal"), TEXT("Difícil") };
		return Nombres[FMath::Clamp(Dificultad, 0, 2)];
	}

	/**
	 * Completa dificultad, bono y total de un resumen que ya trae TiempoSegundos (tiempo real de carrera) y los puntos por objeto.
	 * TiempoReferencia: límite de la dificultad Normal del nivel. PuntosPorSegundo: valor de cada segundo ganado sobre la referencia.
	 */
	inline void Completar(FQuibarResumenFin& R, float TiempoReferencia, int32 PuntosPorSegundo)
	{
		R.Dificultad = FMath::Clamp(AQuibarSelectorController::DificultadElegida, 0, 2);
		R.Multiplicador = Multiplicador(R.Dificultad);
		R.SegundosRestantes = FMath::Max(0, FMath::FloorToInt(TiempoReferencia - R.TiempoSegundos));
		R.BonoTiempo = R.SegundosRestantes * PuntosPorSegundo;
		R.PuntosBase = R.PuntosPinas + R.PuntosLatas + R.BonoTiempo;
		R.Total = FMath::RoundToInt(R.PuntosBase * R.Multiplicador);
	}
}
