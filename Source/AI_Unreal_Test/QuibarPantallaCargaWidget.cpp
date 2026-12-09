#include "QuibarPantallaCargaWidget.h"

#include "QuibarDatosCuriosos.h"
#include "QuibarUiHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Styling/SlateTypes.h"

namespace
{
	// Medidas del diseño (HTML de referencia, lienzo de 1920x1080).
	const FVector2D PantallaCarga(1920.f, 1080.f);
	const FVector2D CentroSticker(960.f, 313.f);
	constexpr float BarraX = 545.f;		// inicio del relleno de la barra
	constexpr float BarraAncho = 828.f;
	constexpr float PinaY = 580.f;
	const FVector2D CentroFoto(517.f, 847.f);
	constexpr float LadoFoto = 276.f;	// la foto queda un poco bajo el marco para tapar el borde

	const FLinearColor Crema(1.f, 0.94f, 0.76f);
	const FLinearColor Amarillo(1.f, 0.92f, 0.63f);
	const FLinearColor OroCarga(1.f, 0.83f, 0.38f);
	const FLinearColor Celeste(0.62f, 0.85f, 1.f);
	const FLinearColor ColTexto(0.93f, 0.96f, 0.98f);
	const FLinearColor Gris(0.72f, 0.78f, 0.82f);

	const TCHAR* Ruta(const TCHAR* Nombre)
	{
		static FString Buf;
		Buf = FString::Printf(TEXT("/Game/Quibar/Carga/%s.%s"), Nombre, Nombre);
		return *Buf;
	}

	UTexture2D* Cargar(const TCHAR* Nombre)
	{
		return LoadObject<UTexture2D>(nullptr, Ruta(Nombre));
	}

	FString TituloNivel(int32 Nivel)
	{
		switch (Nivel)
		{
		case 1: return TEXT("NIVEL 1 · CAMINATA AL MIRADOR");
		case 2: return TEXT("NIVEL 2 · AVENTURA BAJO EL RÍO BIOBÍO");
		case 3: return TEXT("NIVEL 3 · DESCENSO A LA REPRESA COLBÚN");
		default: return TEXT("PARQUE ANGOSTURA DEL BIOBÍO");
		}
	}

	const TCHAR* FondoNivel(int32 Nivel)
	{
		switch (Nivel)
		{
		case 1: return TEXT("T_Carga_BG_N1");
		case 2: return TEXT("T_Carga_BG_N2");
		case 3: return TEXT("T_Carga_BG_N3");
		default: return TEXT("T_Carga_BG_Bonus");
		}
	}
}

void UQuibarPantallaCargaWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

UImage* UQuibarPantallaCargaWidget::NuevaImagen(const TCHAR* Textura)
{
	UImage* I = WidgetTree->ConstructWidget<UImage>();
	if (UTexture2D* T = Cargar(Textura))
	{
		I->SetBrushFromTexture(T, false);
	}
	return I;
}

UCanvasPanelSlot* UQuibarPantallaCargaWidget::Colocar(UWidget* Hijo, FVector2D Posicion, FVector2D Tamano, FVector2D Alineacion)
{
	UCanvasPanelSlot* S = Lienzo->AddChildToCanvas(Hijo);
	S->SetAnchors(FAnchors(0.f, 0.f));
	S->SetAutoSize(false);
	S->SetAlignment(Alineacion);
	S->SetPosition(Posicion);
	S->SetSize(Tamano);
	return S;
}

UTextBlock* UQuibarPantallaCargaWidget::NuevoTexto(const FString& Texto, int32 Tamano, const FLinearColor& Color, ETextJustify::Type Justificacion,
	FVector2D Posicion, FVector2D Tamano2, FVector2D Alineacion)
{
	UTextBlock* T = QuibarUi::Texto(WidgetTree, Texto, Tamano, Color, Justificacion);
	Colocar(T, Posicion, Tamano2, Alineacion);
	return T;
}

void UQuibarPantallaCargaWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	// Lienzo fijo de 1920x1080 que se escala para cubrir la pantalla.
	UScaleBox* Escala = WidgetTree->ConstructWidget<UScaleBox>();
	Escala->SetStretch(EStretch::ScaleToFill);
	WidgetTree->RootWidget = Escala;
	USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>();
	Caja->SetWidthOverride(PantallaCarga.X);
	Caja->SetHeightOverride(PantallaCarga.Y);
	Escala->AddChild(Caja);
	Lienzo = WidgetTree->ConstructWidget<UCanvasPanel>();
	Caja->AddChild(Lienzo);

	// Fondo y viñeta de legibilidad.
	Fondo = NuevaImagen(TEXT("T_Carga_BG_Bonus"));
	Colocar(Fondo, FVector2D::ZeroVector, PantallaCarga);
	Colocar(NuevaImagen(TEXT("T_Carga_Vineta")), FVector2D::ZeroVector, PantallaCarga);

	// Placa superior con el nombre del nivel.
	Colocar(NuevaImagen(TEXT("T_Carga_Placa")), FVector2D(960.f, 30.f), FVector2D(740.f, 92.f), FVector2D(0.5f, 0.f));
	TxtTitulo = NuevoTexto(TEXT(""), 30, Crema, ETextJustify::Center, FVector2D(960.f, 77.f), FVector2D(680.f, 44.f), FVector2D(0.5f, 0.5f));

	// Quíbar: resplandor pulsante, anillo giratorio y sticker flotante.
	Resplandor = NuevaImagen(TEXT("T_Carga_Resplandor"));
	Colocar(Resplandor, CentroSticker, FVector2D(480.f, 480.f), FVector2D(0.5f, 0.5f));
	Anillo = NuevaImagen(TEXT("T_Carga_Anillo"));
	Colocar(Anillo, CentroSticker, FVector2D(440.f, 440.f), FVector2D(0.5f, 0.5f));
	Sticker = NuevaImagen(TEXT("T_Carga_StickerTroquelado"));
	Colocar(Sticker, CentroSticker, FVector2D(361.f, 361.f), FVector2D(0.5f, 0.5f));

	// CARGANDO... y barra con la piña como marcador.
	TxtCargando = NuevoTexto(TEXT("CARGANDO"), 34, Amarillo, ETextJustify::Center, FVector2D(960.f, 528.f), FVector2D(500.f, 46.f), FVector2D(0.5f, 0.5f));
	Colocar(NuevaImagen(TEXT("T_Carga_BarraFondo")), FVector2D(960.f, 553.f), FVector2D(860.f, 58.f), FVector2D(0.5f, 0.f));
	Barra = WidgetTree->ConstructWidget<UProgressBar>();
	{
		FProgressBarStyle Estilo;
		FSlateBrush Vacio;
		Vacio.TintColor = FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
		FSlateBrush Relleno;
		if (UTexture2D* T = Cargar(TEXT("T_Carga_BarraRelleno")))
		{
			Relleno.SetResourceObject(T);
			Relleno.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
		}
		Estilo.BackgroundImage = Vacio;
		Estilo.FillImage = Relleno;
		Estilo.EnableFillAnimation = false;
		Barra->SetWidgetStyle(Estilo);
		Barra->SetPercent(0.f);
	}
	Colocar(Barra, FVector2D(BarraX, 567.f), FVector2D(BarraAncho, 28.f));
	Pina = NuevaImagen(TEXT("T_Carga_Pina"));
	SlotPina = Colocar(Pina, FVector2D(BarraX, PinaY), FVector2D(68.f, 68.f), FVector2D(0.5f, 0.5f));

	// Tarjeta del dato curioso: base, foto (bajo el marco), marco, etiqueta y textos.
	Colocar(NuevaImagen(TEXT("T_Carga_Tarjeta")), FVector2D(960.f, 652.f), FVector2D(1320.f, 390.f), FVector2D(0.5f, 0.f));

	USizeBox* CajaFoto = WidgetTree->ConstructWidget<USizeBox>();
	CajaFoto->SetWidthOverride(LadoFoto);
	CajaFoto->SetHeightOverride(LadoFoto);
	CajaFoto->SetClipping(EWidgetClipping::ClipToBounds);
	UScaleBox* EscalaFoto = WidgetTree->ConstructWidget<UScaleBox>();
	EscalaFoto->SetStretch(EStretch::ScaleToFill);
	Foto = WidgetTree->ConstructWidget<UImage>();
	EscalaFoto->AddChild(Foto);
	CajaFoto->AddChild(EscalaFoto);
	Colocar(CajaFoto, CentroFoto, FVector2D(LadoFoto, LadoFoto), FVector2D(0.5f, 0.5f));

	Colocar(NuevaImagen(TEXT("T_Carga_MarcoFoto")), FVector2D(355.f, 687.f), FVector2D(320.f, 320.f));
	Colocar(NuevaImagen(TEXT("T_Carga_Etiqueta")), FVector2D(710.f, 634.f), FVector2D(420.f, 74.f));
	NuevoTexto(TEXT("¿SABÍAS QUE...?"), 26, FLinearColor::White, ETextJustify::Center, FVector2D(920.f, 672.f), FVector2D(380.f, 40.f), FVector2D(0.5f, 0.5f));

	TxtNombre = NuevoTexto(TEXT(""), 44, OroCarga, ETextJustify::Left, FVector2D(722.f, 706.f), FVector2D(840.f, 56.f), FVector2D::ZeroVector);
	TxtCientifico = NuevoTexto(TEXT(""), 22, Celeste, ETextJustify::Left, FVector2D(724.f, 782.f), FVector2D(840.f, 30.f), FVector2D::ZeroVector);
	TxtDato = NuevoTexto(TEXT(""), 26, ColTexto, ETextJustify::Left, FVector2D(722.f, 820.f), FVector2D(850.f, 110.f), FVector2D::ZeroVector);
	TxtDato->SetAutoWrapText(true);
	TxtDato->SetLineHeightPercentage(0.94f); // con 3 líneas deja aire antes del crédito
	TxtCredito = NuevoTexto(TEXT(""), 16, Gris, ETextJustify::Left, FVector2D(722.f, 976.f), FVector2D(850.f, 30.f), FVector2D::ZeroVector);
	TxtCredito->SetAutoWrapText(true);
}

void UQuibarPantallaCargaWidget::Preparar(int32 Nivel, int32 IndiceDato, const FText& Titulo)
{
	if (!Lienzo)
	{
		return;
	}
	if (UTexture2D* T = Cargar(FondoNivel(Nivel)))
	{
		Fondo->SetBrushFromTexture(T, false);
	}
	TxtTitulo->SetText(Titulo.IsEmpty() ? FText::FromString(TituloNivel(Nivel)) : Titulo);

	// Uno de los dos stickers de Quíbar, al azar en cada carga.
	if (UTexture2D* T = Cargar(FMath::RandBool() ? TEXT("T_Carga_StickerTroquelado") : TEXT("T_Carga_StickerAventura")))
	{
		Sticker->SetBrushFromTexture(T, false);
	}

	const FQuibarDatoCurioso& D = QuibarDatosCuriosos::Dato(IndiceDato);
	TxtNombre->SetText(FText::FromString(D.Nombre));
	TxtCientifico->SetText(FText::FromString(D.Cientifico));
	TxtDato->SetText(FText::FromString(D.Texto));
	TxtCredito->SetText(D.Credito.IsEmpty() ? FText::GetEmpty() : FText::FromString(FString(TEXT("Foto: ")) + D.Credito));
	if (UTexture2D* T = QuibarDatosCuriosos::CargarFoto(IndiceDato))
	{
		Foto->SetBrushFromTexture(T, true);
		Foto->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		Foto->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UQuibarPantallaCargaWidget::IniciarProgreso(float Desde, float Hasta, float Segundos)
{
	ProgresoDesde = FMath::Clamp(Desde, 0.f, 1.f);
	ProgresoHasta = FMath::Clamp(Hasta, 0.f, 1.f);
	ProgresoDuracion = FMath::Max(Segundos, 0.01f);
	ProgresoTiempo = 0.f;
	PonerProgreso(ProgresoDesde);
}

void UQuibarPantallaCargaWidget::PonerProgreso(float Valor)
{
	Progreso = FMath::Clamp(Valor, 0.f, 1.f);
	if (Barra)
	{
		Barra->SetPercent(Progreso);
	}
	if (SlotPina)
	{
		SlotPina->SetPosition(FVector2D(BarraX + BarraAncho * Progreso, PinaY));
	}
}

void UQuibarPantallaCargaWidget::NativeTick(const FGeometry& Geometria, float Dt)
{
	Super::NativeTick(Geometria, Dt);
	Reloj += Dt;

	if (ProgresoDuracion > 0.f && ProgresoTiempo < ProgresoDuracion)
	{
		ProgresoTiempo = FMath::Min(ProgresoTiempo + Dt, ProgresoDuracion);
		const float A = ProgresoTiempo / ProgresoDuracion;
		PonerProgreso(FMath::Lerp(ProgresoDesde, ProgresoHasta, A * A * (3.f - 2.f * A)));
	}

	if (Anillo)
	{
		Anillo->SetRenderTransformAngle(Reloj * 112.5f); // una vuelta cada 3,2 s
	}
	if (Sticker)
	{
		const float F = Reloj * (2.f * PI / 2.6f);
		Sticker->SetRenderTransform(FWidgetTransform(FVector2D(0.f, -6.f * FMath::Sin(F)), FVector2D::UnitVector, FVector2D::ZeroVector, 2.f * FMath::Cos(F)));
	}
	if (Resplandor)
	{
		const float P = 0.5f + 0.5f * FMath::Sin(Reloj * (2.f * PI / 2.4f));
		Resplandor->SetRenderOpacity(0.72f + 0.28f * P);
		Resplandor->SetRenderScale(FVector2D(0.96f + 0.08f * P));
	}
	if (TxtCargando)
	{
		TxtCargando->SetText(FText::FromString(FString(TEXT("CARGANDO")) + FString::ChrN(static_cast<int32>(Reloj * 3.f) % 4, TEXT('.'))));
	}
}
