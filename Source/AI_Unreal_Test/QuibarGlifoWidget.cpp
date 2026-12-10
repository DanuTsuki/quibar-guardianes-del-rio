#include "QuibarGlifoWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"
#include "QuibarUiPack.h"

UQuibarGlifoWidget* UQuibarGlifoWidget::Crear(UWidgetTree* Arbol, EQuibarAccionUi Accion, float Escala, bool bSoloMando, bool bTeclasMadera)
{
	if (!Arbol)
	{
		return nullptr;
	}
	UQuibarGlifoWidget* G = Arbol->ConstructWidget<UQuibarGlifoWidget>(UQuibarGlifoWidget::StaticClass());
	if (G)
	{
		G->Accion = Accion;
		G->Escala = Escala;
		G->bSoloMando = bSoloMando;
		G->bTeclasMadera = bTeclasMadera;
		G->VersionMostrada = 0;
		G->Refrescar();
	}
	return G;
}

void UQuibarGlifoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		Caja = WidgetTree->ConstructWidget<USizeBox>();
		Imagen = WidgetTree->ConstructWidget<UImage>();
		Caja->AddChild(Imagen);
		WidgetTree->RootWidget = Caja;
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Refrescar();
}

void UQuibarGlifoWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (QuibarDispositivo::Version() != VersionMostrada)
	{
		Refrescar();
	}
}

void UQuibarGlifoWidget::Refrescar()
{
	if (!Caja || !Imagen)
	{
		return;
	}
	VersionMostrada = QuibarDispositivo::Version();
	FVector2D Tam(40.f, 40.f);
	const EQuibarDispositivo Disp = bSoloMando ? QuibarDispositivo::MandoActual() : QuibarDispositivo::Actual();
	UTexture2D* Tex = QuibarDispositivo::Glifo(Accion, Disp, Tam);
	if (bTeclasMadera && Disp == EQuibarDispositivo::Teclado)
	{
		const UQuibarUiPack* P = UQuibarUiPack::Get();
		UTexture2D* Madera = Accion == EQuibarAccionUi::Aceptar ? P->TeclaPCEspacio.Get()
			: Accion == EQuibarAccionUi::Volver ? P->TeclaPCEsc.Get() : P->TeclaPCFlechas.Get();
		if (Madera)
		{
			// Mismo alto para todas (la tecla ya trae su relieve); el ancho sale de la proporción de la imagen.
			const float Alto = 60.f;
			Tex = Madera;
			Tam = FVector2D(Alto * Madera->GetSizeX() / FMath::Max(1, Madera->GetSizeY()), Alto);
		}
	}
	Tam *= Escala;
	Caja->SetWidthOverride(Tam.X);
	Caja->SetHeightOverride(Tam.Y);
	if (Tex)
	{
		Imagen->SetBrushFromTexture(Tex, false);
		Imagen->SetDesiredSizeOverride(Tam);
		Imagen->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Imagen->SetVisibility(ESlateVisibility::Hidden);
	}
}
