#include "QuibarLimitesCamara.h"

#include "Components/SceneComponent.h"

AQuibarLimitesCamara::AQuibarLimitesCamara()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

float AQuibarLimitesCamara::AjustarX(float XJugador, float XCamara) const
{
	for (const FQuibarTramoCamara& T : Tramos)
	{
		if (XJugador >= T.XJugadorDesde && XJugador <= T.XJugadorHasta)
		{
			// Si el tramo es más estrecho que la vista, se centra en vez de invertir los límites.
			return T.CamXMin > T.CamXMax ? 0.5f * (T.CamXMin + T.CamXMax) : FMath::Clamp(XCamara, T.CamXMin, T.CamXMax);
		}
	}
	return XCamara;
}
