#include "QuibarSelectorHudBase.h"
#include "QuibarSelectorController.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "QuibarUiPack.h"

void UQuibarSelectorHudBase::NativeConstruct()
{
	Super::NativeConstruct();
	// Arte nuevo del letrero y de las tarjetas de nivel (pack titulo_y_niveles): misma proporción que las texturas del
	// WBP, así que solo se cambia la imagen. Si falta alguna se queda la del Blueprint.
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	if (Img_Banner && P->SelectorBanner)
	{
		Img_Banner->SetBrushFromTexture(P->SelectorBanner, false);
	}
	for (int32 i = 0; i < P->SelectorTarjetas.Num(); ++i)
	{
		if (P->SelectorTarjetas[i])
		{
			if (!TarjetasNivel.IsValidIndex(i))
			{
				TarjetasNivel.SetNum(i + 1);
			}
			TarjetasNivel[i] = P->SelectorTarjetas[i];
		}
	}
	ClaveActual = -1;	// fuerza a poner la tarjeta nueva
}

void UQuibarSelectorHudBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer());
	if (!C)
	{
		return;
	}
	const bool bPanoramica = C->Fase == EFaseSelector::Panoramica;
	const bool bNiveles = C->Fase == EFaseSelector::Niveles;
	if (C->Fase == EFaseSelector::Nombre)
	{
		// Pantalla de nombre: solo el banner; el resto del HUD espera.
		for (UImage* I : { Img_Prompt.Get(), Img_Barra.Get(), Img_Tarjeta.Get() })
		{
			if (I) { I->SetVisibility(ESlateVisibility::Collapsed); }
		}
		ClaveActual = -1;
		return;
	}

	if (Img_Prompt)
	{
		Img_Prompt->SetVisibility(bPanoramica ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Img_Barra)
	{
		Img_Barra->SetVisibility(ESlateVisibility::Collapsed);	// los controles ahora van en UQuibarControlesWidget (arriba a la derecha)
	}
	if (!Img_Tarjeta)
	{
		return;
	}
	if (bPanoramica)
	{
		Img_Tarjeta->SetVisibility(ESlateVisibility::Collapsed);
		ClaveActual = -1;
		return;
	}

	// Qué tarjeta toca: nivel (0..2) o dificultad (10..12).
	const int32 Clave = bNiveles ? C->IndiceNivel : 10 + C->IndiceDificultad;
	if (Clave != ClaveActual)
	{
		ClaveActual = Clave;
		Anim = 0.f;
		const TArray<TObjectPtr<UTexture2D>>& Lista = bNiveles ? TarjetasNivel : TarjetasDificultad;
		const int32 I = bNiveles ? C->IndiceNivel : C->IndiceDificultad;
		if (Lista.IsValidIndex(I) && Lista[I])
		{
			Img_Tarjeta->SetBrushFromTexture(Lista[I], false);
		}
	}
	const bool bJugable = !bNiveles || C->NivelDisponible(C->IndiceNivel);
	Img_Tarjeta->SetColorAndOpacity(bJugable ? FLinearColor::White : ColorNoDisponible);
	Img_Tarjeta->SetVisibility(ESlateVisibility::HitTestInvisible);

	// Entrada suave: aparece desde abajo con un pequeño "pop".
	Anim = FMath::Min(1.f, Anim + InDeltaTime * VelocidadAnimacion);
	const float E = 1.f - FMath::Square(1.f - Anim);
	Img_Tarjeta->SetRenderOpacity(E);
	Img_Tarjeta->SetRenderScale(FVector2D(0.94f + 0.06f * E));
	Img_Tarjeta->SetRenderTranslation(DesplazamientoTarjeta + FVector2D(0.f, 24.f * (1.f - E)));
}
