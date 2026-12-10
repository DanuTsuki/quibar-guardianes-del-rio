#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"

/** Funciones para armar interfaz por código con el pack de arte (HUD y pantalla de fin de nivel). */
namespace QuibarUi
{
	inline const FLinearColor Crema(1.f, 0.95f, 0.78f, 1.f);
	inline const FLinearColor Dorado(1.f, 0.82f, 0.2f, 1.f);
	inline const FLinearColor Blanco(1.f, 1.f, 1.f, 1.f);
	inline const FLinearColor Verde(0.5f, 1.f, 0.5f, 1.f);
	inline const FLinearColor Rojo(1.f, 0.3f, 0.25f, 1.f);
	inline const FLinearColor Contorno(0.16f, 0.07f, 0.02f, 1.f);

	/** Texto en negrita con contorno marrón y sombra, como en las referencias. */
	inline UTextBlock* Texto(UWidgetTree* Arbol, const FString& Contenido, int32 Tamano, const FLinearColor& Color,
		ETextJustify::Type Justificacion = ETextJustify::Center)
	{
		UTextBlock* T = Arbol->ConstructWidget<UTextBlock>();
		T->SetText(FText::FromString(Contenido));
		T->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Fuente = T->Font;
		Fuente.Size = Tamano;
		Fuente.TypefaceFontName = TEXT("Bold");
		Fuente.OutlineSettings.OutlineSize = FMath::Max(2, Tamano / 14);
		Fuente.OutlineSettings.OutlineColor = Contorno;
		T->SetFont(Fuente);
		T->SetJustification(Justificacion);
		T->SetShadowOffset(FVector2D(2.f, 3.f));
		T->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		return T;
	}

	inline UImage* Imagen(UWidgetTree* Arbol, UTexture2D* Textura)
	{
		UImage* I = Arbol->ConstructWidget<UImage>();
		if (Textura)
		{
			I->SetBrushFromTexture(Textura);
		}
		return I;
	}

	/** Imagen con tamaño fijo (la textura se estira a ese tamaño). */
	inline USizeBox* ImagenTam(UWidgetTree* Arbol, UTexture2D* Textura, float Ancho, float Alto, UImage** SalidaImagen = nullptr)
	{
		USizeBox* Caja = Arbol->ConstructWidget<USizeBox>();
		Caja->SetWidthOverride(Ancho);
		Caja->SetHeightOverride(Alto);
		UImage* I = Imagen(Arbol, Textura);
		Caja->AddChild(I);
		if (SalidaImagen)
		{
			*SalidaImagen = I;
		}
		return Caja;
	}

	/** Convierte la imagen en un marco de 9 trozos (los bordes no se deforman al estirar). Margen en fracción de la textura (0..0.5). */
	inline void Marco9(UImage* I, UTexture2D* Textura, const FMargin& Margen)
	{
		if (!Textura)
		{
			return;
		}
		FSlateBrush B;
		B.SetResourceObject(Textura);
		B.ImageSize = FVector2D(Textura->GetSizeX(), Textura->GetSizeY());
		B.DrawAs = ESlateBrushDrawType::Box;
		B.Margin = Margen;
		I->SetBrush(B);
	}

	/** Panel de color con esquinas redondeadas y borde opcional. */
	inline UBorder* Panel(UWidgetTree* Arbol, const FLinearColor& Color, float Radio, const FLinearColor& ColorBorde = FLinearColor::Transparent, float GrosorBorde = 0.f)
	{
		UBorder* B = Arbol->ConstructWidget<UBorder>();
		FSlateBrush Fondo;
		Fondo.DrawAs = ESlateBrushDrawType::RoundedBox;
		Fondo.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Fondo.OutlineSettings.CornerRadii = FVector4(Radio, Radio, Radio, Radio);
		if (GrosorBorde > 0.f)
		{
			Fondo.OutlineSettings.Color = FSlateColor(ColorBorde);
			Fondo.OutlineSettings.Width = GrosorBorde;
		}
		B->SetBrush(Fondo);
		B->SetBrushColor(Color);
		return B;
	}

	/** Añade un hijo a un Overlay con alineación y margen. */
	inline UOverlaySlot* EnOverlay(UOverlay* Ov, UWidget* Hijo, EHorizontalAlignment H = HAlign_Center,
		EVerticalAlignment V = VAlign_Center, const FMargin& Margen = FMargin(0.f))
	{
		UOverlaySlot* S = Ov->AddChildToOverlay(Hijo);
		S->SetHorizontalAlignment(H);
		S->SetVerticalAlignment(V);
		S->SetPadding(Margen);
		return S;
	}

	/** Caja fija de Ancho x Alto con `Hijo` dentro: si no cabe se achica (nunca se agranda). Para textos que no deben salirse de su marco. */
	inline USizeBox* Encajar(UWidgetTree* Arbol, UWidget* Hijo, float Ancho, float Alto, EHorizontalAlignment H = HAlign_Center)
	{
		UScaleBox* Escala = Arbol->ConstructWidget<UScaleBox>();
		Escala->SetStretch(EStretch::ScaleToFit);
		Escala->SetStretchDirection(EStretchDirection::DownOnly);
		if (UScaleBoxSlot* S = Cast<UScaleBoxSlot>(Escala->AddChild(Hijo)))
		{
			S->SetHorizontalAlignment(H);
			S->SetVerticalAlignment(VAlign_Center);
		}
		USizeBox* Caja = Arbol->ConstructWidget<USizeBox>();
		Caja->SetWidthOverride(Ancho);
		Caja->SetHeightOverride(Alto);
		Caja->AddChild(Escala);
		return Caja;
	}

	/** Envuelve `Hijo` en una escala fija (achica o agranda todo el bloque, con su diseño interno intacto). */
	inline UScaleBox* Escalado(UWidgetTree* Arbol, UWidget* Hijo, float Factor)
	{
		UScaleBox* Escala = Arbol->ConstructWidget<UScaleBox>();
		Escala->SetStretch(EStretch::UserSpecified);
		Escala->SetUserSpecifiedScale(Factor);
		Escala->AddChild(Hijo);
		return Escala;
	}
}
