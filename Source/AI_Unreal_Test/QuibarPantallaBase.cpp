#include "QuibarPantallaBase.h"
#include "QuibarButtonBase.h"

void UQuibarPantallaBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (BotonCTA)
	{
		BotonCTA->OnClickNative.AddUObject(this, &ThisClass::ManejarCTA);
	}
}

void UQuibarPantallaBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Pulso)
	{
		TiempoPulso += InDeltaTime;
		Pulso->SetRenderOpacity(0.6f + 0.4f * (0.5f + 0.5f * FMath::Sin(TiempoPulso * 3.f)));
	}
}

void UQuibarPantallaBase::Activar(APlayerController* PC)
{
	if (BotonCTA)
	{
		BotonCTA->EnfocarPara(PC);
	}
	NativeAlActivar();
	AlActivar();
}
