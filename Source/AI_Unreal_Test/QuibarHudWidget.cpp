#include "QuibarHudWidget.h"
#include "QuibarGIAcceso.h"
#include "QuibarMenuRootWidget.h"
#include "QuibarMetaFinal.h"
#include "QuibarPlayerController.h"
#include "QuibarNadoGameMode.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/ProgressBar.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr int32 NumCorazones = 3;
	const FLinearColor ColorNumeroReloj(0.33f, 0.17f, 0.06f, 1.f);

	UCanvasPanelSlot* AnclarHud(UCanvasPanel* Raiz, UWidget* Hijo, FVector2D Ancla, FVector2D Alineacion, FVector2D Posicion)
	{
		UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Hijo);
		S->SetAnchors(FAnchors(Ancla.X, Ancla.Y));
		S->SetAlignment(Alineacion);
		S->SetPosition(Posicion);
		S->SetAutoSize(true);
		return S;
	}
}

void UQuibarHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Construir();
}

void UQuibarHudWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}
	const UQuibarUiPack* P = UQuibarUiPack::Get();

	UCanvasPanel* Raiz = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Raiz;
	RaizHud = Raiz;

	// --- Vidas (arriba a la izquierda) ---
	UOverlay* PlacaVidas = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(PlacaVidas, QuibarUi::ImagenTam(WidgetTree, P->MarcoPlaca, 480.f, 245.f));
	UHorizontalBox* FilaCorazones = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 i = 0; i < NumCorazones; ++i)
	{
		UImage* Corazon = nullptr;
		USizeBox* Caja = QuibarUi::ImagenTam(WidgetTree, P->CorazonLleno, 88.f, 82.f, &Corazon);
		Caja->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		UHorizontalBoxSlot* S = FilaCorazones->AddChildToHorizontalBox(Caja);
		S->SetPadding(FMargin(5.f, 0.f));
		Corazones.Add(Corazon);
		CajasCorazon.Add(Caja);
		Temblor.Add(0.f);
	}
	QuibarUi::EnOverlay(PlacaVidas, FilaCorazones);
	PlacaVidas->SetRenderTransformPivot(FVector2D(0.f, 0.f));
	PlacaVidasW = PlacaVidas;
	AnclarHud(Raiz, PlacaVidas, FVector2D(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(24.f, 6.f));

	// --- Reloj (arriba al centro) ---
	UOverlay* PlacaReloj = WidgetTree->ConstructWidget<UOverlay>();
	USizeBox* Esfera = WidgetTree->ConstructWidget<USizeBox>();
	Esfera->SetWidthOverride(156.f);
	Esfera->SetHeightOverride(156.f);
	Esfera->AddChild(QuibarUi::Panel(WidgetTree, FLinearColor(0.98f, 0.9f, 0.7f, 1.f), 78.f));
	QuibarUi::EnOverlay(PlacaReloj, Esfera);
	QuibarUi::EnOverlay(PlacaReloj, QuibarUi::ImagenTam(WidgetTree, P->MarcoReloj, 300.f, 234.f));
	TxtTiempo = QuibarUi::Texto(WidgetTree, TEXT("90"), 76, ColorNumeroReloj);
	QuibarUi::EnOverlay(PlacaReloj, TxtTiempo);
	PlacaReloj->SetRenderTransformPivot(FVector2D(0.5f, 0.f));
	CajaReloj = PlacaReloj;
	AnclarHud(Raiz, PlacaReloj, FVector2D(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 2.f));

	// --- Contadores (arriba a la derecha) ---
	UOverlay* PlacaCuentas = WidgetTree->ConstructWidget<UOverlay>();
	QuibarUi::EnOverlay(PlacaCuentas, QuibarUi::ImagenTam(WidgetTree, P->MarcoPlaca, 480.f, 245.f));
	UHorizontalBox* FilaCuentas = WidgetTree->ConstructWidget<UHorizontalBox>();

	CrearContadores(FilaCuentas, P);
	QuibarUi::EnOverlay(PlacaCuentas, FilaCuentas);
	PlacaCuentas->SetRenderTransformPivot(FVector2D(1.f, 0.f));
	PlacaCuentasW = PlacaCuentas;
	AnclarHud(Raiz, PlacaCuentas, FVector2D(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-24.f, 6.f));

	// --- Barra de progreso (abajo) ---
	UOverlay* Fondo = WidgetTree->ConstructWidget<UOverlay>();
	UImage* Tronco = nullptr;
	QuibarUi::EnOverlay(Fondo, QuibarUi::ImagenTam(WidgetTree, P->BarraFondo, 1500.f, 150.f, &Tronco));
	QuibarUi::Marco9(Tronco, P->BarraFondo, FMargin(0.14f, 0.3f, 0.14f, 0.3f));

	Barra = WidgetTree->ConstructWidget<UProgressBar>();
	FProgressBarStyle Estilo;
	FSlateBrush Riel;
	Riel.DrawAs = ESlateBrushDrawType::RoundedBox;
	Riel.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Riel.OutlineSettings.CornerRadii = FVector4(16.f, 16.f, 16.f, 16.f);
	Riel.TintColor = FSlateColor(FLinearColor(0.f, 0.f, 0.f, 0.f));	// sin riel propio: solo la ranura del tronco y el relleno verde
	FSlateBrush Relleno;
	if (P->BarraRelleno)
	{
		Relleno.SetResourceObject(P->BarraRelleno);
		Relleno.ImageSize = FVector2D(P->BarraRelleno->GetSizeX(), P->BarraRelleno->GetSizeY());
	}
	Relleno.DrawAs = ESlateBrushDrawType::Image;
	Estilo.BackgroundImage = Riel;
	Estilo.FillImage = Relleno;
	Estilo.EnableFillAnimation = false;
	Barra->WidgetStyle = Estilo;
	Barra->SetPercent(0.f);
	USizeBox* CajaBarra = WidgetTree->ConstructWidget<USizeBox>();
	CajaBarra->SetWidthOverride(1090.f);
	CajaBarra->SetHeightOverride(44.f);
	CajaBarra->AddChild(Barra);
	QuibarUi::EnOverlay(Fondo, CajaBarra, HAlign_Left, VAlign_Center, FMargin(205.f, 4.f, 0.f, 0.f));

	QuibarUi::EnOverlay(Fondo, QuibarUi::ImagenTam(WidgetTree, P->Estrella, 108.f, 108.f), HAlign_Left, VAlign_Center, FMargin(46.f, 0.f, 0.f, 0.f));
	QuibarUi::EnOverlay(Fondo, QuibarUi::ImagenTam(WidgetTree, IconoMeta(P), 118.f, 146.f), HAlign_Right, VAlign_Center, FMargin(0.f, 0.f, 30.f, 8.f));
	Fondo->SetRenderTransformPivot(FVector2D(0.5f, 1.f));
	BarraW = Fondo;
	AnclarHud(Raiz, Fondo, FVector2D(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -8.f));
}

void UQuibarHudWidget::AgregarContador(UHorizontalBox* Fila, UTexture2D* Icono, float W, float H, TObjectPtr<UTextBlock>& Texto, TObjectPtr<UWidget>& Caja)
{
	UHorizontalBox* Grupo = WidgetTree->ConstructWidget<UHorizontalBox>();
	USizeBox* CajaIcono = QuibarUi::ImagenTam(WidgetTree, Icono, W, H);
	// Destino de los objetos que vuelan al contador (ver LanzarVuelos).
	if (&Texto == &TxtPinas)
	{
		IconoPinas = Icono;
		DestinoPinas = CajaIcono;
	}
	else if (&Texto == &TxtLatas)
	{
		IconoLatas = Icono;
		DestinoLatas = CajaIcono;
	}
	UHorizontalBoxSlot* SI = Grupo->AddChildToHorizontalBox(CajaIcono);
	SI->SetVerticalAlignment(VAlign_Center);
	Texto = QuibarUi::Texto(WidgetTree, TEXT("x 0"), 54, QuibarUi::Crema);
	UHorizontalBoxSlot* ST = Grupo->AddChildToHorizontalBox(Texto);
	ST->SetVerticalAlignment(VAlign_Center);
	ST->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	Grupo->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	Caja = Grupo;
	UHorizontalBoxSlot* SG = Fila->AddChildToHorizontalBox(Grupo);
	SG->SetPadding(FMargin(14.f, 0.f));
}

void UQuibarHudWidget::CrearContadores(UHorizontalBox* Fila, const UQuibarUiPack* P)
{
	// HUD propio por nivel: el nivel 2 (río) solo cuenta tarros contaminantes (Basura); el nivel 1 cuenta piñas (Elementos) y latas (Basura).
	bModoRio = GetWorld() && GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>() != nullptr;
	if (bModoRio)
	{
		AgregarContador(Fila, P->Barril ? P->Barril.Get() : P->Tarro.Get(), 84.f, 84.f, TxtLatas, CajaLatas);
	}
	else
	{
		AgregarContador(Fila, P->Pina, 84.f, 84.f, TxtPinas, CajaPinas);
		AgregarContador(Fila, P->Lata, 84.f, 84.f, TxtLatas, CajaLatas);
	}
}

UTexture2D* UQuibarHudWidget::IconoMeta(const UQuibarUiPack* P) const
{
	// Nivel 2 (río): la meta es dejar al pez con su familia, no reciclar.
	if (bModoRio && P->FamiliaPeces)
	{
		return P->FamiliaPeces;
	}
	return P->Tarro;
}

void UQuibarHudWidget::Rebotar(UWidget* Widget, float Fuerza)
{
	if (Widget)
	{
		const float E = 1.f + 0.35f * Fuerza;
		Widget->SetRenderScale(FVector2D(E, E));
	}
}

void UQuibarHudWidget::OcultarAntiguo()
{
	TArray<UUserWidget*> Todos;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Todos, UUserWidget::StaticClass(), true);
	for (UUserWidget* W : Todos)
	{
		if (W && W != this && W->GetClass()->GetName().Contains(TEXT("WBP_HUD")))
		{
			W->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UQuibarHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Reloj += InDeltaTime;

	if (bOcultarHudAntiguo && Reloj >= ProximoBarrido)
	{
		ProximoBarrido = Reloj + 1.f;
		OcultarAntiguo();
	}

	// El HUD se esconde mientras el menú del kiosco (o el resumen final) está en pantalla.
	if (const AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(GetOwningPlayer()))
	{
		const bool bMenu = bForzarOculto || (QPC->MenuRoot && QPC->MenuRoot->IsInViewport());
		// Con opacidad 0 (no Collapsed): un widget colapsado deja de recibir Tick y no volvería a mostrarse.
		SetRenderOpacity(bMenu ? 0.f : 1.f);
	}

	UObject* GI = UGameplayStatics::GetGameInstance(this);
	const int32 VidasMax = FMath::Clamp(QuibarGI::LeerInt(GI, TEXT("VidasMax"), NumCorazones), 1, NumCorazones);
	const int32 Vidas = FMath::Clamp(QuibarGI::LeerInt(GI, TEXT("Vidas"), VidasMax), 0, VidasMax);
	const UQuibarUiPack* P = UQuibarUiPack::Get();

	// Corazones: lleno/vacío y temblor al perder uno.
	if (Vidas != VidasPrevias)
	{
		if (VidasPrevias >= 0 && Vidas < VidasPrevias)
		{
			for (int32 i = Vidas; i < FMath::Min(VidasPrevias, NumCorazones); ++i)
			{
				Temblor[i] = 1.f;
			}
		}
		VidasPrevias = Vidas;
		for (int32 i = 0; i < NumCorazones; ++i)
		{
			CajasCorazon[i]->SetVisibility(i < VidasMax ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			Corazones[i]->SetBrushFromTexture(i < Vidas ? P->CorazonLleno : P->CorazonVacio);
		}
	}
	for (int32 i = 0; i < NumCorazones; ++i)
	{
		Temblor[i] = FMath::Max(0.f, Temblor[i] - InDeltaTime * 1.4f);
		const float T = Temblor[i];
		CajasCorazon[i]->SetRenderTranslation(FVector2D(FMath::Sin(Reloj * 55.f) * 12.f * T, 0.f));
		const float E = 1.f + 0.25f * T;
		CajasCorazon[i]->SetRenderScale(FVector2D(E, E));
	}

	// Reloj: segundos que quedan; los últimos se ponen rojos y laten.
	const float Resto = QuibarGI::LeerFloat(GI, TEXT("TiempoRestante"), 0.f);
	const int32 Segundos = FMath::Max(0, FMath::CeilToInt(Resto));
	if (Segundos != SegundosMostrados)
	{
		SegundosMostrados = Segundos;
		TxtTiempo->SetText(FText::AsNumber(Segundos));
		// Con 3 cifras el número no cabe en la esfera: se achica (2 cifras = tamaño normal 76).
		FSlateFontInfo Fuente = TxtTiempo->GetFont();
		Fuente.Size = Segundos >= 100 ? 54 : 76;
		TxtTiempo->SetFont(Fuente);
	}
	const bool bAlerta = Segundos > 0 && Segundos <= SegundosAlerta;
	TxtTiempo->SetColorAndOpacity(FSlateColor(bAlerta ? QuibarUi::Rojo : FLinearColor(0.33f, 0.17f, 0.06f, 1.f)));
	const float Latido = bAlerta ? 1.f + 0.08f * FMath::Abs(FMath::Sin(Reloj * 6.f)) : 1.f;
	CajaReloj->SetRenderScale(FVector2D(Latido, Latido) * EscalaHud);
	PlacaVidasW->SetRenderScale(FVector2D(EscalaHud, EscalaHud));
	PlacaCuentasW->SetRenderScale(FVector2D(EscalaHud, EscalaHud));
	BarraW->SetRenderScale(FVector2D(EscalaHud * 0.9f, EscalaHud * 0.9f));

	// Contadores: al subir, el objeto vuela hasta el contador y el número sube (con rebote) cuando llega.
	if (!bModoRio && TxtPinas)
	{
		const int32 Pinas = QuibarGI::LeerInt(GI, TEXT("Elementos"));
		if (Pinas != PinasPrevias)
		{
			if (PinasPrevias >= 0 && Pinas > PinasPrevias)
			{
				LanzarVuelos(true, Pinas - PinasPrevias);
			}
			else
			{
				CancelarVuelos(true);
				PinasMostradas = Pinas;
				MostrarCuenta(true);
			}
			PinasPrevias = Pinas;
		}
		RebotePinas = FMath::Max(0.f, RebotePinas - InDeltaTime * 4.f);
		Rebotar(CajaPinas, RebotePinas);
	}
	const int32 Latas = QuibarGI::LeerInt(GI, TEXT("Basura"));
	if (TxtLatas && Latas != LatasPrevias)
	{
		if (LatasPrevias >= 0 && Latas > LatasPrevias)
		{
			LanzarVuelos(false, Latas - LatasPrevias);
		}
		else
		{
			CancelarVuelos(false);
			LatasMostradas = Latas;
			MostrarCuenta(false);
		}
		LatasPrevias = Latas;
	}
	ReboteLatas = FMath::Max(0.f, ReboteLatas - InDeltaTime * 4.f);
	if (CajaLatas) { Rebotar(CajaLatas, ReboteLatas); }
	ActualizarVuelos(InDeltaTime);

	// Progreso: distancia recorrida hacia el tarro (la meta).
	float Objetivo = Progreso;
	// Meta: la zona del tarro (nivel 1) o el final del nivel 2 (actor con la etiqueta MetaNivel).
	if (!bBuscoMeta)
	{
		bBuscoMeta = true;
		if (TActorIterator<AQuibarMetaFinal> ItMeta(GetWorld()); ItMeta)
		{
			ActorMeta = *ItMeta;
		}
		else if (AQuibarNadoGameMode* Nado = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>())
		{
			ActorMeta = Nado->ObtenerMeta();
		}
	}
	if (QuibarGI::LeerBool(GI, TEXT("Meta")))
	{
		Objetivo = 1.f;
	}
	else if (const APawn* Corredor = GetOwningPlayerPawn())
	{
		if (ActorMeta)
		{
			if (!bTieneInicio)
			{
				Inicio = Corredor->GetActorLocation();
				PosPrevia = Inicio;
				bTieneInicio = true;
			}
			const FVector Pos = Corredor->GetActorLocation();
			const float Paso = FVector::Dist2D(Pos, PosPrevia);
			if (Paso < 600.f)	// ignora teletransportes
			{
				Recorrido += Paso;
			}
			PosPrevia = Pos;
			// La barra se llena al entrar en la zona de meta (no en el tarro); en el nivel 2, al llegar al actor con la etiqueta MetaNivel.
			const AQuibarMetaFinal* Tarro = Cast<AQuibarMetaFinal>(ActorMeta.Get());
			const FVector Meta = Tarro ? Tarro->UbicacionZona() : ActorMeta->GetActorLocation();
			// Recorrido / (recorrido + lo que falta en línea recta): llega a 1 en la meta aunque la ruta tenga curvas.
			const float Falta = FMath::Max(0.f, FVector::Dist2D(Pos, Meta) - 900.f);	// se da por llegada ~9 m antes del centro de la zona: la barra quedaba rezagada
			const float Total = Recorrido + Falta;
			float Lineal = Total > 1.f ? FMath::Clamp(Recorrido / Total, 0.f, 1.f) : 0.f;
				if (!Tarro)
				{
					// Nivel 2: se nada de ida y vuelta (y hay teletransportes), así que se mide solo lo que se acercó a la red.
					const float FaltaInicial = FMath::Max(1.f, FVector::Dist2D(Inicio, Meta) - 900.f);
					Lineal = FMath::Clamp(1.f - Falta / FaltaInicial, 0.f, 1.f);
				}
			Objetivo = FMath::Max(Progreso, Lineal);
		}
	}
	if (float Propio = 0.f; ProgresoPropio(Propio))
	{
		Objetivo = FMath::Max(Progreso, Propio);
	}
	Progreso = FMath::FInterpTo(Progreso, Objetivo, InDeltaTime, 5.f);
	Barra->SetPercent(Progreso);
}

void UQuibarHudWidget::MostrarCuenta(bool bPinas)
{
	UTextBlock* Txt = bPinas ? TxtPinas.Get() : TxtLatas.Get();
	if (Txt)
	{
		Txt->SetText(FText::FromString(FString::Printf(TEXT("x %d"), bPinas ? PinasMostradas : LatasMostradas)));
	}
}

FVector2D UQuibarHudWidget::PuntoEnHud(const UWidget* W) const
{
	if (!W || !RaizHud)
	{
		return FVector2D::ZeroVector;
	}
	const FGeometry& G = W->GetCachedGeometry();
	const FVector2D Absoluto = G.LocalToAbsolute(G.GetLocalSize() * 0.5f);
	return RaizHud->GetCachedGeometry().AbsoluteToLocal(Absoluto);
}

void UQuibarHudWidget::LanzarVuelos(bool bPinas, int32 Cantidad)
{
	UTexture2D* Icono = bPinas ? IconoPinas.Get() : IconoLatas.Get();
	if (!RaizHud || !Icono || Cantidad <= 0)
	{
		// Sin dónde dibujar: el número sube al instante.
		(bPinas ? PinasMostradas : LatasMostradas) += FMath::Max(Cantidad, 0);
		MostrarCuenta(bPinas);
		(bPinas ? RebotePinas : ReboteLatas) = 1.f;
		return;
	}

	// Sale de donde está Quíbar (allí se recogió el objeto), un poco por encima de su centro.
	FVector2D Desde = RaizHud->GetCachedGeometry().GetLocalSize() * 0.5f;
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (const APawn* Jugador = PC->GetPawn())
		{
			FVector2D EnPantalla;
			if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Jugador->GetActorLocation() + FVector(0.f, 0.f, 70.f), EnPantalla, false))
			{
				Desde = EnPantalla;
			}
		}
	}

	// Como mucho 5 íconos (salen escalonados); el último lleva el resto si se suman muchos de golpe.
	const int32 NumVuelos = FMath::Min(Cantidad, 5);
	for (int32 i = 0; i < NumVuelos; ++i)
	{
		UImage* Img = WidgetTree->ConstructWidget<UImage>();
		Img->SetBrushFromTexture(Icono, false);
		Img->SetVisibility(ESlateVisibility::HitTestInvisible);
		Img->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		UCanvasPanelSlot* S = RaizHud->AddChildToCanvas(Img);
		S->SetAutoSize(false);
		S->SetSize(FVector2D(TamanoInicioVuelo, TamanoInicioVuelo));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetPosition(Desde);
		S->SetZOrder(50);
		Img->SetRenderOpacity(i == 0 ? 1.f : 0.f);

		FVueloHud V;
		V.Img = Img;
		V.Desde = Desde + FVector2D(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-15.f, 15.f)) * (i > 0 ? 1.f : 0.f);
		V.T = -0.09f * i;
		V.Valor = (i == NumVuelos - 1) ? Cantidad - (NumVuelos - 1) : 1;
		V.bPinas = bPinas;
		Vuelos.Add(V);
	}
}

void UQuibarHudWidget::CancelarVuelos(bool bPinas)
{
	for (int32 i = Vuelos.Num() - 1; i >= 0; --i)
	{
		if (Vuelos[i].bPinas == bPinas)
		{
			if (UImage* Img = Vuelos[i].Img.Get())
			{
				Img->RemoveFromParent();
			}
			Vuelos.RemoveAt(i);
		}
	}
}

void UQuibarHudWidget::ActualizarVuelos(float DeltaTime)
{
	for (int32 i = Vuelos.Num() - 1; i >= 0; --i)
	{
		FVueloHud& V = Vuelos[i];
		UImage* Img = V.Img.Get();
		V.T += DeltaTime / FMath::Max(DuracionVuelo, 0.1f);
		if (!Img || V.T >= 1.f)
		{
			// Llegó: suma al número que se ve y el contador rebota.
			(V.bPinas ? PinasMostradas : LatasMostradas) += V.Valor;
			MostrarCuenta(V.bPinas);
			(V.bPinas ? RebotePinas : ReboteLatas) = 1.f;
			if (Img)
			{
				Img->RemoveFromParent();
			}
			Vuelos.RemoveAt(i);
			continue;
		}
		if (V.T < 0.f)
		{
			continue;	// espera su turno
		}
		const float T = V.T;
		// Pequeño "pop" al aparecer y luego vuelo acelerado en arco hacia el contador, encogiéndose.
		const float Pop = T < 0.15f ? FMath::Sin(T / 0.15f * PI * 0.5f) : 1.f;
		const float Viaje = FMath::Clamp((T - 0.12f) / 0.88f, 0.f, 1.f);
		const float E = Viaje * Viaje * (3.f - 2.f * Viaje);
		const FVector2D Hasta = PuntoEnHud(V.bPinas ? DestinoPinas.Get() : DestinoLatas.Get());
		const FVector2D Control = FMath::Lerp(V.Desde, Hasta, 0.35f) + FVector2D(0.f, -220.f);	// arco hacia arriba
		const FVector2D Pos = FMath::Lerp(FMath::Lerp(V.Desde, Control, E), FMath::Lerp(Control, Hasta, E), E);
		if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(Img->Slot))
		{
			S->SetPosition(Pos);
		}
		const float TamFinal = 84.f * EscalaHud / TamanoInicioVuelo;
		const float Escala = FMath::Lerp(1.f, TamFinal, E) * (0.6f + 0.4f * Pop);
		Img->SetRenderScale(FVector2D(Escala, Escala));
		Img->SetRenderTransformAngle(FMath::Sin(T * PI) * 25.f);
		Img->SetRenderOpacity(1.f);
	}
}
