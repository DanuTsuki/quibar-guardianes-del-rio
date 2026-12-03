#include "QuibarFinNivel3Widget.h"
#include "QuibarUiPack.h"

UTexture2D* UQuibarFinNivel3Widget::IconoLatas() const
{
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	return P->Ramita ? P->Ramita.Get() : P->Pina.Get();
}
