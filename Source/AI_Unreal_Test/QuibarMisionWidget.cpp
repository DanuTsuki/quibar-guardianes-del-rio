#include "QuibarMisionWidget.h"
#include "QuibarGlifoWidget.h"
#include "QuibarAudioSubsystem.h"

#include "QuibarPuntaje.h"
#include "QuibarSaveGame.h"
#include "QuibarTransicionBase.h"
#include "QuibarUiHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FVector2D PantallaMision(1920.f, 1080.f);
	constexpr float PasoX[3] = { 450.f, 678.f, 906.f };	// esquina izquierda de cada medallón (220x220, y = 324)
	constexpr float FilaY = 360.f;						// centro de la primera fila de la tabla
	constexpr float FilaPaso = 76.f;

	const FLinearColor Blanco(1.f, 1.f, 1.f);
	const FLinearColor TintaClara(0.93f, 0.96f, 0.98f);

	UTexture2D* Cargar(const TCHAR* Carpeta, const TCHAR* Nombre)
	{
		return LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Quibar/%s/%s.%s"), Carpeta, Nombre, Nombre));
	}

	FString Titulo(int32 Nivel)
	{
		switch (Nivel)
		{
		case 2: return TEXT("¡AYUDA A QUÍBAR A SALVAR AL PEZ!");
		case 3: return TEXT("¡AYUDA A QUÍBAR A ARMAR EL NIDO!");
		default: return TEXT("¡AYUDA A QUÍBAR A LIMPIAR EL RÍO!");
		}
	}

	FString Paso(int32 Nivel, int32 I)
	{
		static const TCHAR* Textos[3][3] = {
			{ TEXT("¡JUNTA\nPIÑAS!"), TEXT("RECOGE\nBASURA"), TEXT("¡AL\nTARRO!") },
			{ TEXT("¡SALVA\nAL PEZ!"), TEXT("RECOLECTA\nRESIDUOS"), TEXT("¡A LUGAR\nSEGURO!") },
			{ TEXT("¡JUNTA\nPALITOS!"), TEXT("¡MÁS\nMADERA!"), TEXT("¡ARMA\nEL NIDO!") },
		};
		return Textos[FMath::Clamp(Nivel, 1, 3) - 1][I];
	}
}

void UQuibarMisionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

UImage* UQuibarMisionWidget::NuevaImagen(const TCHAR* Carpeta, const TCHAR* Textura)
{
	UImage* I = WidgetTree->ConstructWidget<UImage>();
	if (UTexture2D* T = Cargar(Carpeta, Textura))
	{
		I->SetBrushFromTexture(T, false);
	}
	return I;
}

UCanvasPanelSlot* UQuibarMisionWidget::Colocar(UWidget* Hijo, FVector2D Posicion, FVector2D Tamano, FVector2D Alineacion)
{
	UCanvasPanelSlot* S = Contenido->AddChildToCanvas(Hijo);
	S->SetAnchors(FAnchors(0.f, 0.f));
	S->SetAutoSize(false);
	S->SetAlignment(Alineacion);
	S->SetPosition(Posicion);
	S->SetSize(Tamano);
	return S;
}

UTextBlock* UQuibarMisionWidget::NuevoTexto(const FString& Texto, int32 Tamano, const FLinearColor& Color, ETextJustify::Type Justificacion,
	FVector2D Posicion, FVector2D Tamano2, FVector2D Alineacion)
{
	UTextBlock* T = QuibarUi::Texto(WidgetTree, Texto, Tamano, Color, Justificacion);
	Colocar(T, Posicion, Tamano2, Alineacion);
	return T;
}

void UQuibarMisionWidget::NuevaTeclaControl(const FString& Texto, float X, float Ancho, bool bBoton, const FLinearColor& ColorBoton)
{
	// Tecla (rectángulo claro con letras oscuras) o botón de mando (círculo de color con letra blanca), como en la barra del mockup.
	UBorder* Fondo2 = QuibarUi::Panel(WidgetTree, bBoton ? ColorBoton : FLinearColor(0.92f, 0.94f, 0.97f), bBoton ? 18.f : 7.f,
		bBoton ? FLinearColor(1.f, 1.f, 1.f) : FLinearColor(0.55f, 0.6f, 0.68f), 2.f);
	Colocar(Fondo2, FVector2D(X, 1022.f), FVector2D(Ancho, 36.f));
	UTextBlock* T = QuibarUi::Texto(WidgetTree, Texto, bBoton ? 22 : 20, bBoton ? Blanco : FLinearColor(0.1f, 0.14f, 0.22f), ETextJustify::Center);
	FSlateFontInfo F = T->GetFont();
	F.OutlineSettings.OutlineSize = 0;
	T->SetFont(F);
	T->SetShadowOffset(FVector2D::ZeroVector);
	Colocar(T, FVector2D(X + Ancho * 0.5f, 1040.f), FVector2D(Ancho, 34.f), FVector2D(0.5f, 0.5f));
}

void UQuibarMisionWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFill);
	WidgetTree->RootWidget = Escala;
	USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>();
	Caja->SetWidthOverride(PantallaMision.X);
	Caja->SetHeightOverride(PantallaMision.Y);
	Escala->AddChild(Caja);
	Lienzo = WidgetTree->ConstructWidget<UCanvasPanel>();
	Caja->AddChild(Lienzo);

	// Fondo del nivel + viñeta; ambos quedan fijos mientras se ve la cuenta.
	Fondo = WidgetTree->ConstructWidget<UImage>();
	UCanvasPanelSlot* SlotFondo = Lienzo->AddChildToCanvas(Fondo);
	SlotFondo->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	SlotFondo->SetOffsets(FMargin(0.f));
	Vineta = NuevaImagen(TEXT("Mision"), TEXT("T_Mision_Vineta"));
	UCanvasPanelSlot* SlotVineta = Lienzo->AddChildToCanvas(Vineta);
	SlotVineta->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	SlotVineta->SetOffsets(FMargin(0.f));

	// Todo lo demás dentro de un panel que se puede desvanecer.
	Contenido = WidgetTree->ConstructWidget<UCanvasPanel>();
	UCanvasPanelSlot* SlotContenido = Lienzo->AddChildToCanvas(Contenido);
	SlotContenido->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	SlotContenido->SetOffsets(FMargin(0.f));

	// Banner con el título.
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_Banner")), FVector2D(250.f, 42.f), FVector2D(1420.f, 104.f));
	TxtTitulo = NuevoTexto(TEXT(""), 50, Blanco, ETextJustify::Center, FVector2D(960.f, 94.f), FVector2D(1300.f, 70.f), FVector2D(0.5f, 0.5f));

	// Panel de la misión: Quíbar señalando los pasos.
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_PanelMision")), FVector2D(82.f, 206.f), FVector2D(1060.f, 540.f));
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_Quibar")), FVector2D(98.f, 237.f), FVector2D(368.f, 473.f));
	for (int32 i = 0; i < 3; ++i)
	{
		Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_Medallon")), FVector2D(PasoX[i], 324.f), FVector2D(220.f, 220.f));
		IconosPaso[i] = NuevaImagen(TEXT("Mision"), TEXT("T_Mision_N1_Paso1"));
		Colocar(IconosPaso[i], FVector2D(PasoX[i] + 30.f, 354.f), FVector2D(160.f, 160.f));
		TxtPaso[i] = NuevoTexto(TEXT(""), 30, Blanco, ETextJustify::Center, FVector2D(PasoX[i] + 110.f, 548.f), FVector2D(230.f, 90.f), FVector2D(0.5f, 0.f));
	}
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_FlechaAzul")), FVector2D(636.f, 401.f), FVector2D(76.f, 68.f));
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_FlechaVerde")), FVector2D(864.f, 401.f), FVector2D(76.f, 68.f));

	// Mejores puntajes (antes decía «tiempos», pero la tabla muestra puntos).
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_PanelTiempos")), FVector2D(1208.f, 206.f), FVector2D(630.f, 540.f));
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_Cronometro")), FVector2D(1256.f, 243.f), FVector2D(64.f, 64.f));
	NuevoTexto(TEXT("MEJORES PUNTAJES"), 36, Blanco, ETextJustify::Center, FVector2D(1560.f, 275.f), FVector2D(420.f, 50.f), FVector2D(0.5f, 0.5f));
	for (int32 i = 0; i < 5; ++i)
	{
		const float Y = FilaY + FilaPaso * i;
		const FString Medalla = FString::Printf(TEXT("T_Mision_Medalla%d"), i + 1);
		Colocar(NuevaImagen(TEXT("Mision"), *Medalla), FVector2D(1249.f, Y - 32.f), FVector2D(64.f, 64.f));
		TxtRecNombre[i] = NuevoTexto(TEXT("---"), 30, Blanco, ETextJustify::Left, FVector2D(1322.f, Y), FVector2D(300.f, 44.f), FVector2D(0.f, 0.5f));
		TxtRecPuntos[i] = NuevoTexto(TEXT("---"), 30, Blanco, ETextJustify::Right, FVector2D(1783.f, Y), FVector2D(200.f, 44.f), FVector2D(1.f, 0.5f));
	}

	// Botón ¡JUGAR! (con un botón transparente encima para el toque) y barra de controles.
	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_BotonJugar")), FVector2D(735.f, 816.f), FVector2D(450.f, 118.f));
	NuevoTexto(TEXT("¡JUGAR!"), 66, Blanco, ETextJustify::Center, FVector2D(960.f, 874.f), FVector2D(430.f, 90.f), FVector2D(0.5f, 0.5f));
	BotonJugar = WidgetTree->ConstructWidget<UButton>();
	BotonJugar->SetBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	BotonJugar->SetColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.f));
	BotonJugar->OnClicked.AddDynamic(this, &UQuibarMisionWidget::AlClicJugar);
	Colocar(BotonJugar, FVector2D(735.f, 816.f), FVector2D(450.f, 118.f));

	Colocar(NuevaImagen(TEXT("Mision"), TEXT("T_Mision_BarraControles")), FVector2D(0.f, 1006.f), FVector2D(1920.f, 74.f));
	NuevaTeclaControl(TEXT("ESPACIO"), 1050.f, 138.f, false, FLinearColor::White);
	NuevoTexto(TEXT("/"), 26, FLinearColor(0.75f, 0.8f, 0.86f), ETextJustify::Center, FVector2D(1206.f, 1040.f), FVector2D(30.f, 34.f), FVector2D(0.5f, 0.5f));
	Colocar(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar, 0.95f, true), FVector2D(1224.f, 1021.f), FVector2D(38.f, 38.f));	// A o X según el mando
	NuevoTexto(TEXT("JUGAR"), 24, TintaClara, ETextJustify::Left, FVector2D(1273.f, 1040.f), FVector2D(140.f, 34.f), FVector2D(0.f, 0.5f));
	NuevaTeclaControl(TEXT("ESC"), 1463.f, 83.f, false, FLinearColor::White);
	NuevoTexto(TEXT("/"), 26, FLinearColor(0.75f, 0.8f, 0.86f), ETextJustify::Center, FVector2D(1564.f, 1040.f), FVector2D(30.f, 34.f), FVector2D(0.5f, 0.5f));
	Colocar(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Volver, 0.95f, true), FVector2D(1581.f, 1021.f), FVector2D(38.f, 38.f));	// B o círculo
	NuevoTexto(TEXT("VOLVER"), 24, TintaClara, ETextJustify::Left, FVector2D(1632.f, 1040.f), FVector2D(160.f, 34.f), FVector2D(0.f, 0.5f));

	// Cuenta regresiva (sobre el lienzo, fuera del panel que se desvanece).
	TxtCuenta = QuibarUi::Texto(WidgetTree, TEXT(""), 380, QuibarUi::Crema, ETextJustify::Center);
	{
		FSlateFontInfo F = TxtCuenta->GetFont();
		F.OutlineSettings.OutlineSize = 18;
		F.OutlineSettings.OutlineColor = FLinearColor(0.16f, 0.55f, 0.7f);
		TxtCuenta->SetFont(F);
	}
	UCanvasPanelSlot* SlotCuenta = Lienzo->AddChildToCanvas(TxtCuenta);
	SlotCuenta->SetAnchors(FAnchors(0.5f, 0.5f));
	SlotCuenta->SetAlignment(FVector2D(0.5f, 0.5f));
	SlotCuenta->SetAutoSize(true);
	SlotCuenta->SetPosition(FVector2D::ZeroVector);
	TxtCuenta->SetRenderOpacity(0.f);
}

void UQuibarMisionWidget::Preparar(int32 Nivel)
{
	if (!Lienzo)
	{
		return;
	}
	NivelActual = FMath::Clamp(Nivel, 1, 3);
	bEnCuenta = false;
	bYaJugo = false;
	Desvanecer = 0.f;
	Contenido->SetRenderOpacity(1.f);
	Fondo->SetRenderOpacity(1.f);
	Vineta->SetRenderOpacity(1.f);
	Contenido->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	TxtCuenta->SetRenderOpacity(0.f);

	if (UTexture2D* T = Cargar(TEXT("Carga"), *FString::Printf(TEXT("T_Carga_BG_N%d"), NivelActual)))
	{
		Fondo->SetBrushFromTexture(T, false);
	}
	TxtTitulo->SetText(FText::FromString(Titulo(NivelActual)));
	for (int32 i = 0; i < 3; ++i)
	{
		if (UTexture2D* T = Cargar(TEXT("Mision"), *FString::Printf(TEXT("T_Mision_N%d_Paso%d"), NivelActual, i + 1)))
		{
			IconosPaso[i]->SetBrushFromTexture(T, false);
		}
		TxtPaso[i]->SetText(FText::FromString(Paso(NivelActual, i)));
	}
	RefrescarRecords();
}

void UQuibarMisionWidget::RefrescarRecords()
{
	const TArray<FRecordData> Top = UQuibarSaveGame::ObtenerTopRecords(UGameplayStatics::GetCurrentLevelName(this, true));
	for (int32 i = 0; i < 5; ++i)
	{
		const bool bHay = Top.IsValidIndex(i);
		// Sin nombre (ANONIMO) se muestra la dificultad con que se jugó.
		TxtRecNombre[i]->SetText(FText::FromString(!bHay ? FString(TEXT("---"))
			: (Top[i].Nombre == TEXT("ANONIMO") ? QuibarPuntaje::NombreDificultad(Top[i].Dificultad) : Top[i].Nombre.Left(12))));
		TxtRecPuntos[i]->SetText(FText::FromString(bHay ? FString::Printf(TEXT("%d pts"), Top[i].Puntos) : FString(TEXT("---"))));
	}
}

void UQuibarMisionWidget::AlClicJugar()
{
	if (!bYaJugo && !bEnCuenta && !UQuibarTransicionBase::EstaOcupada()) // no vale mientras la pantalla de carga sigue abierta
	{
		bYaJugo = true;
		OnJugar.Broadcast();
	}
}

bool UQuibarMisionWidget::ProcesarTecla(const FKey& Tecla)
{
	if (bEnCuenta || bYaJugo || UQuibarTransicionBase::EstaOcupada())
	{
		return true; // ya se está arrancando (o la pantalla de carga sigue abierta): se ignora la entrada
	}
	if (Tecla == EKeys::SpaceBar || Tecla == EKeys::Enter || Tecla == EKeys::Gamepad_FaceButton_Bottom)
	{
		AlClicJugar();
		return true;
	}
	if (Tecla == EKeys::Escape || Tecla == EKeys::Gamepad_FaceButton_Right)
	{
		bYaJugo = true;
		OnVolver.Broadcast();
		return true;
	}
	return false;
}

void UQuibarMisionWidget::IniciarCuenta()
{
	bEnCuenta = true;
	bYaJugo = true;
	TiempoCuenta = 0.f;
	PasoCuenta = -1;
	Desvanecer = 1.f; // el panel de la misión se desvanece mientras empieza la cuenta
}

void UQuibarMisionWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	if (!bEnCuenta)
	{
		return;
	}
	if (Desvanecer > 0.f)
	{
		Desvanecer = FMath::Max(0.f, Desvanecer - Dt * 4.f);
		Contenido->SetRenderOpacity(Desvanecer);
		Fondo->SetRenderOpacity(Desvanecer); // el fondo del briefing también se va: la cuenta se ve sobre el juego
		Vineta->SetRenderOpacity(Desvanecer);
		if (Desvanecer <= 0.f)
		{
			Contenido->SetVisibility(ESlateVisibility::Collapsed);
			Fondo->SetVisibility(ESlateVisibility::Collapsed);
			Vineta->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	// 3, 2, 1 (0,85 s cada uno) y ¡YA! (0,6 s).
	TiempoCuenta += Dt;
	constexpr float Duracion = 0.85f;
	constexpr float DuracionYa = 0.6f;
	const int32 Paso = TiempoCuenta < 3.f * Duracion ? static_cast<int32>(TiempoCuenta / Duracion) : 3;
	if (Paso != PasoCuenta)
	{
		PasoCuenta = Paso;
		static const TCHAR* Textos[4] = { TEXT("3"), TEXT("2"), TEXT("1"), TEXT("¡YA!") };
		TxtCuenta->SetText(FText::FromString(Textos[Paso]));
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(Paso < 3 ? EQuibarSonido::Cuenta_Numero : EQuibarSonido::Cuenta_Ya);
		}
	}
	const float Local = Paso < 3 ? FMath::Fmod(TiempoCuenta, Duracion) / Duracion : (TiempoCuenta - 3.f * Duracion) / DuracionYa;
	TxtCuenta->SetRenderScale(FVector2D(FMath::Lerp(1.5f, 1.f, FMath::Clamp(Local * 3.f, 0.f, 1.f)) * (Paso == 3 ? 0.55f : 1.f)));
	TxtCuenta->SetRenderOpacity(Paso == 3 ? 1.f - FMath::Clamp((Local - 0.6f) / 0.4f, 0.f, 1.f) : 1.f);

	if (TiempoCuenta >= 3.f * Duracion + DuracionYa)
	{
		bEnCuenta = false;
		TxtCuenta->SetRenderOpacity(0.f);
		OnCuentaTerminada.Broadcast();
	}
}
