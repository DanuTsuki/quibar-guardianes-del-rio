#include "QuibarMenuRootWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Animation/WidgetAnimation.h"
#include "TimerManager.h"
#include "QuibarPlayerController.h"
#include "QuibarSelectorController.h"
#include "QuibarTransicionBase.h"

void UQuibarMenuRootWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	for (UWidget* Hijo : Pantallas->GetAllChildren())
	{
		if (UQuibarPantallaBase* P = Cast<UQuibarPantallaBase>(Hijo))
		{
			P->OnAccionPrincipal.AddDynamic(this, &ThisClass::ManejarAccionPrincipal);
			P->OnJugar.AddDynamic(this, &ThisClass::ManejarJugar);
		}
	}
}

void UQuibarMenuRootWidget::NativeConstruct()
{
	Super::NativeConstruct();
	IrAPantalla(EPantallaMenu::Atraccion, true);
}

void UQuibarMenuRootWidget::IrAPantalla(EPantallaMenu Destino, bool bInstantaneo)
{
	if (!Pantallas || static_cast<int32>(Destino) >= Pantallas->GetChildrenCount())
	{
		return;
	}

	UWorld* Mundo = GetWorld();
	if (Mundo)
	{
		Mundo->GetTimerManager().ClearTimer(TimerCambio);
	}
	Pendiente = Destino;

	if (bInstantaneo || !AnimFadeOut || !Mundo)
	{
		AplicarPendiente();
		return;
	}

	Pantallas->SetIsEnabled(false); // evita doble toque durante el fade
	PlayAnimation(AnimFadeOut);
	Mundo->GetTimerManager().SetTimer(TimerCambio,
		FTimerDelegate::CreateUObject(this, &ThisClass::AplicarPendiente), AnimFadeOut->GetEndTime(), false);
}

bool UQuibarMenuRootWidget::ProcesarTecla(const FKey& Tecla)
{
	if (!Pantallas)
	{
		return false;
	}
	UWorld* Mundo = GetWorld();
	if (Mundo && Mundo->GetTimerManager().IsTimerActive(TimerCambio))
	{
		return true; // en pleno fade
	}
	const bool bAtras = Tecla == EKeys::Escape || Tecla == EKeys::BackSpace || Tecla == EKeys::Gamepad_FaceButton_Right;
	switch (Actual)
	{
	case EPantallaMenu::Atraccion:
		if (Tecla == EKeys::Escape) { return false; } // deja salir del PIE
		IrAPantalla(EPantallaMenu::Preparar);
		return true;
	case EPantallaMenu::Mision:
		IrAPantalla(EPantallaMenu::Preparar);
		return true;
	case EPantallaMenu::Preparar:
		if (bAtras)
		{
			if (AQuibarSelectorController::bVieneDelSelector)
			{
				// Volver = regresar al selector de niveles (círculo + carga), no a la atracción.
				if (AQuibarPlayerController* PC = Cast<AQuibarPlayerController>(GetOwningPlayer()))
				{
					PC->VolverAlSelector();
				}
				return true;
			}
			IrAPantalla(EPantallaMenu::Atraccion);
			return true;
		}
		if (UQuibarTransicionBase::EstaOcupada())
		{
			return true;
		}
		if (UQuibarPantallaBase* P = Cast<UQuibarPantallaBase>(Pantallas->GetActiveWidget()))
		{
			return P->ProcesarTecla(Tecla);
		}
		return false;
	case EPantallaMenu::Resultado:
		IrAPantalla(EPantallaMenu::Atraccion);
		return true;
	}
	return false;
}

void UQuibarMenuRootWidget::AplicarPendiente()
{
	Actual = Pendiente;
	Pantallas->SetIsEnabled(true);
	Pantallas->SetActiveWidgetIndex(static_cast<int32>(Actual));

	if (AnimFadeIn)
	{
		PlayAnimation(AnimFadeIn);
	}
	else
	{
		Pantallas->SetRenderOpacity(1.f);
	}

	if (UQuibarPantallaBase* P = Cast<UQuibarPantallaBase>(Pantallas->GetActiveWidget()))
	{
		P->Activar(GetOwningPlayer());
	}
}

void UQuibarMenuRootWidget::ManejarAccionPrincipal()
{
	switch (Actual)
	{
	case EPantallaMenu::Atraccion: IrAPantalla(EPantallaMenu::Preparar); break;
	case EPantallaMenu::Mision:    IrAPantalla(EPantallaMenu::Preparar); break;
	case EPantallaMenu::Resultado: IrAPantalla(EPantallaMenu::Atraccion); break;
	default: break; // Preparar avanza por OnJugar
	}
}

void UQuibarMenuRootWidget::ManejarJugar(EDificultadQuibar Dificultad, FName Mapa)
{
	OnJugarSolicitado.Broadcast(Dificultad, Mapa);
}
