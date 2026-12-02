#include "QuibarFundidoWidget.h"

#include "QuibarDatosCuriosos.h"
#include "QuibarPantallaCargaWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Kismet/GameplayStatics.h"

void UQuibarFundidoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarFundidoWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}
	UOverlay* Raiz = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Raiz;

	Velo = WidgetTree->ConstructWidget<UBorder>();
	Velo->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	Velo->SetVisibility(ESlateVisibility::Visible); // bloquea los clics mientras dura el fundido
	UOverlaySlot* SlotVelo = Raiz->AddChildToOverlay(Velo);
	SlotVelo->SetHorizontalAlignment(HAlign_Fill);
	SlotVelo->SetVerticalAlignment(VAlign_Fill);

	// Pantalla de carga completa; aparece sobre el negro (opacidad según el fundido).
	Pantalla = WidgetTree->ConstructWidget<UQuibarPantallaCargaWidget>();
	Pantalla->SetRenderOpacity(0.f);
	Pantalla->SetVisibility(ESlateVisibility::HitTestInvisible);
	UOverlaySlot* SlotPantalla = Raiz->AddChildToOverlay(Pantalla);
	SlotPantalla->SetHorizontalAlignment(HAlign_Fill);
	SlotPantalla->SetVerticalAlignment(VAlign_Fill);
}

void UQuibarFundidoWidget::SetMensaje(const FText& Mensaje)
{
	Titulo = FText::FromString(Mensaje.ToString().ToUpper());
}

void UQuibarFundidoWidget::NuevoDato(float Segundos)
{
	// Dato del nivel actual que no haya salido todavía en esta sesión (ver QuibarDatosCuriosos).
	const int32 Nivel = QuibarDatosCuriosos::NivelDeMapa(UGameplayStatics::GetCurrentLevelName(this, true));
	SegundosCarga = FMath::Max(Segundos, 0.5f);
	bProgresoIniciado = false;
	if (Pantalla)
	{
		Pantalla->Preparar(Nivel, QuibarDatosCuriosos::Elegir(Nivel), Titulo);
		Pantalla->PonerProgreso(0.f);
	}
}

void UQuibarFundidoWidget::IrANegro(float Duracion)
{
	AlfaObjetivo = 1.f;
	VelocidadAlfa = 1.f / FMath::Max(Duracion, 0.01f);
}

void UQuibarFundidoWidget::IrATransparente(float Duracion)
{
	AlfaObjetivo = 0.f;
	VelocidadAlfa = 1.f / FMath::Max(Duracion, 0.01f);
}

void UQuibarFundidoWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	Alfa = FMath::FInterpConstantTo(Alfa, AlfaObjetivo, Dt, VelocidadAlfa);
	if (Velo)
	{
		Velo->SetBrushColor(FLinearColor(0.f, 0.02f, 0.05f, Alfa));
		Velo->SetVisibility(Alfa > 0.001f ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	}
	if (Pantalla)
	{
		Pantalla->SetRenderOpacity(bMostrarCargando ? FMath::Clamp((Alfa - 0.5f) / 0.5f, 0.f, 1.f) : 0.f);
		// La barra empieza a llenarse cuando la pantalla ya está casi opaca y se reinicia al abrirse.
		if (!bProgresoIniciado && Alfa >= 0.95f)
		{
			bProgresoIniciado = true;
			Pantalla->IniciarProgreso(0.f, 1.f, SegundosCarga);
		}
		else if (bProgresoIniciado && Alfa <= 0.02f)
		{
			bProgresoIniciado = false;
		}
	}
}
