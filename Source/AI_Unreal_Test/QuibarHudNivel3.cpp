#include "QuibarHudNivel3.h"
#include "QuibarUiPack.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "QuibarFinalNido.h"

void UQuibarHudNivel3Widget::CrearContadores(UHorizontalBox* Fila, const UQuibarUiPack* P)
{
	// Solo ramitas (Elementos); si falta el ícono nuevo usa la piña para no dejar el hueco vacío.
	AgregarContador(Fila, P->Ramita ? P->Ramita.Get() : P->Pina.Get(), 96.f, 96.f, TxtPinas, CajaPinas);
}

UTexture2D* UQuibarHudNivel3Widget::IconoMeta(const UQuibarUiPack* P) const
{
	return P->Pajarera ? P->Pajarera.Get() : P->Tarro.Get();
}

bool UQuibarHudNivel3Widget::ProgresoPropio(float& Salida)
{
	// Inicio y fin reales del mapa: el PlayerStart y el nido final (AQuibarFinalNido). YInicio/YFin quedan solo de respaldo,
	// porque al cambiar el mapa (v5) los valores fijos dejaban la barra empezando a la mitad.
	if (!bExtremosLeidos && GetWorld())
	{
		bExtremosLeidos = true;
		if (TActorIterator<APlayerStart> It(GetWorld()); It)
		{
			YInicio = It->GetActorLocation().Y;
		}
		if (TActorIterator<AQuibarFinalNido> It(GetWorld()); It)
		{
			YFin = It->GetActorLocation().Y;
		}
	}
	const APawn* Jugador = GetOwningPlayerPawn();
	if (!Jugador || FMath::IsNearlyEqual(YInicio, YFin))
	{
		return false;
	}
	Salida = FMath::Clamp((YInicio - Jugador->GetActorLocation().Y) / (YInicio - YFin), 0.f, 1.f);
	return true;
}

AQuibarPlayerControllerNivel3::AQuibarPlayerControllerNivel3()
{
	HudClass = UQuibarHudNivel3Widget::StaticClass();
}
