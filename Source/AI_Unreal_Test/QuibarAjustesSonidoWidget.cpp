#include "QuibarAjustesSonidoWidget.h"

#include "QuibarAudioSubsystem.h"
#include "QuibarGlifoWidget.h"
#include "QuibarUiHelpers.h"
#include "QuibarUiPack.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	const FLinearColor ColorPlaca(0.10f, 0.05f, 0.02f, 0.94f);
	const FLinearColor ColorFila(1.f, 1.f, 1.f, 0.f);
	const FLinearColor ColorFilaSel(1.f, 0.82f, 0.2f, 0.16f);
	const FLinearColor ColorTecla(0.32f, 0.18f, 0.08f, 1.f);
	const FLinearColor ColorTeclaSel(0.95f, 0.62f, 0.12f, 1.f);
	const FLinearColor ColorSegmentoVacio(0.22f, 0.13f, 0.06f, 1.f);
	const FLinearColor ColorSegmentoLleno(0.45f, 0.85f, 0.35f, 1.f);
	const FLinearColor ColorBoton(0.38f, 0.22f, 0.10f, 1.f);
	const FLinearColor ColorBotonListo(0.25f, 0.62f, 0.25f, 1.f);

	struct FDatosCanal { EQuibarCanalAudio Canal; const TCHAR* Nombre; };
	const FDatosCanal Canales[] = {
		{ EQuibarCanalAudio::General, TEXT("GENERAL") },
		{ EQuibarCanalAudio::Musica, TEXT("MÚSICA") },
		{ EQuibarCanalAudio::Ambiente, TEXT("AMBIENTE") },
		{ EQuibarCanalAudio::Efectos, TEXT("EFECTOS") },
		{ EQuibarCanalAudio::Interfaz, TEXT("INTERFAZ") },
	};

	/** Pincel de una textura del pack: Box (9 cortes, Margen = fracción de la textura) o imagen estirada (Margen 0). */
	FSlateBrush Pincel(UTexture2D* T, float Margen)
	{
		FSlateBrush B;
		B.SetResourceObject(T);
		B.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
		B.DrawAs = Margen > 0.f ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
		B.Margin = FMargin(Margen);
		return B;
	}

	/** Pone la textura `Nombre` del pack de ajustes en `B`; devuelve false si falta (queda el color plano de respaldo). */
	bool Vestir(UBorder* B, FName Nombre, float Margen)
	{
		UTexture2D* T = UQuibarUiPack::Get()->Aj(Nombre);
		if (!B || !T)
		{
			return false;
		}
		B->SetBrush(Pincel(T, Margen));
		B->SetBrushColor(FLinearColor::White);
		return true;
	}

	/** Imagen del pack de ajustes a un tamaño fijo, alineada dentro de un overlay. */
	void Decorar(UWidgetTree* Arbol, UOverlay* Ov, FName Nombre, float Ancho, float Alto, EHorizontalAlignment H, EVerticalAlignment V, const FMargin& Margen)
	{
		if (UTexture2D* T = UQuibarUiPack::Get()->Aj(Nombre))
		{
			QuibarUi::EnOverlay(Ov, QuibarUi::ImagenTam(Arbol, T, Ancho, Alto), H, V, Margen);
		}
	}

	/** Caja de color con un texto centrado (teclas − y +, botones de abajo). */
	UBorder* CajaTexto(UWidgetTree* Arbol, const FString& Texto, int32 Tamano, const FLinearColor& Color, float Ancho, float Alto,
		UHorizontalBox* Padre, const FMargin& Margen)
	{
		UBorder* B = QuibarUi::Panel(Arbol, Color, 16.f, QuibarUi::Crema, 2.f);
		B->SetHorizontalAlignment(HAlign_Center);
		B->SetVerticalAlignment(VAlign_Center);
		B->SetContent(QuibarUi::Texto(Arbol, Texto, Tamano, QuibarUi::Blanco));
		USizeBox* Caja = Arbol->ConstructWidget<USizeBox>();
		Caja->SetWidthOverride(Ancho);
		Caja->SetHeightOverride(Alto);
		Caja->AddChild(B);
		UHorizontalBoxSlot* S = Padre->AddChildToHorizontalBox(Caja);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(Margen);
		return B;
	}
}

void UQuibarAjustesSonidoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Construir();
}

void UQuibarAjustesSonidoWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		// En el menú no hay ambiente: se pone el del río mientras la pantalla está abierta para poder ajustarlo de oído.
		AmbienteAlAbrir = Audio->ObtenerAmbienteActual();
		if (AmbienteAlAbrir == EQuibarAmbiente::Ninguno)
		{
			Audio->CambiarAmbiente(EQuibarAmbiente::Rio, 0.6f);
		}
	}
	Refrescar();
}

void UQuibarAjustesSonidoWidget::Construir()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	// Lienzo de 1920x1080 escalado a la pantalla, con un velo oscuro que tapa el selector.
	UCanvasPanel* Fondo = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Fondo;
	{
		UBorder* Velo = QuibarUi::Panel(WidgetTree, FLinearColor(0.f, 0.f, 0.f, 0.62f), 0.f);
		UCanvasPanelSlot* S = Fondo->AddChildToCanvas(Velo);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}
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

	// Marco de madera (pack ajustes_sonido_quibar_ui, SourceArt/AjustesSonido) con la placa verde del título montada
	// sobre el borde de arriba y hojas en las esquinas. Si faltan las texturas queda la placa de color de antes.
	UOverlay* Marco = WidgetTree->ConstructWidget<UOverlay>();
	UBorder* Placa = QuibarUi::Panel(WidgetTree, ColorPlaca, 28.f, QuibarUi::Crema, 3.f);
	const bool bArte = Vestir(Placa, TEXT("Panel"), 0.12f);
	Placa->SetPadding(bArte ? FMargin(80.f, 110.f, 80.f, 46.f) : FMargin(56.f, 36.f, 56.f, 40.f));
	UVerticalBox* Columna = WidgetTree->ConstructWidget<UVerticalBox>();
	Placa->SetContent(Columna);
	QuibarUi::EnOverlay(Marco, Placa, HAlign_Fill, VAlign_Fill, FMargin(0.f, bArte ? 64.f : 0.f, 0.f, 0.f));
	{
		UCanvasPanelSlot* S = Raiz->AddChildToCanvas(Marco);
		S->SetAnchors(FAnchors(0.5f, 0.5f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetAutoSize(true);
	}

	auto Centrado = [Columna](UWidget* W, float Abajo)
	{
		UVerticalBoxSlot* S = Columna->AddChildToVerticalBox(W);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, 0.f, 0.f, Abajo));
	};
	if (bArte)
	{
		Decorar(WidgetTree, Marco, TEXT("HojasSupIzq"), 150.f, 150.f, HAlign_Left, VAlign_Top, FMargin(-40.f, 30.f, 0.f, 0.f));
		Decorar(WidgetTree, Marco, TEXT("HojasSupDer"), 150.f, 150.f, HAlign_Right, VAlign_Top, FMargin(0.f, 30.f, -40.f, 0.f));
		Decorar(WidgetTree, Marco, TEXT("HojasInfIzq"), 150.f, 150.f, HAlign_Left, VAlign_Bottom, FMargin(-40.f, 0.f, 0.f, -30.f));
		Decorar(WidgetTree, Marco, TEXT("HojasInfDer"), 150.f, 150.f, HAlign_Right, VAlign_Bottom, FMargin(0.f, 0.f, -40.f, -30.f));
		// Placa del título: 900x192 en la textura, a 940 de ancho (el texto queda dentro del rectángulo verde).
		UOverlay* Titulo = WidgetTree->ConstructWidget<UOverlay>();
		Decorar(WidgetTree, Titulo, TEXT("PlacaTitulo"), 940.f, 200.f, HAlign_Fill, VAlign_Fill, FMargin(0.f));
		QuibarUi::EnOverlay(Titulo, QuibarUi::Texto(WidgetTree, TEXT("AJUSTES DE SONIDO"), 56, QuibarUi::Dorado), HAlign_Center, VAlign_Center, FMargin(0.f, 0.f, 0.f, 6.f));
		QuibarUi::EnOverlay(Marco, Titulo, HAlign_Center, VAlign_Top);
	}
	else
	{
		Centrado(QuibarUi::Texto(WidgetTree, TEXT("AJUSTES DE SONIDO"), 64, QuibarUi::Dorado), 26.f);
	}

	// Filas: nombre · − · barra de 10 segmentos · + · porcentaje.
	for (const FDatosCanal& D : Canales)
	{
		FFilaCanal F;
		F.Canal = D.Canal;
		F.Fondo = QuibarUi::Panel(WidgetTree, ColorFila, 14.f);
		F.Fondo->SetPadding(bArte ? FMargin(34.f, 12.f) : FMargin(18.f, 8.f));
		UHorizontalBox* Fila = WidgetTree->ConstructWidget<UHorizontalBox>();
		F.Fondo->SetContent(Fila);

		USizeBox* Nombre = WidgetTree->ConstructWidget<USizeBox>();
		Nombre->SetWidthOverride(290.f);
		F.Etiqueta = QuibarUi::Texto(WidgetTree, D.Nombre, 40, QuibarUi::Crema, ETextJustify::Left);
		Nombre->AddChild(F.Etiqueta);
		Fila->AddChildToHorizontalBox(Nombre)->SetVerticalAlignment(VAlign_Center);

		F.Menos = CajaTexto(WidgetTree, TEXT("−"), 50, ColorTecla, 76.f, 70.f, Fila, FMargin(0.f, 0.f, 16.f, 0.f));
		for (int32 i = 0; i < NumSegmentos; ++i)
		{
			UBorder* Seg = QuibarUi::Panel(WidgetTree, ColorSegmentoVacio, 6.f);
			USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>();
			Caja->SetWidthOverride(bArte ? 50.f : 44.f);
			Caja->SetHeightOverride(bArte ? 30.f + 2.f * i : 22.f + 3.f * i);	// escalera: más alto = más fuerte
			Caja->AddChild(Seg);
			UHorizontalBoxSlot* S = Fila->AddChildToHorizontalBox(Caja);
			S->SetVerticalAlignment(VAlign_Bottom);
			S->SetPadding(FMargin(0.f, 0.f, 6.f, bArte ? 12.f : 14.f));
			F.Segmentos.Add(Seg);
		}
		F.Mas = CajaTexto(WidgetTree, TEXT("+"), 50, ColorTecla, 76.f, 70.f, Fila, FMargin(10.f, 0.f, 0.f, 0.f));
		if (bArte)
		{
			// Las teclas − y + del pack ya traen el símbolo dibujado: sin texto y cuadradas.
			for (UBorder* B : { F.Menos.Get(), F.Mas.Get() })
			{
				B->SetContent(nullptr);
				if (USizeBox* Caja = Cast<USizeBox>(B->GetParent()))
				{
					Caja->SetWidthOverride(76.f);
					Caja->SetHeightOverride(76.f);
				}
			}
		}

		USizeBox* Pct = WidgetTree->ConstructWidget<USizeBox>();
		Pct->SetWidthOverride(170.f);
		F.Porcentaje = QuibarUi::Texto(WidgetTree, TEXT("100 %"), 40, QuibarUi::Blanco, ETextJustify::Right);
		Pct->AddChild(F.Porcentaje);
		UHorizontalBoxSlot* SP = Fila->AddChildToHorizontalBox(Pct);
		SP->SetVerticalAlignment(VAlign_Center);
		SP->SetPadding(FMargin(14.f, 0.f, 0.f, 0.f));

		Columna->AddChildToVerticalBox(F.Fondo)->SetPadding(FMargin(0.f, bArte ? 5.f : 4.f));
		Filas.Add(F);
	}

	// Botones de abajo.
	UHorizontalBox* Botones = WidgetTree->ConstructWidget<UHorizontalBox>();
	BotonRestablecer = CajaTexto(WidgetTree, TEXT("RESTABLECER"), 40, ColorBoton, 400.f, 100.f, Botones, FMargin(0.f, 0.f, 40.f, 0.f));
	BotonListo = CajaTexto(WidgetTree, TEXT("¡LISTO!"), 46, ColorBotonListo, 400.f, 100.f, Botones, FMargin(0.f));
	if (bArte)
	{
		Vestir(BotonRestablecer, TEXT("BtnMadera"), 0.3f);
		Vestir(BotonListo, TEXT("BtnVerde"), 0.3f);
		BotonRestablecer->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		BotonListo->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	}
	{
		UVerticalBoxSlot* S = Columna->AddChildToVerticalBox(Botones);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, bArte ? 24.f : 30.f, 0.f, bArte ? 8.f : 14.f));
	}
	// Barra de ayuda con los glifos del dispositivo en uso (teclado, Xbox o PlayStation; cambian solos al usar otro).
	// En el mismo lugar aparece el aviso de "restablecidos" un momento.
	UOverlay* Pie = WidgetTree->ConstructWidget<UOverlay>();
	UHorizontalBox* Ayuda = WidgetTree->ConstructWidget<UHorizontalBox>();
	auto Pieza = [Ayuda](UWidget* W, float Derecha)
	{
		if (W)
		{
			UHorizontalBoxSlot* S = Ayuda->AddChildToHorizontalBox(W);
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.f, 0.f, Derecha, 0.f));
		}
	};
	Pieza(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Mover, 0.9f, false, true), 10.f);
	Pieza(QuibarUi::Texto(WidgetTree, TEXT("elegir y ajustar"), 28, QuibarUi::Crema), 34.f);
	Pieza(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Aceptar, 0.9f, false, true), 10.f);
	Pieza(QuibarUi::Texto(WidgetTree, TEXT("pulsar"), 28, QuibarUi::Crema), 34.f);
	Pieza(UQuibarGlifoWidget::Crear(WidgetTree, EQuibarAccionUi::Volver, 0.9f, false, true), 10.f);
	Pieza(QuibarUi::Texto(WidgetTree, TEXT("guardar y salir"), 28, QuibarUi::Crema), 0.f);
	BarraAyuda = Ayuda;
	QuibarUi::EnOverlay(Pie, Ayuda, HAlign_Center, VAlign_Center);
	TxtAviso = QuibarUi::Texto(WidgetTree, TEXT(""), 30, QuibarUi::Verde);
	TxtAviso->SetVisibility(ESlateVisibility::Collapsed);
	QuibarUi::EnOverlay(Pie, TxtAviso, HAlign_Center, VAlign_Center);
	USizeBox* AltoPie = WidgetTree->ConstructWidget<USizeBox>();
	AltoPie->SetHeightOverride(56.f);	// la barra y el aviso ocupan lo mismo: no salta el resto al cambiar
	AltoPie->AddChild(Pie);
	Centrado(AltoPie, 0.f);
}

int32 UQuibarAjustesSonidoWidget::PasoActual(int32 Fila) const
{
	const UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this);
	return Audio && Filas.IsValidIndex(Fila) ? FMath::RoundToInt(Audio->ObtenerVolumen(Filas[Fila].Canal) * NumSegmentos) : NumSegmentos;
}

void UQuibarAjustesSonidoWidget::Refrescar()
{
	for (int32 f = 0; f < Filas.Num(); ++f)
	{
		const FFilaCanal& F = Filas[f];
		const int32 Paso = PasoActual(f);
		const bool bSel = Seleccion == f;
		F.Etiqueta->SetColorAndOpacity(FSlateColor(bSel ? QuibarUi::Dorado : QuibarUi::Crema));
		F.Porcentaje->SetColorAndOpacity(FSlateColor(bSel ? QuibarUi::Dorado : QuibarUi::Crema));
		// Con el arte del pack se cambia la textura; si falta, el color plano de antes.
		if (!Vestir(F.Fondo, bSel ? TEXT("FilaSel") : TEXT("Fila"), 0.2f))
		{
			F.Fondo->SetBrushColor(bSel ? ColorFilaSel : ColorFila);
		}
		if (!Vestir(F.Menos, bSel ? TEXT("MenosSel") : TEXT("Menos"), 0.f))
		{
			F.Menos->SetBrushColor(bSel ? ColorTeclaSel : ColorTecla);
		}
		if (!Vestir(F.Mas, bSel ? TEXT("MasSel") : TEXT("Mas"), 0.f))
		{
			F.Mas->SetBrushColor(bSel ? ColorTeclaSel : ColorTecla);
		}
		for (int32 i = 0; i < F.Segmentos.Num(); ++i)
		{
			if (!Vestir(F.Segmentos[i], i < Paso ? TEXT("SegLleno") : TEXT("SegVacio"), 0.f))
			{
				F.Segmentos[i]->SetBrushColor(i < Paso ? ColorSegmentoLleno : ColorSegmentoVacio);
			}
		}
		F.Porcentaje->SetText(FText::FromString(Paso == 0 ? TEXT("MUDO") : FString::Printf(TEXT("%d %%"), Paso * 10)));
	}
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	if (P->Aj(TEXT("BtnMadera")) && P->Aj(TEXT("BtnVerde")))
	{
		// Con arte: el marcado se ve más grande y claro; el otro, un poco apagado.
		auto Marcar = [](UBorder* B, bool bSel)
		{
			B->SetBrushColor(bSel ? FLinearColor::White : FLinearColor(0.78f, 0.78f, 0.78f, 1.f));
			B->SetRenderScale(FVector2D(bSel ? 1.07f : 1.f));
		};
		Marcar(BotonRestablecer, Seleccion == IndiceRestablecer);
		Marcar(BotonListo, Seleccion == IndiceListo);
	}
	else
	{
		BotonRestablecer->SetBrushColor(Seleccion == IndiceRestablecer ? ColorTeclaSel : ColorBoton);
		BotonListo->SetBrushColor(Seleccion == IndiceListo ? ColorTeclaSel : ColorBotonListo);
	}
}

void UQuibarAjustesSonidoWidget::Sonar(EQuibarSonido Sonido)
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(Sonido);
	}
}

void UQuibarAjustesSonidoWidget::Previsualizar(EQuibarCanalAudio Canal)
{
	// Música y ambiente ya se están oyendo; los efectos y la interfaz necesitan un ejemplo al cambiar.
	if (Canal == EQuibarCanalAudio::Efectos)
	{
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReiniciarCombo(EQuibarSonido::Pina);
		}
		Sonar(EQuibarSonido::Pina);
	}
	else
	{
		Sonar(EQuibarSonido::UI_Mover);
	}
}

void UQuibarAjustesSonidoWidget::FijarPaso(int32 Fila, int32 Paso)
{
	UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this);
	if (!Audio || !Filas.IsValidIndex(Fila))
	{
		return;
	}
	Paso = FMath::Clamp(Paso, 0, NumSegmentos);
	if (Paso == PasoActual(Fila))
	{
		Sonar(EQuibarSonido::UI_Bloqueado);	// ya está en el tope
		return;
	}
	Audio->FijarVolumen(Filas[Fila].Canal, Paso / static_cast<float>(NumSegmentos));
	Previsualizar(Filas[Fila].Canal);
	Refrescar();
}

void UQuibarAjustesSonidoWidget::Ajustar(int32 Fila, int32 Pasos)
{
	FijarPaso(Fila, PasoActual(Fila) + Pasos);
}

void UQuibarAjustesSonidoWidget::Mover(int32 Delta)
{
	// Filas 0..4 y luego la fila de botones (Restablecer / Listo cuentan como una sola fila al subir y bajar).
	int32 Fila = FMath::Min(Seleccion, IndiceRestablecer);
	Fila = FMath::Clamp(Fila + Delta, 0, IndiceRestablecer);
	// Al bajar a la fila de botones se marca ¡LISTO!; si ya estaba en un botón, se queda en ese.
	const int32 Nueva = Fila != IndiceRestablecer ? Fila : (Seleccion >= IndiceRestablecer ? Seleccion : IndiceListo);
	if (Nueva != Seleccion)
	{
		Seleccion = Nueva;
		Sonar(EQuibarSonido::UI_Mover);
		Refrescar();
	}
}

void UQuibarAjustesSonidoWidget::Activar(int32 Indice)
{
	if (Indice == IndiceRestablecer)
	{
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->RestablecerAjustes();
		}
		Sonar(EQuibarSonido::UI_Confirmar);
		TxtAviso->SetText(FText::FromString(TEXT("Volúmenes de fábrica restablecidos")));
		TxtAviso->SetVisibility(ESlateVisibility::HitTestInvisible);
		BarraAyuda->SetVisibility(ESlateVisibility::Collapsed);
		Aviso = 2.5f;
		Refrescar();
	}
	else if (Indice == IndiceListo)
	{
		Cerrar();
	}
}

void UQuibarAjustesSonidoWidget::Cerrar()
{
	if (bCerrado)
	{
		return;
	}
	bCerrado = true;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->GuardarAjustes();
		Audio->ReproducirSFX(EQuibarSonido::UI_Confirmar);
		if (AmbienteAlAbrir == EQuibarAmbiente::Ninguno)
		{
			Audio->CambiarAmbiente(EQuibarAmbiente::Ninguno, 0.6f);
		}
	}
	RemoveFromParent();
	OnCerrado.Broadcast();
}

void UQuibarAjustesSonidoWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Inactivo += InDeltaTime;
	if (SegundosInactividad > 0.f && Inactivo >= SegundosInactividad)
	{
		Cerrar();
		return;
	}
	if (Aviso > 0.f)
	{
		Aviso -= InDeltaTime;
		if (Aviso <= 0.f)
		{
			TxtAviso->SetVisibility(ESlateVisibility::Collapsed);
			BarraAyuda->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

FReply UQuibarAjustesSonidoWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	Inactivo = 0.f;
	const FKey K = InKeyEvent.GetKey();
	const bool bEnBotones = Seleccion >= IndiceRestablecer;
	if (K == EKeys::Up || K == EKeys::W || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up)
	{
		Mover(-1);
	}
	else if (K == EKeys::Down || K == EKeys::S || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down)
	{
		Mover(+1);
	}
	else if (K == EKeys::Left || K == EKeys::A || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left)
	{
		if (bEnBotones) { if (Seleccion != IndiceRestablecer) { Seleccion = IndiceRestablecer; Sonar(EQuibarSonido::UI_Mover); Refrescar(); } }
		else { Ajustar(Seleccion, -1); }
	}
	else if (K == EKeys::Right || K == EKeys::D || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right)
	{
		if (bEnBotones) { if (Seleccion != IndiceListo) { Seleccion = IndiceListo; Sonar(EQuibarSonido::UI_Mover); Refrescar(); } }
		else { Ajustar(Seleccion, +1); }
	}
	else if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (bEnBotones) { Activar(Seleccion); }
		else { Mover(+1); }	// en una fila, aceptar baja a la siguiente
	}
	else if (K == EKeys::Escape || K == EKeys::BackSpace || K == EKeys::Tab || K == EKeys::Gamepad_FaceButton_Right
		|| K == EKeys::Gamepad_FaceButton_Top || K == EKeys::Gamepad_Special_Right)
	{
		Cerrar();
	}
	else
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}
	return FReply::Handled();
}

bool UQuibarAjustesSonidoWidget::Pulsar(const FVector2D& PosPantalla)
{
	Inactivo = 0.f;
	auto Debajo = [&PosPantalla](const UWidget* W) { return W && W->GetCachedGeometry().IsUnderLocation(PosPantalla); };
	for (int32 f = 0; f < Filas.Num(); ++f)
	{
		const FFilaCanal& F = Filas[f];
		if (Debajo(F.Menos)) { Seleccion = f; Ajustar(f, -1); return true; }
		if (Debajo(F.Mas)) { Seleccion = f; Ajustar(f, +1); return true; }
		for (int32 i = 0; i < F.Segmentos.Num(); ++i)
		{
			if (Debajo(F.Segmentos[i]))
			{
				Seleccion = f;
				// Tocar el segmento que ya es el último encendido lo apaga (así se llega a 0 con el dedo).
				FijarPaso(f, PasoActual(f) == i + 1 ? i : i + 1);
				return true;
			}
		}
		if (Debajo(F.Fondo)) { Seleccion = f; Sonar(EQuibarSonido::UI_Mover); Refrescar(); return true; }
	}
	if (Debajo(BotonRestablecer)) { Seleccion = IndiceRestablecer; Activar(IndiceRestablecer); return true; }
	if (Debajo(BotonListo)) { Seleccion = IndiceListo; Activar(IndiceListo); return true; }
	return false;
}

FReply UQuibarAjustesSonidoWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Pulsar(InMouseEvent.GetScreenSpacePosition());
	return FReply::Handled();
}

FReply UQuibarAjustesSonidoWidget::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	Pulsar(InGestureEvent.GetScreenSpacePosition());
	return FReply::Handled();
}
