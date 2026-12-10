#include "QuibarButtonBase.h"
#include "QuibarAudioSubsystem.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

void UQuibarButtonBase::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (Etiqueta && !Texto.IsEmpty())
	{
		Etiqueta->SetText(Texto);
	}
	if (Etiqueta && TamanoFuente > 0.f)
	{
		FSlateFontInfo Fuente = Etiqueta->GetFont();
		Fuente.Size = TamanoFuente;
		Etiqueta->SetFont(Fuente);
	}
	if (Boton)
	{
		Boton->SetIsEnabled(!bBloqueado);
	}
	AplicarColor();
}

void UQuibarButtonBase::AplicarColor()
{
	if (!Fondo)
	{
		return;
	}
	if (TexturaNormal)
	{
		UTexture2D* Textura = (bSeleccionado && TexturaSeleccionada) ? TexturaSeleccionada.Get() : TexturaNormal.Get();
		FSlateBrush Pincel;
		Pincel.SetResourceObject(Textura);
		Pincel.DrawAs = ESlateBrushDrawType::Image;
		Pincel.ImageSize = FVector2D(Textura->GetSizeX(), Textura->GetSizeY());
		Fondo->SetBrush(Pincel);
		Fondo->SetColorAndOpacity(bBloqueado ? FLinearColor(1.f, 1.f, 1.f, 0.45f) : FLinearColor::White);
		return;
	}
	FLinearColor Color = bSeleccionado ? ColorFondoSeleccionado : ColorFondo;
	if (bBloqueado)
	{
		Color.A *= 0.45f;
	}
	Fondo->SetColorAndOpacity(Color);
	FSlateBrush Pincel = Fondo->GetBrush();
	Pincel.OutlineSettings.Color = FSlateColor(ColorBorde);
	Fondo->SetBrush(Pincel);
}

void UQuibarButtonBase::SetSeleccionado(bool bSel)
{
	// Solo suena al mover la selección, no al armar la pantalla.
	if (bSel && !bSeleccionado && bUsaSeleccion)
	{
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::UI_Mover);
		}
	}
	bUsaSeleccion = true;
	bSeleccionado = bSel;
	SetRenderOpacity(bSel ? 1.f : OpacidadNoSeleccionado);
	AplicarColor();
}

void UQuibarButtonBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// La acción ocurre al soltar dentro del botón (táctil y ratón).
	Boton->IsFocusable = false; // evita el recuadro de foco de Slate; la navegación va por ProcesarTecla
	Boton->SetClickMethod(EButtonClickMethod::PreciseClick);
	Boton->SetTouchMethod(EButtonTouchMethod::PreciseTap);
	Boton->OnClicked.AddDynamic(this, &ThisClass::ManejarClick);
	Boton->OnPressed.AddDynamic(this, &ThisClass::ManejarPresionado);
	Boton->OnReleased.AddDynamic(this, &ThisClass::ManejarSoltado);
	if (IndicadorFoco)
	{
		IndicadorFoco->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UQuibarButtonBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	TiempoPulso += InDeltaTime;
	float Objetivo = bPresionado ? EscalaPresionado : (bConFoco ? EscalaFoco : 1.f);
	if (bUsaSeleccion && bSeleccionado && !bPresionado)
	{
		Objetivo = EscalaSeleccionado;
	}
	if (bPulsar && !bPresionado)
	{
		Objetivo += 0.03f * FMath::Sin(TiempoPulso * 3.2f);
	}
	else if (EscalaActual == Objetivo)
	{
		return;
	}
	EscalaActual = FMath::FInterpTo(EscalaActual, Objetivo, InDeltaTime, VelocidadEscala);
	if (FMath::IsNearlyEqual(EscalaActual, Objetivo, 0.002f))
	{
		EscalaActual = Objetivo;
	}
	SetRenderScale(FVector2D(EscalaActual));
}

void UQuibarButtonBase::NativeOnAddedToFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnAddedToFocusPath(InFocusEvent);
	// Un toque o clic también da foco con causa Mouse: se ignora para que no quede agrandado.
	bConFoco = InFocusEvent.GetCause() != EFocusCause::Mouse;
	if (IndicadorFoco && bConFoco)
	{
		IndicadorFoco->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UQuibarButtonBase::NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent)
{
	Super::NativeOnRemovedFromFocusPath(InFocusEvent);
	bConFoco = false;
	if (IndicadorFoco)
	{
		IndicadorFoco->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UQuibarButtonBase::EnfocarPara(APlayerController* PC)
{
	// Sin foco de Slate: la entrada va por el preprocesador (ver ProcesarTecla). Se conserva por compatibilidad.
	(void)PC;
}

void UQuibarButtonBase::SetHabilitado(bool bHabilitado)
{
	if (Boton)
	{
		Boton->SetIsEnabled(bHabilitado);
	}
}

void UQuibarButtonBase::ManejarClick()
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(bBloqueado ? EQuibarSonido::UI_Bloqueado : EQuibarSonido::UI_Confirmar);
	}
	OnClick.Broadcast();
	OnClickNative.Broadcast();
}

void UQuibarButtonBase::ManejarPresionado() { bPresionado = true; }
void UQuibarButtonBase::ManejarSoltado() { bPresionado = false; }
