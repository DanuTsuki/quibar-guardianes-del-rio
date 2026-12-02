#include "QuibarHudNivel3.h"
#include "QuibarUiPack.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/Pawn.h"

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
