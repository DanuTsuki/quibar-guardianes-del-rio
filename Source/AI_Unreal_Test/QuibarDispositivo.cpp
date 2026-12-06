#include "QuibarDispositivo.h"

#include "QuibarUiPack.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"

namespace QuibarDispositivoPriv
{
	TMap<int32, EQuibarDispositivo> MandosSdl;	// id de dispositivo de Unreal -> familia (solo los que lee SDL3)
	EQuibarDispositivo Ultimo = EQuibarDispositivo::Teclado;
	EQuibarDispositivo UltimoMando = EQuibarDispositivo::Xbox;
	bool bHuboMando = false;
	bool bHuboEntrada = false;
	uint32 VersionActual = 1;

	void Cambiar(EQuibarDispositivo Nuevo)
	{
		if (Nuevo != EQuibarDispositivo::Teclado && (Nuevo != UltimoMando || !bHuboMando))
		{
			UltimoMando = Nuevo;
			bHuboMando = true;
			++VersionActual;
		}
		if (Nuevo != Ultimo)
		{
			Ultimo = Nuevo;
			++VersionActual;
		}
	}

	void Anotar(const FKey& Tecla, FInputDeviceId Dispositivo)
	{
		if (Tecla.IsMouseButton() || Tecla.IsTouch())
		{
			return;	// el ratón no cambia los glifos (el kiosco puede tenerlo conectado sin usarlo)
		}
		bHuboEntrada = true;
		if (Tecla.IsGamepadKey())
		{
			const EQuibarDispositivo* Familia = MandosSdl.Find(Dispositivo.GetId());
			Cambiar(Familia ? *Familia : EQuibarDispositivo::Xbox);
		}
		else
		{
			Cambiar(EQuibarDispositivo::Teclado);
		}
	}

	class FProcesador : public IInputProcessor
	{
	public:
		virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Evento) override
		{
			Anotar(Evento.GetKey(), Evento.GetInputDeviceId());
			return false;
		}
		virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Evento) override
		{
			// Solo un movimiento claro del stick (la deriva de un mando en reposo no debe cambiar los glifos).
			if (FMath::Abs(Evento.GetAnalogValue()) > 0.5f)
			{
				Anotar(Evento.GetKey(), Evento.GetInputDeviceId());
			}
			return false;
		}
		virtual const TCHAR* GetDebugName() const override { return TEXT("QuibarDispositivo"); }
	};

	TSharedPtr<FProcesador> Procesador;

	/** Sin entrada todavía: el mando conectado (SDL primero) o el teclado. */
	EQuibarDispositivo Inicial()
	{
		for (const TPair<int32, EQuibarDispositivo>& Par : MandosSdl)
		{
			return Par.Value;
		}
		if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached())
		{
			return EQuibarDispositivo::Xbox;
		}
		return EQuibarDispositivo::Teclado;
	}
}

void QuibarDispositivo::Registrar()
{
	using namespace QuibarDispositivoPriv;
	if (!Procesador && FSlateApplication::IsInitialized())
	{
		Procesador = MakeShared<FProcesador>();
		FSlateApplication::Get().RegisterInputPreProcessor(Procesador);
	}
}

void QuibarDispositivo::Quitar()
{
	using namespace QuibarDispositivoPriv;
	if (Procesador && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Procesador);
	}
	Procesador.Reset();
}

EQuibarDispositivo QuibarDispositivo::Actual()
{
	using namespace QuibarDispositivoPriv;
	Registrar();	// por si el módulo arrancó antes que Slate
	if (!bHuboEntrada)
	{
		Cambiar(Inicial());
	}
	return QuibarDispositivoPriv::Ultimo;
}

EQuibarDispositivo QuibarDispositivo::MandoActual()
{
	using namespace QuibarDispositivoPriv;
	const EQuibarDispositivo A = Actual();
	if (A != EQuibarDispositivo::Teclado)
	{
		return A;
	}
	if (bHuboMando)
	{
		return QuibarDispositivoPriv::UltimoMando;
	}
	for (const TPair<int32, EQuibarDispositivo>& Par : MandosSdl)
	{
		return Par.Value;
	}
	return EQuibarDispositivo::Xbox;
}

uint32 QuibarDispositivo::Version()
{
	Actual();
	return QuibarDispositivoPriv::VersionActual;
}

void QuibarDispositivo::RegistrarMandoSdl(int32 IdDispositivo, EQuibarDispositivo Familia)
{
	QuibarDispositivoPriv::MandosSdl.Add(IdDispositivo, Familia);
	++QuibarDispositivoPriv::VersionActual;	// los glifos "solo mando" cambian al conectar uno
}

void QuibarDispositivo::QuitarMandoSdl(int32 IdDispositivo)
{
	QuibarDispositivoPriv::MandosSdl.Remove(IdDispositivo);
	++QuibarDispositivoPriv::VersionActual;
}

UTexture2D* QuibarDispositivo::Glifo(EQuibarAccionUi Accion, EQuibarDispositivo Dispositivo, FVector2D& OutTamano)
{
	const UQuibarUiPack* P = UQuibarUiPack::Get();
	const bool bPlay = Dispositivo == EQuibarDispositivo::PlayStation;
	switch (Accion)
	{
	case EQuibarAccionUi::Aceptar:
		if (Dispositivo == EQuibarDispositivo::Teclado) { OutTamano = FVector2D(88.f, 34.f); return P->TeclaEspacio; }
		OutTamano = FVector2D(40.f, 40.f);
		return bPlay && P->GlifoPSCruz ? P->GlifoPSCruz.Get() : P->MandoA.Get();
	case EQuibarAccionUi::Volver:
		if (Dispositivo == EQuibarDispositivo::Teclado) { OutTamano = FVector2D(40.f, 38.f); return P->TeclaEsc; }
		OutTamano = FVector2D(40.f, 40.f);
		return bPlay && P->GlifoPSCirculo ? P->GlifoPSCirculo.Get() : P->MandoB.Get();
	case EQuibarAccionUi::Mover:
	default:
		if (Dispositivo == EQuibarDispositivo::Teclado) { OutTamano = FVector2D(66.f, 44.f); return P->GlifoFlechas; }
		OutTamano = FVector2D(44.f, 44.f);
		// PlayStation: la palanca izquierda (así se mueve Quíbar); los demás mandos, la cruceta.
		return bPlay && P->GlifoPSPalanca ? P->GlifoPSPalanca.Get() : P->GlifoCruceta.Get();
	}
}

FString QuibarDispositivo::Nombre(EQuibarAccionUi Accion, EQuibarDispositivo Dispositivo)
{
	switch (Accion)
	{
	case EQuibarAccionUi::Aceptar:
		return Dispositivo == EQuibarDispositivo::Teclado ? TEXT("ESPACIO") : Dispositivo == EQuibarDispositivo::PlayStation ? TEXT("botón X") : TEXT("botón A");
	case EQuibarAccionUi::Volver:
		return Dispositivo == EQuibarDispositivo::Teclado ? TEXT("ESC") : Dispositivo == EQuibarDispositivo::PlayStation ? TEXT("botón O") : TEXT("botón B");
	case EQuibarAccionUi::Mover:
	default:
		return Dispositivo == EQuibarDispositivo::Teclado ? TEXT("FLECHAS") : Dispositivo == EQuibarDispositivo::PlayStation ? TEXT("PALANCA") : TEXT("CRUCETA");
	}
}
