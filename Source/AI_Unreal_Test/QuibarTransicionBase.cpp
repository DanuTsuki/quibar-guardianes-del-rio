#include "QuibarTransicionBase.h"

#include "QuibarDatosCuriosos.h"
#include "QuibarPantallaCargaWidget.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

bool UQuibarTransicionBase::bEntrada = false;
bool UQuibarTransicionBase::bOcupada = false;

void UQuibarTransicionBase::NativeConstruct()
{
	Super::NativeConstruct();

	if (Img_Iris)
	{
		if (MaterialIris)
		{
			Img_Iris->SetBrushFromMaterial(MaterialIris);
		}
		MID = Img_Iris->GetDynamicMaterial();
	}

	if (bEntrada)
	{
		// Llegamos de otro mapa: pantalla apagada + carga; tras un momento se abre el círculo.
		bEntrada = false;
		bOcupada = true;
		Estado = EEstado::CargaEntrada;
		T = 0.f;
		PonerRadio(0.f);
		// El mismo dato que se vio al salir; si el mapa se abrió sin pasar por una transición, uno nuevo del nivel actual.
		const int32 Nivel = QuibarDatosCuriosos::NivelDeMapa(UGameplayStatics::GetCurrentLevelName(this, true));
		int32 Dato = QuibarDatosCuriosos::TomarPendiente();
		if (Dato < 0)
		{
			Dato = QuibarDatosCuriosos::Elegir(Nivel);
		}
		PonerPantallaCarga(Nivel, Dato, 0.5f, 1.f); // la llegada llena la segunda mitad de la barra
		MostrarCarga(true);
	}
	else
	{
		Estado = EEstado::Reposo;
		bOcupada = false;
		PonerRadio(RadioAbierto);
		MostrarCarga(false);
		if (Img_Iris)
		{
			Img_Iris->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UQuibarTransicionBase::NativeDestruct()
{
	// Si el mapa cambia en plena salida, bOcupada se limpia en el widget del mapa nuevo.
	Super::NativeDestruct();
}

void UQuibarTransicionBase::PonerRadio(float R)
{
	if (MID)
	{
		MID->SetScalarParameterValue(TEXT("Radio"), R);
	}
}

void UQuibarTransicionBase::MostrarCarga(bool bVer)
{
	if (PanelCarga)
	{
		PanelCarga->SetVisibility(bVer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UQuibarTransicionBase::PonerPantallaCarga(int32 Nivel, int32 Dato, float ProgresoDesde, float ProgresoHasta)
{
	UCanvasPanel* Lienzo = Cast<UCanvasPanel>(PanelCarga);
	if (!Lienzo)
	{
		return;
	}
	if (!PantallaCarga)
	{
		PantallaCarga = CreateWidget<UQuibarPantallaCargaWidget>(this, UQuibarPantallaCargaWidget::StaticClass());
		if (!PantallaCarga)
		{
			return;
		}
		// Cubre todo el panel de carga (fondo, logo y textos antiguos de WBP_Transicion quedan debajo, sin verse).
		UCanvasPanelSlot* Hueco = Lienzo->AddChildToCanvas(PantallaCarga);
		Hueco->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		Hueco->SetOffsets(FMargin(0.f));
		Hueco->SetZOrder(100);
		for (UWidget* Hijo : Lienzo->GetAllChildren())
		{
			if (Hijo != PantallaCarga)
			{
				Hijo->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
	PantallaCarga->Preparar(Nivel, Dato, FText::GetEmpty());
	PantallaCarga->IniciarProgreso(ProgresoDesde, ProgresoHasta, FMath::Max(SegundosCarga, 0.1f));
}

void UQuibarTransicionBase::IrAMapa(FName Mapa, const FString& Opciones)
{
	if (Estado != EEstado::Reposo)
	{
		return;
	}
	// Dato de la pantalla de carga: del nivel al que se va (cualquiera si se va al selector), sin repetir en la sesión.
	NivelDestino = QuibarDatosCuriosos::NivelDeMapa(Mapa.ToString());
	IndiceDato = QuibarDatosCuriosos::ElegirPendiente(NivelDestino);
	Destino = Mapa;
	OpcionesDestino = Opciones;
	Estado = EEstado::Cerrando;
	bOcupada = true;
	T = 0.f;
	if (Img_Iris)
	{
		Img_Iris->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	PonerRadio(RadioAbierto);
}

void UQuibarTransicionBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Estado == EEstado::Reposo)
	{
		return;
	}
	T += InDeltaTime;

	switch (Estado)
	{
	case EEstado::Cerrando:
	{
		const float A = FMath::Clamp(T / SegundosCerrar, 0.f, 1.f);
		PonerRadio(RadioAbierto * (1.f - A * A * (3.f - 2.f * A))); // smoothstep
		if (A >= 1.f)
		{
			PonerRadio(0.f);
			PonerPantallaCarga(NivelDestino, IndiceDato, 0.f, 0.5f); // la salida llena la primera mitad de la barra
			MostrarCarga(true);
			bEntrada = true;
			Estado = EEstado::CargaSalida;
			T = 0.f;
		}
		break;
	}
	case EEstado::CargaSalida:
		if (T >= SegundosCarga)
		{
			UGameplayStatics::OpenLevel(this, Destino, true, OpcionesDestino);
			Estado = EEstado::Reposo; // el widget se destruye con el mapa
		}
		break;
	case EEstado::CargaEntrada:
		if (T >= SegundosCarga)
		{
			MostrarCarga(false);
			Estado = EEstado::Abriendo;
			T = 0.f;
		}
		break;
	case EEstado::Abriendo:
	{
		const float A = FMath::Clamp(T / SegundosAbrir, 0.f, 1.f);
		PonerRadio(RadioAbierto * (A * A * (3.f - 2.f * A)));
		if (A >= 1.f)
		{
			if (Img_Iris)
			{
				Img_Iris->SetVisibility(ESlateVisibility::Collapsed);
			}
			Estado = EEstado::Reposo;
			bOcupada = false;
		}
		break;
	}
	default:
		break;
	}
}
