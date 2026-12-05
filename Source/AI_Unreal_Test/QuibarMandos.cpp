#include "QuibarMandos.h"
#include "QuibarDispositivo.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformProcess.h"
#include "IInputDevice.h"
#include "IInputDeviceModule.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

THIRD_PARTY_INCLUDES_START
#include <SDL3/SDL.h>
THIRD_PARTY_INCLUDES_END

DEFINE_LOG_CATEGORY_STATIC(LogQuibarMandos, Log, All);

namespace QuibarMandosPriv
{
	constexpr float ZonaMuerta = 0.12f;        // deriva de sticks gastados
	constexpr float UmbralStick = 0.5f;        // stick como boton (menus)
	constexpr float UmbralGatillo = 0.12f;
	constexpr double EsperaRepeticion = 0.2;   // mismos tiempos que usa Unreal
	constexpr double CadaRepeticion = 0.1;
	constexpr double CadaBusqueda = 1.0;

	// Botones "virtuales" del mando: primero los fisicos, luego sticks y gatillos como botones.
	enum EBoton
	{
		Abajo, Derecha, Izquierda, Arriba, Select, Start, StickI, StickD, HombroI, HombroD,
		CruzArriba, CruzAbajo, CruzIzq, CruzDer,
		IArriba, IAbajo, IIzq, IDer, DArriba, DAbajo, DIzq, DDer, GatilloI, GatilloD,
		Total
	};

	static FName Tecla(int32 B)
	{
		static const FName Teclas[Total] = {
			FGamepadKeyNames::FaceButtonBottom, FGamepadKeyNames::FaceButtonRight,
			FGamepadKeyNames::FaceButtonLeft, FGamepadKeyNames::FaceButtonTop,
			FGamepadKeyNames::SpecialLeft, FGamepadKeyNames::SpecialRight,
			FGamepadKeyNames::LeftThumb, FGamepadKeyNames::RightThumb,
			FGamepadKeyNames::LeftShoulder, FGamepadKeyNames::RightShoulder,
			FGamepadKeyNames::DPadUp, FGamepadKeyNames::DPadDown, FGamepadKeyNames::DPadLeft, FGamepadKeyNames::DPadRight,
			FGamepadKeyNames::LeftStickUp, FGamepadKeyNames::LeftStickDown, FGamepadKeyNames::LeftStickLeft, FGamepadKeyNames::LeftStickRight,
			FGamepadKeyNames::RightStickUp, FGamepadKeyNames::RightStickDown, FGamepadKeyNames::RightStickLeft, FGamepadKeyNames::RightStickRight,
			FGamepadKeyNames::LeftTriggerThreshold, FGamepadKeyNames::RightTriggerThreshold };
		return Teclas[B];
	}

	// Mismo orden que los primeros valores de EBoton.
	static const SDL_GamepadButton Fisicos[] = {
		SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
		SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
		SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
		SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT };
	static_assert(UE_ARRAY_COUNT(Fisicos) == IArriba, "Fisicos y EBoton deben coincidir");

	constexpr int32 NumEjes = 6;
	static FName Eje(int32 E)
	{
		static const FName Ejes[NumEjes] = {
			FGamepadKeyNames::LeftAnalogX, FGamepadKeyNames::LeftAnalogY,
			FGamepadKeyNames::RightAnalogX, FGamepadKeyNames::RightAnalogY,
			FGamepadKeyNames::LeftTriggerAnalog, FGamepadKeyNames::RightTriggerAnalog };
		return Ejes[E];
	}

	struct FMando
	{
		SDL_Gamepad* Sdl = nullptr;
		FInputDeviceId Id;
		bool Pulsado[Total] = {};
		double Repetir[Total] = {};
		float Ejes[NumEjes] = {};
	};

	static bool CargarSdl()
	{
		static void* Dll = nullptr;
		if (!Dll)
		{
			// UBT copia la DLL junto a los binarios del proyecto (editor y juego empaquetado).
			const FString Ruta = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Binaries/Win64/SDL3.dll"));
			Dll = FPlatformProcess::GetDllHandle(*Ruta);
		}
		return Dll != nullptr;
	}

	/** Los XInput ya los lee Unreal: si tambien se leyeran aqui, cada boton llegaria dos veces. */
	static bool LoLeeUnreal(SDL_JoystickID Id)
	{
		const SDL_GamepadType Tipo = SDL_GetGamepadTypeForID(Id);
		const FString Ruta = UTF8_TO_TCHAR(SDL_GetJoystickPathForID(Id) ? SDL_GetJoystickPathForID(Id) : "");
		return Tipo == SDL_GAMEPAD_TYPE_XBOX360 || Tipo == SDL_GAMEPAD_TYPE_XBOXONE
			|| Ruta.StartsWith(TEXT("XInput")) || Ruta.Contains(TEXT("IG_"));
	}

	class FDispositivo : public IInputDevice
	{
	public:
		explicit FDispositivo(const TSharedRef<FGenericApplicationMessageHandler>& InHandler) : Handler(InHandler)
		{
			if (!CargarSdl())
			{
				UE_LOG(LogQuibarMandos, Warning, TEXT("No se encontro SDL3.dll: solo funcionaran los mandos XInput."));
				return;
			}
			// Xbox y demas XInput quedan para Unreal.
			SDL_SetHint(SDL_HINT_XINPUT_ENABLED, "0");
			SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX, "0");
			SDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT, "0");
			SDL_SetHint(SDL_HINT_JOYSTICK_WGI, "0");
			// Sin ventana SDL: detectar en un hilo propio y no descartar la entrada por "falta de foco".
			SDL_SetHint(SDL_HINT_JOYSTICK_THREAD, "1");
			SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
			bListo = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
			if (!bListo)
			{
				UE_LOG(LogQuibarMandos, Warning, TEXT("SDL3 no pudo iniciar: %s"), UTF8_TO_TCHAR(SDL_GetError()));
				return;
			}
			// Se consulta el estado directamente; no se usa la cola de eventos (ni se tocan los mensajes de Windows).
			SDL_SetJoystickEventsEnabled(false);
			SDL_SetGamepadEventsEnabled(false);
		}

		virtual ~FDispositivo() override
		{
			for (TPair<SDL_JoystickID, FMando>& Par : Mandos) { SDL_CloseGamepad(Par.Value.Sdl); }
			if (bListo) { SDL_QuitSubSystem(SDL_INIT_GAMEPAD); }
		}

		virtual void Tick(float) override {}

		virtual void SendControllerEvents() override
		{
			if (!bListo) { return; }
			SDL_UpdateGamepads();
			const double Ahora = FPlatformTime::Seconds();
			if (Ahora >= ProximaBusqueda)
			{
				ProximaBusqueda = Ahora + CadaBusqueda;
				BuscarMandos();
			}
			for (auto It = Mandos.CreateIterator(); It; ++It)
			{
				if (SDL_GamepadConnected(It->Value.Sdl))
				{
					Leer(It->Value, Ahora);
				}
				else
				{
					Desconectar(It->Value);
					It.RemoveCurrent();
				}
			}
		}

		void BuscarAhora() { ProximaBusqueda = 0.0; }
		virtual void SetMessageHandler(const TSharedRef<FGenericApplicationMessageHandler>& InHandler) override { Handler = InHandler; }
		virtual bool Exec(UWorld*, const TCHAR*, FOutputDevice&) override { return false; }
		virtual void SetChannelValue(int32, FForceFeedbackChannelType, float) override {}
		virtual void SetChannelValues(int32, const FForceFeedbackValues&) override {}
		virtual bool SupportsForceFeedback(int32) override { return false; }
		virtual bool IsGamepadAttached() const override { return Mandos.Num() > 0; }

	private:
		void BuscarMandos()
		{
			int Num = 0;
			SDL_JoystickID* Ids = SDL_GetJoysticks(&Num);
			for (int32 i = 0; Ids && i < Num; ++i)
			{
				const SDL_JoystickID IdSdl = Ids[i];
				if (Mandos.Contains(IdSdl) || Ignorados.Contains(IdSdl)) { continue; }
				const FString Nombre = UTF8_TO_TCHAR(SDL_GetJoystickNameForID(IdSdl) ? SDL_GetJoystickNameForID(IdSdl) : "?");
				if (LoLeeUnreal(IdSdl))
				{
					Ignorados.Add(IdSdl);
					UE_LOG(LogQuibarMandos, Log, TEXT("Mando XInput, lo lee Unreal: %s"), *Nombre);
					continue;
				}
				if (!SDL_IsGamepad(IdSdl))
				{
					Ignorados.Add(IdSdl);
					UE_LOG(LogQuibarMandos, Warning, TEXT("Dispositivo sin mapa de botones, no se usa: %s"), *Nombre);
					continue;
				}
				SDL_Gamepad* Sdl = SDL_OpenGamepad(IdSdl);
				if (!Sdl) { continue; }

				FMando& M = Mandos.Add(IdSdl);
				M.Sdl = Sdl;
				IPlatformInputDeviceMapper& Mapa = IPlatformInputDeviceMapper::Get();
				// Se reutilizan los identificadores: un cable flojo no debe crear uno nuevo en cada reconexion.
				M.Id = IdsLibres.Num() ? IdsLibres.Pop() : Mapa.AllocateNewInputDeviceId();
				Mapa.Internal_MapInputDeviceToUser(M.Id, Mapa.GetPrimaryPlatformUser(), EInputDeviceConnectionState::Connected);
				// Familia del mando para los glifos de la interfaz (✕/○ en PlayStation).
				EQuibarDispositivo Familia = EQuibarDispositivo::Xbox;
				switch (SDL_GetGamepadType(Sdl))
				{
				case SDL_GAMEPAD_TYPE_PS3:
				case SDL_GAMEPAD_TYPE_PS4:
				case SDL_GAMEPAD_TYPE_PS5:
					Familia = EQuibarDispositivo::PlayStation;
					break;
				case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
				case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
				case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
				case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
					Familia = EQuibarDispositivo::Nintendo;
					break;
				default:
					break;
				}
				QuibarDispositivo::RegistrarMandoSdl(M.Id.GetId(), Familia);
				UE_LOG(LogQuibarMandos, Log, TEXT("Mando conectado: %s"), *Nombre);
			}
			SDL_free(Ids);
		}

		void Leer(FMando& M, double Ahora)
		{
			auto Normal = [&M](SDL_GamepadAxis A) { return FMath::Clamp(SDL_GetGamepadAxis(M.Sdl, A) / 32767.f, -1.f, 1.f); };
			auto SinDeriva = [](float V) { return FMath::Abs(V) < ZonaMuerta ? 0.f : V; };
			// En SDL el eje Y crece hacia abajo; en Unreal, hacia arriba.
			const float Ejes[NumEjes] = {
				SinDeriva(Normal(SDL_GAMEPAD_AXIS_LEFTX)), SinDeriva(-Normal(SDL_GAMEPAD_AXIS_LEFTY)),
				SinDeriva(Normal(SDL_GAMEPAD_AXIS_RIGHTX)), SinDeriva(-Normal(SDL_GAMEPAD_AXIS_RIGHTY)),
				Normal(SDL_GAMEPAD_AXIS_LEFT_TRIGGER), Normal(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) };

			const FPlatformUserId Usuario = IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser();
			for (int32 E = 0; E < NumEjes; ++E)
			{
				// El cero se envia una sola vez para no pisar a otro mando conectado.
				if (Ejes[E] != 0.f || M.Ejes[E] != 0.f) { Handler->OnControllerAnalog(Eje(E), Usuario, M.Id, Ejes[E]); }
				M.Ejes[E] = Ejes[E];
			}

			bool Estado[Total] = {};
			for (int32 B = 0; B < IArriba; ++B) { Estado[B] = SDL_GetGamepadButton(M.Sdl, Fisicos[B]); }
			Estado[IArriba] = Ejes[1] > UmbralStick;   Estado[IAbajo] = Ejes[1] < -UmbralStick;
			Estado[IIzq] = Ejes[0] < -UmbralStick;     Estado[IDer] = Ejes[0] > UmbralStick;
			Estado[DArriba] = Ejes[3] > UmbralStick;   Estado[DAbajo] = Ejes[3] < -UmbralStick;
			Estado[DIzq] = Ejes[2] < -UmbralStick;     Estado[DDer] = Ejes[2] > UmbralStick;
			Estado[GatilloI] = Ejes[4] > UmbralGatillo;
			Estado[GatilloD] = Ejes[5] > UmbralGatillo;

			for (int32 B = 0; B < Total; ++B)
			{
				if (Estado[B] != M.Pulsado[B])
				{
					M.Pulsado[B] = Estado[B];
					M.Repetir[B] = Ahora + EsperaRepeticion;
					if (Estado[B]) { Handler->OnControllerButtonPressed(Tecla(B), Usuario, M.Id, false); }
					else { Handler->OnControllerButtonReleased(Tecla(B), Usuario, M.Id, false); }
				}
				else if (Estado[B] && Ahora >= M.Repetir[B])
				{
					M.Repetir[B] = Ahora + CadaRepeticion;
					Handler->OnControllerButtonPressed(Tecla(B), Usuario, M.Id, true);
				}
			}
		}

		/** Suelta todo para que el personaje no siga caminando si se corta el cable. */
		void Desconectar(FMando& M)
		{
			IPlatformInputDeviceMapper& Mapa = IPlatformInputDeviceMapper::Get();
			const FPlatformUserId Usuario = Mapa.GetPrimaryPlatformUser();
			for (int32 B = 0; B < Total; ++B)
			{
				if (M.Pulsado[B]) { Handler->OnControllerButtonReleased(Tecla(B), Usuario, M.Id, false); }
			}
			for (int32 E = 0; E < NumEjes; ++E)
			{
				if (M.Ejes[E] != 0.f) { Handler->OnControllerAnalog(Eje(E), Usuario, M.Id, 0.f); }
			}
			Mapa.Internal_MapInputDeviceToUser(M.Id, Usuario, EInputDeviceConnectionState::Disconnected);
			QuibarDispositivo::QuitarMandoSdl(M.Id.GetId());
			IdsLibres.Add(M.Id);
			SDL_CloseGamepad(M.Sdl);
			UE_LOG(LogQuibarMandos, Log, TEXT("Mando desconectado."));
		}

		TSharedRef<FGenericApplicationMessageHandler> Handler;
		TMap<SDL_JoystickID, FMando> Mandos;
		TSet<SDL_JoystickID> Ignorados;
		TArray<FInputDeviceId> IdsLibres;
		double ProximaBusqueda = 0.0;
		bool bListo = false;
	};

	class FFabrica : public IInputDeviceModule
	{
	public:
		virtual TSharedPtr<IInputDevice> CreateInputDevice(const TSharedRef<FGenericApplicationMessageHandler>& InHandler) override
		{
			return MakeShared<FDispositivo>(InHandler);
		}
	};

	static FFabrica Fabrica;
}

void QuibarMandos::Registrar()
{
	IModularFeatures::Get().RegisterModularFeature(IInputDeviceModule::GetModularFeatureName(), &QuibarMandosPriv::Fabrica);
}

void QuibarMandos::Quitar()
{
	IModularFeatures::Get().UnregisterModularFeature(IInputDeviceModule::GetModularFeatureName(), &QuibarMandosPriv::Fabrica);
}

#if WITH_DEV_AUTOMATION_TESTS

namespace QuibarMandosPriv
{
	/** Anota lo que el dispositivo le entregaria a Unreal. */
	class FAnotador : public FGenericApplicationMessageHandler
	{
	public:
		virtual bool OnControllerButtonPressed(FGamepadKeyNames::Type K, FPlatformUserId, FInputDeviceId, bool bRepetida) override
		{
			if (!bRepetida) { Pulsadas.Add(K); }
			return true;
		}
		virtual bool OnControllerButtonReleased(FGamepadKeyNames::Type K, FPlatformUserId, FInputDeviceId, bool) override
		{
			Soltadas.Add(K);
			return true;
		}
		virtual bool OnControllerAnalog(FGamepadKeyNames::Type K, FPlatformUserId, FInputDeviceId, float V) override
		{
			Ejes.Add(K, V);
			return true;
		}
		TArray<FName> Pulsadas, Soltadas;
		TMap<FName, float> Ejes;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FQuibarMandosTraduccionTest, "Quibar.Mandos.Traduccion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FQuibarMandosTraduccionTest::RunTest(const FString&)
{
	using namespace QuibarMandosPriv;
	const TSharedRef<FAnotador> Anotador = MakeShared<FAnotador>();
	FDispositivo Dispositivo(Anotador);

	// Mando virtual de SDL: prueba la traduccion sin hardware.
	SDL_VirtualJoystickDesc Desc;
	SDL_INIT_INTERFACE(&Desc);
	Desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
	Desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
	Desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
	Desc.name = "Mando de prueba";
	const SDL_JoystickID Id = SDL_AttachVirtualJoystick(&Desc);
	if (!TestTrue(TEXT("SDL3 carga y crea el mando virtual"), Id != 0)) { return false; }
	SDL_Joystick* Virtual = SDL_OpenJoystick(Id);

	Dispositivo.BuscarAhora();
	Dispositivo.SendControllerEvents();
	TestTrue(TEXT("Detecta el mando"), Dispositivo.IsGamepadAttached());

	SDL_SetJoystickVirtualButton(Virtual, SDL_GAMEPAD_BUTTON_SOUTH, true);
	SDL_SetJoystickVirtualAxis(Virtual, SDL_GAMEPAD_AXIS_LEFTY, -32767);
	Dispositivo.SendControllerEvents();
	TestTrue(TEXT("Cruz = boton inferior"), Anotador->Pulsadas.Contains(FGamepadKeyNames::FaceButtonBottom));
	TestTrue(TEXT("Stick arriba como boton"), Anotador->Pulsadas.Contains(FGamepadKeyNames::LeftStickUp));
	TestEqual(TEXT("Eje Y positivo hacia arriba"), Anotador->Ejes.FindRef(FGamepadKeyNames::LeftAnalogY), 1.f);

	SDL_CloseJoystick(Virtual);
	SDL_DetachVirtualJoystick(Id);
	Dispositivo.SendControllerEvents();
	TestTrue(TEXT("Al desconectar suelta el boton"), Anotador->Soltadas.Contains(FGamepadKeyNames::FaceButtonBottom));
	TestEqual(TEXT("Al desconectar centra el stick"), Anotador->Ejes.FindRef(FGamepadKeyNames::LeftAnalogY), 0.f);
	TestFalse(TEXT("Ya no hay mando"), Dispositivo.IsGamepadAttached());
	return true;
}

#endif
