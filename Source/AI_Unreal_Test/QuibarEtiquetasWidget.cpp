#include "QuibarEtiquetasWidget.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "QuibarCriatura.h"
#include "QuibarPezEsqueletico.h"
#include "Styling/CoreStyle.h"

void UQuibarEtiquetasWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PoblarCache(GetWorld());
}

void UQuibarEtiquetasWidget::PoblarCache(UWorld* Mundo) const
{
	CriaturasCache.Reset();
	PecesCache.Reset();
	if (!Mundo)
	{
		return;
	}
	for (TActorIterator<AQuibarCriatura> It(Mundo); It; ++It)
	{
		CriaturasCache.Add(*It);
	}
	for (TActorIterator<AQuibarPezEsqueletico> It(Mundo); It; ++It)
	{
		PecesCache.Add(*It);
	}
	bCachePoblado = true;
}

int32 UQuibarEtiquetasWidget::NativePaint(const FPaintArgs& Args, const FGeometry& Geometria, const FSlateRect& Recorte,
	FSlateWindowElementList& Elementos, int32 Capa, const FWidgetStyle& Estilo, bool bPadreActivo) const
{
	Capa = Super::NativePaint(Args, Geometria, Recorte, Elementos, Capa, Estilo, bPadreActivo);

	APlayerController* PC = GetOwningPlayer();
	UWorld* Mundo = GetWorld();
	if (!PC || !Mundo || !FSlateApplication::IsInitialized())
	{
		return Capa;
	}
	if (!bCachePoblado)
	{
		PoblarCache(Mundo);
	}
	if (CriaturasCache.IsEmpty() && PecesCache.IsEmpty())
	{
		return Capa;
	}
	const TSharedRef<FSlateFontMeasure> Medidor = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

	FSlateFontInfo Fuente = FCoreStyle::GetDefaultFontStyle("Bold", TamanoLetra);
	Fuente.OutlineSettings.OutlineSize = FMath::Max(2, TamanoLetra / 9);
	Fuente.OutlineSettings.OutlineColor = FLinearColor(0.02f, 0.03f, 0.08f, 1.f);

	auto Dibujar = [&](const FText& Texto, const FColor& Color, const FVector& Punto, float Distancia)
	{
		if (DistanciaMaxima > 0.f && Distancia > DistanciaMaxima)
		{
			return;
		}
		FVector2D Pos;
		if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Punto, Pos, false))
		{
			return;
		}
		const FVector2f Tam = Medidor->Measure(Texto, Fuente);
		// Centrado sobre el punto, con la base de las letras justo encima.
		const FVector2f Origen(static_cast<float>(Pos.X) - Tam.X * 0.5f, static_cast<float>(Pos.Y) - Tam.Y);
		FSlateDrawElement::MakeText(Elementos, Capa + 1,
			Geometria.ToPaintGeometry(Tam, FSlateLayoutTransform(Origen)),
			Texto, Fuente, ESlateDrawEffect::None, FLinearColor::FromSRGBColor(Color));
	};

	for (const TWeakObjectPtr<AQuibarCriatura>& WeakCriatura : CriaturasCache)
	{
		const AQuibarCriatura* Criatura = WeakCriatura.Get();
		if (!Criatura)
		{
			continue;
		}
		FText Texto;
		FColor Color;
		FVector Punto;
		float Distancia = 0.f;
		if (Criatura->ObtenerCartel(Texto, Color, Punto, Distancia))
		{
			Dibujar(Texto, Color, Punto, Distancia);
		}
	}
	for (const TWeakObjectPtr<AQuibarPezEsqueletico>& WeakPez : PecesCache)
	{
		const AQuibarPezEsqueletico* Pez = WeakPez.Get();
		if (!Pez)
		{
			continue;
		}
		FText Texto;
		FColor Color;
		FVector Punto;
		float Distancia = 0.f;
		if (Pez->ObtenerCartel(Texto, Color, Punto, Distancia))
		{
			Dibujar(Texto, Color, Punto, Distancia);
		}
	}
	return Capa + 1;
}
