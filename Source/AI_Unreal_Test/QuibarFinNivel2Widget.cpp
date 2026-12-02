#include "QuibarFinNivel2Widget.h"
#include "QuibarUiPack.h"

UTexture2D* UQuibarFinNivel2Widget::IconoLatas() const
{
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	return P->Barril ? P->Barril.Get() : (P->Vaso ? P->Vaso.Get() : P->Lata.Get());
}
