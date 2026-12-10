#include "QuibarControlesWidget.h"
#include "QuibarGlifoWidget.h"
#include "QuibarSelectorController.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UQuibarControlesWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarControlesWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Fondo = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Fondo;
	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFit);
	USizeBox* Lienzo = WidgetTree->ConstructWidget<USizeBox>();
	Lienzo->SetWidthOverride(1920.f);
	Lienzo->SetHeightOverride(1080.f);
	UCanvasPanel* Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	Lienzo->AddChild(Raiz);
	Escala->AddChild(Lienzo);
	{
		UCanvasPanelSlot* S = Fondo->AddChildToCanvas(Escala);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	// Panel "CONTROLES" (arriba a la derecha, a la altura del panel de mejores puntajes): tres filas glifo + acción.
	// Los glifos cambian solos según el dispositivo en uso (teclado, Xbox, PlayStation), ver UQuibarGlifoWidget.
	UBorder* Placa = QuibarUi::Panel(WidgetTree, FLinearColor(0.10f, 0.05f, 0.02f, 0.82f), 22.f, QuibarUi::Crema, 3.f);
	Placa->SetPadding(FMargin(34.f, 22.f, 34.f, 26.f));
	UVerticalBox* Filas = WidgetTree->ConstructWidget<UVerticalBox>();
	Placa->SetContent(Filas);
	{
		UTextBlock* Titulo = QuibarUi::Texto(WidgetTree, TEXT("CONTROLES"), 34, QuibarUi::Dorado);
		UVerticalBoxSlot* S = Filas->AddChildToVerticalBox(Titulo);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}
	struct FFila { EQuibarAccionUi Accion; const TCHAR* Texto; };
	const FFila Lista[] = {
		{ EQuibarAccionUi::Mover, TEXT("MOVER") },
		{ EQuibarAccionUi::Aceptar, TEXT("ELEGIR") },
		{ EQuibarAccionUi::Volver, TEXT("VOLVER") },
	};
	for (const FFila& F : Lista)
	{
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		// Columna fija para el glifo (la barra espaciadora es más ancha que un botón): los textos quedan alineados.
		USizeBox* Columna = WidgetTree->ConstructWidget<USizeBox>();
		Columna->SetWidthOverride(150.f);
		Columna->SetHeightOverride(64.f);
		UOverlay* Centro = WidgetTree->ConstructWidget<UOverlay>();
		Columna->AddChild(Centro);
		QuibarUi::EnOverlay(Centro, UQuibarGlifoWidget::Crear(WidgetTree, F.Accion, 1.35f), HAlign_Center, VAlign_Center);
		Fila->AddChildToHorizontalBox(Columna)->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* ST = Fila->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, F.Texto, 36, QuibarUi::Crema, ETextJustify::Left));
		ST->SetVerticalAlignment(VAlign_Center);
		ST->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		Filas->AddChildToVerticalBox(Fila)->SetPadding(FMargin(0.f, 6.f));
	}
	// Fila AJUSTES: tecla dibujada como placa con texto (el pack no trae glifo de TAB / Y / triángulo).
	{
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		USizeBox* Columna = WidgetTree->ConstructWidget<USizeBox>();
		Columna->SetWidthOverride(150.f);
		Columna->SetHeightOverride(64.f);
		UOverlay* Centro = WidgetTree->ConstructWidget<UOverlay>();
		Columna->AddChild(Centro);
		UBorder* Tecla = QuibarUi::Panel(WidgetTree, FLinearColor(0.93f, 0.9f, 0.82f, 1.f), 8.f, QuibarUi::Contorno, 2.f);
		Tecla->SetPadding(FMargin(12.f, 2.f));
		Tecla->SetHorizontalAlignment(HAlign_Center);
		Tecla->SetVerticalAlignment(VAlign_Center);
		TeclaAjustes = QuibarUi::Texto(WidgetTree, TEXT("TAB"), 24, QuibarUi::Contorno);
		TeclaAjustes->SetShadowOffset(FVector2D::ZeroVector);
		Tecla->SetContent(TeclaAjustes);
		QuibarUi::EnOverlay(Centro, Tecla, HAlign_Center, VAlign_Center);
		Fila->AddChildToHorizontalBox(Columna)->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* ST = Fila->AddChildToHorizontalBox(QuibarUi::Texto(WidgetTree, TEXT("AJUSTES"), 36, QuibarUi::Crema, ETextJustify::Left));
		ST->SetVerticalAlignment(VAlign_Center);
		ST->SetPadding(FMargin(18.f, 0.f, 0.f, 0.f));
		Filas->AddChildToVerticalBox(Fila)->SetPadding(FMargin(0.f, 6.f));
	}
	Placa->SetRenderTransformPivot(FVector2D(1.f, 0.f));
	Placa->SetRenderOpacity(0.f);
	Placa->SetVisibility(ESlateVisibility::Collapsed);
	Panel = Placa;

	UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Placa);
	S->SetAnchors(FAnchors(1.f, 0.f));
	S->SetAlignment(FVector2D(1.f, 0.f));
	S->SetPosition(FVector2D(-40.f, 150.f));	// misma altura que el panel de mejores puntajes (arriba a la izquierda)
	S->SetAutoSize(true);

	if (UWidget* PC = ConstruirPanelPC())
	{
		PC->SetRenderTransformPivot(FVector2D(1.f, 0.f));
		PC->SetRenderOpacity(0.f);
		PC->SetVisibility(ESlateVisibility::Collapsed);
		PanelPC = PC;
		// A 0,8 (416x400): con 520x500 subía hasta tapar la pecera del letrero de arriba.
		UCanvasPanelSlot* SP = Raiz->AddChildToCanvas(QuibarUi::Escalado(WidgetTree, PC, 0.8f));
		SP->SetAnchors(FAnchors(1.f, 0.f));
		SP->SetAlignment(FVector2D(1.f, 0.f));
		SP->SetPosition(FVector2D(-40.f, 150.f));
		SP->SetAutoSize(true);
	}
}

UWidget* UQuibarControlesWidget::ConstruirPanelPC()
{
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	if (!P || !P->ControlesPC)
	{
		return nullptr;
	}
	// Medidas a la mitad del PNG (1040x1000, ver SourceArt/ControlesPC/componer_panel.py): placa del título centrada en y 41,
	// filas de 86 de alto cada 98 desde y 98; las teclas ya vienen dibujadas en la columna izquierda.
	constexpr float Ancho = 520.f, Alto = 500.f;
	UOverlay* Capas = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(Capas, QuibarUi::ImagenTam(WidgetTree, P->ControlesPC, Ancho, Alto), HAlign_Fill, VAlign_Fill);
	UCanvasPanel* Textos = WidgetTree->ConstructWidget<UCanvasPanel>();
	QuibarUi::EnOverlay(Capas, Textos, HAlign_Fill, VAlign_Fill);

	auto Poner = [&](const TCHAR* Contenido, int32 Tam, const FLinearColor& Color, FVector2D Pos, FVector2D Alineacion, ETextJustify::Type Just, float MaxAncho)
	{
		// Caja fija: si el texto no cabe se achica en vez de salirse de la placa o la fila.
		UTextBlock* T = QuibarUi::Texto(WidgetTree, Contenido, Tam, Color, Just);
		const FVector2D Tam2(MaxAncho, Tam * 1.7f);
		UCanvasPanelSlot* S = Textos->AddChildToCanvas(QuibarUi::Encajar(WidgetTree, T, Tam2.X, Tam2.Y, Just == ETextJustify::Left ? HAlign_Left : HAlign_Center));
		S->SetSize(Tam2);
		S->SetAlignment(Alineacion);
		S->SetPosition(Pos);
	};
	Poner(TEXT("CONTROLES"), 34, QuibarUi::Dorado, FVector2D(Ancho * 0.5f, 41.f), FVector2D(0.5f, 0.5f), ETextJustify::Center, 300.f);
	const TCHAR* Acciones[] = { TEXT("MOVER"), TEXT("ELEGIR"), TEXT("VOLVER"), TEXT("AJUSTES") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Acciones); ++i)
	{
		Poner(Acciones[i], 36, QuibarUi::Blanco, FVector2D(212.f, 98.f + 43.f + i * 98.f), FVector2D(0.f, 0.5f), ETextJustify::Left, 260.f);
	}
	USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>();
	Caja->SetWidthOverride(Ancho);
	Caja->SetHeightOverride(Alto);
	Caja->AddChild(Capas);
	return Caja;
}

void UQuibarControlesWidget::Animar(UWidget* W, float E) const
{
	W->SetVisibility(E <= 0.f ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	W->SetRenderOpacity(E);
	W->SetRenderScale(FVector2D(0.92f + 0.08f * E));
	W->SetRenderTranslation(FVector2D(60.f * (1.f - E), 0.f));
}

void UQuibarControlesWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Panel)
	{
		return;
	}
	const AQuibarSelectorController* C = Cast<AQuibarSelectorController>(GetOwningPlayer());
	const bool bMostrar = C && (C->Fase == EFaseSelector::Niveles || C->Fase == EFaseSelector::Dificultad);
	Visible = FMath::Clamp(Visible + (bMostrar ? 1.f : -1.f) * InDeltaTime * 5.f, 0.f, 1.f);
	const float E = Visible <= 0.f ? 0.f : 1.f - FMath::Square(1.f - Visible);
	const EQuibarDispositivo D = QuibarDispositivo::Actual();
	// Con teclado se ve el panel de arte propio (teclas dibujadas); con mando, el de glifos.
	const bool bTeclado = PanelPC && D == EQuibarDispositivo::Teclado;
	Animar(Panel, bTeclado ? 0.f : E);
	if (PanelPC)
	{
		Animar(PanelPC, bTeclado ? E : 0.f);
	}
	if (TeclaAjustes)
	{
		TeclaAjustes->SetText(FText::FromString(D == EQuibarDispositivo::Teclado ? TEXT("TAB")
			: D == EQuibarDispositivo::PlayStation ? TEXT("\u25B3") : TEXT("Y")));
	}
}
