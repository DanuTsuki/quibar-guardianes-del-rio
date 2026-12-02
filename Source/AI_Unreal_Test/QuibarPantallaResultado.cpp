#include "QuibarPantallaResultado.h"
#include "Components/TextBlock.h"

void UQuibarPantallaResultado::MostrarResultado(const FRecordData& Datos, int32 Posicion)
{
	if (Txt_Tiempo) { Txt_Tiempo->SetText(UQuibarSaveGame::FormatearTiempo(Datos.TiempoSegundos)); }
	if (Txt_Pinas) { Txt_Pinas->SetText(FText::AsNumber(Datos.Pinas)); }
	if (Txt_Basura) { Txt_Basura->SetText(FText::AsNumber(Datos.Basura)); }
	if (Txt_Posicion)
	{
		Txt_Posicion->SetText(Posicion > 0
			? FText::FromString(FString::Printf(TEXT("Puesto %d"), Posicion))
			: FText::GetEmpty());
	}
}
