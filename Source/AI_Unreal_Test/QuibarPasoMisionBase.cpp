#include "QuibarPasoMisionBase.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"

void UQuibarPasoMisionBase::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (Txt_Numero) { Txt_Numero->SetText(FText::AsNumber(NumeroPaso)); }
	if (Txt_Verbo) { Txt_Verbo->SetText(TextoVerbo); }
	if (Txt_Detalle) { Txt_Detalle->SetText(TextoDetalle); }
	if (Img_Icono && BrushIcono.GetResourceObject())
	{
		Img_Icono->SetBrush(BrushIcono);
	}
}
