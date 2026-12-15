#include "QuibarPlayerController.h"
#include "QuibarDatosCuriosos.h"
#include "QuibarEtiquetasWidget.h"
#include "QuibarHudWidget.h"
#include "QuibarMenuRootWidget.h"
#include "QuibarMisionWidget.h"
#include "QuibarSelectorController.h"
#include "QuibarTransicionBase.h"
#include "Blueprint/UserWidget.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarGIAcceso.h"

namespace
{
	/** Ve la entrada antes que cualquier widget: teclado, mando, ratón y toque emulado como ratón. */
	class FQuibarInactividadProcessor : public IInputProcessor
	{
	public:
		explicit FQuibarInactividadProcessor(AQuibarPlayerController* InDueno) : Dueno(InDueno) {}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Evento) override
		{
			Ping();
			return !Evento.IsRepeat() && Menu(Evento.GetKey());
		}
		virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent&) override { Ping(); return false; }
		virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&) override { Ping(); return false; }
		virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Evento) override
		{
			const float V = Evento.GetAnalogValue();
			if (FMath::Abs(V) > 0.25f) { Ping(); } // ignora deriva del stick
			if (Evento.GetKey() == EKeys::Gamepad_LeftX)
			{
				if (V > 0.6f && !bDer) { bDer = true; return Menu(EKeys::Gamepad_DPad_Right); }
				if (V < -0.6f && !bIzq) { bIzq = true; return Menu(EKeys::Gamepad_DPad_Left); }
				if (FMath::Abs(V) < 0.3f) { bDer = bIzq = false; }
			}
			return false;
		}

	private:
		bool Menu(const FKey& Tecla)
		{
			AQuibarPlayerController* PC = Dueno.Get();
			return PC && PC->ProcesarTeclaMenu(Tecla);
		}
		bool bDer = false;
		bool bIzq = false;
		void Ping()
		{
			if (AQuibarPlayerController* PC = Dueno.Get()) { PC->NotificarActividad(); }
		}
		TWeakObjectPtr<AQuibarPlayerController> Dueno;
	};
}

AQuibarPlayerController::AQuibarPlayerController()
{
	bShowMouseCursor = false;     // kiosco táctil: sin cursor; el foco de mando lo da Slate
	bEnableTouchEvents = true;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	bShouldPerformFullTickWhenPaused = true; // la inactividad de la pantalla de misión (juego en pausa) debe seguir contando
}

void AQuibarPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		Procesador = MakeShared<FQuibarInactividadProcessor>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Procesador);
	}

	if (IsLocalController() && !Hud)
	{
		TSubclassOf<UQuibarHudWidget> Clase = HudClass ? HudClass : TSubclassOf<UQuibarHudWidget>(UQuibarHudWidget::StaticClass());
		Hud = CreateWidget<UQuibarHudWidget>(this, Clase);
		if (Hud)
		{
			Hud->AddToViewport(10);
		}
	}
	if (IsLocalController() && !Transicion)
	{
		if (UClass* ClaseT = ClaseTransicion.LoadSynchronous())
		{
			Transicion = CreateWidget<UQuibarTransicionBase>(this, ClaseT);
			if (Transicion)
			{
				Transicion->AddToViewport(1000);
			}
		}
	}
	if (IsLocalController() && !Etiquetas)
	{
		// Nombres de las criaturas (nivel 2); en el nivel 1 no hay criaturas y no dibuja nada.
		Etiquetas = CreateWidget<UQuibarEtiquetasWidget>(this, UQuibarEtiquetasWidget::StaticClass());
		if (Etiquetas)
		{
			Etiquetas->AddToViewport(5);
		}
	}
	// Niveles 2 y 3: no empiezan de la nada; primero la pantalla de misión con el juego en pausa.
	if (IsLocalController())
	{
		const int32 NivelActual = QuibarDatosCuriosos::NivelDeMapa(UGameplayStatics::GetCurrentLevelName(this, true));
		if (NivelActual == 2 || NivelActual == 3)
		{
			MostrarMision(NivelActual, true);
		}
	}
}

void AQuibarPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Procesador.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Procesador);
	}
	Procesador.Reset();
	Super::EndPlay(EndPlayReason);
}

void AQuibarPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!bInactividadActiva)
	{
		return;
	}
	// Mientras la pantalla de carga (con el dato curioso) sigue abierta no se cuenta: antes la misión volvía al
	// inicio a los ~20 s de verse, porque los ~10 s de carga ya se habían descontado (visto el 14-12-2026).
	if (UQuibarTransicionBase::EstaOcupada())
	{
		Inactivo = 0.f;
		return;
	}
	Inactivo += DeltaTime;
	if (Inactivo >= TiempoInactividad)
	{
		Inactivo = 0.f;
		AlExpirarInactividad();
	}
}

void AQuibarPlayerController::GetPlayerViewPoint(FVector& Location, FRotator& Rotation) const
{
	if (bMisionDirecta && UGameplayStatics::IsGamePaused(this))
	{
		if (const APawn* Peon = GetPawn())
		{
			if (const UCameraComponent* Camara = Peon->FindComponentByClass<UCameraComponent>())
			{
				Location = Camara->GetComponentLocation();
				Rotation = Camara->GetComponentRotation();
				return;
			}
		}
	}
	Super::GetPlayerViewPoint(Location, Rotation);
}

bool AQuibarPlayerController::ProcesarTeclaMenu(const FKey& Tecla)
{
	if (Mision && Mision->IsInViewport())
	{
		return Mision->ProcesarTecla(Tecla);
	}
	return MenuRoot && MenuRoot->IsInViewport() && MenuRoot->ProcesarTecla(Tecla);
}

void AQuibarPlayerController::SetInactividadActiva(bool bActiva)
{
	bInactividadActiva = bActiva;
	Inactivo = 0.f;
}

void AQuibarPlayerController::VolverAlSelector(bool bFinSesion)
{
	if (UQuibarTransicionBase::EstaOcupada())
	{
		return;
	}
	AQuibarSelectorController::bVolviendo = !bFinSesion;
	if (bFinSesion)
	{
		// Kiosco: la partida termina sin importar cómo (perdió, se fue a mitad, inactividad). Puntos, vidas, tiempo y Meta a cero.
		QuibarGI::Llamar(UGameplayStatics::GetGameInstance(this), TEXT("ReiniciarPartida"));
		// Una sesión = un nivel: el siguiente visitante empieza de cero (nombre incluido).
		QuibarDatosCuriosos::NuevaSesion(); // los datos curiosos de las cargas pueden volver a salir
		AQuibarSelectorController::NombreJugador.Empty();
		AQuibarSelectorController::DificultadElegida = 1;
	}
	if (Transicion)
	{
		Transicion->IrAMapa(TEXT("/Game/Selector/lvl_selector"));
	}
	else
	{
		UGameplayStatics::OpenLevel(this, TEXT("/Game/Selector/lvl_selector"));
	}
}

void AQuibarPlayerController::VolverAlInicioKiosco(const UObject* ContextoMundo)
{
	if (AQuibarPlayerController* PC = Cast<AQuibarPlayerController>(UGameplayStatics::GetPlayerController(ContextoMundo, 0)))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->VolverAlSelector(true);
	}
	else
	{
		QuibarDatosCuriosos::NuevaSesion();
		QuibarGI::Llamar(UGameplayStatics::GetGameInstance(ContextoMundo), TEXT("ReiniciarPartida"));
		UGameplayStatics::OpenLevel(ContextoMundo, TEXT("/Game/Selector/lvl_selector"));
	}
}

void AQuibarPlayerController::AlExpirarInactividad_Implementation()
{
	if (Mision && Mision->IsInViewport() && !Mision->EstaEnCuenta())
	{
		// Nadie tocó la pantalla de misión: la sesión termina y el kiosco vuelve al selector.
		if (bMisionDirecta)
		{
			UGameplayStatics::SetGamePaused(this, false);
		}
		VolverAlSelector(true);
		return;
	}
	if (AQuibarSelectorController::bVieneDelSelector)
	{
		VolverAlSelector(true); // se agotó la espera: sesión terminada, el kiosco vuelve a empezar
		return;
	}
	QuibarDatosCuriosos::NuevaSesion(); // la sesión terminó por inactividad: los datos curiosos pueden volver a salir
	// Fuera del nivel 1 (p. ej. el nivel 2, aún sin recorrido) el kiosco vuelve al inicio.
	if (!UGameplayStatics::GetCurrentLevelName(this, true).Equals(TEXT("lvl1"), ESearchCase::IgnoreCase))
	{
		QuibarGI::Llamar(UGameplayStatics::GetGameInstance(this), TEXT("ReiniciarPartida"));
		UGameplayStatics::OpenLevel(this, TEXT("lvl1"));
		return;
	}
	QuibarGI::Llamar(UGameplayStatics::GetGameInstance(this), TEXT("ReiniciarPartida"));
	OnInactividadExpirada.Broadcast();
	if (MenuRoot && MenuRoot->IsInViewport())
	{
		MenuRoot->IrAPantalla(EPantallaMenu::Atraccion, true);
	}
}

void AQuibarPlayerController::MostrarMenu(EPantallaMenu Pantalla)
{
	// Al iniciar el nivel no se muestra la atracción ("Toca la pantalla…"): directo a la guía de cómo jugar
	// (Preparar: información, récords y ¡JUGAR!), vengamos del selector o abramos el nivel directo.
	if (Pantalla == EPantallaMenu::Atraccion)
	{
		Pantalla = EPantallaMenu::Preparar;
	}
	if (Pantalla == EPantallaMenu::Preparar)
	{
		// La guía de cómo jugar ahora es la pantalla de misión del pack nuevo (UQuibarMisionWidget). El MenuRoot se crea pero no
		// se muestra: el Blueprint sigue enlazándose a su OnJugarSolicitado, que la pantalla de misión emite al pulsar ¡JUGAR!.
		if (!MenuRoot && MenuRootClass)
		{
			MenuRoot = CreateWidget<UQuibarMenuRootWidget>(this, MenuRootClass);
		}
		const int32 NivelMapa = QuibarDatosCuriosos::NivelDeMapa(UGameplayStatics::GetCurrentLevelName(this, true));
		MostrarMision(NivelMapa == 0 ? 1 : NivelMapa, false);
		return;
	}
	if (!MenuRoot)
	{
		if (!MenuRootClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("AQuibarPlayerController: MenuRootClass sin asignar."));
			return;
		}
		MenuRoot = CreateWidget<UQuibarMenuRootWidget>(this, MenuRootClass);
	}
	if (!MenuRoot->IsInViewport())
	{
		MenuRoot->AddToViewport(100);
	}

	bShowMouseCursor = false;
	FInputModeUIOnly Modo;
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modo);

	// Después del modo de entrada, para que el foco del CTA no se pise.
	MenuRoot->IrAPantalla(Pantalla, true);
}

void AQuibarPlayerController::MostrarMision(int32 Nivel, bool bPartidaDirecta)
{
	if (!IsLocalController())
	{
		return;
	}
	bMisionDirecta = bPartidaDirecta;
	if (!Mision)
	{
		Mision = CreateWidget<UQuibarMisionWidget>(this, UQuibarMisionWidget::StaticClass());
		if (!Mision)
		{
			return;
		}
		Mision->OnJugar.AddUObject(this, &AQuibarPlayerController::AlJugarMision);
		Mision->OnVolver.AddUObject(this, &AQuibarPlayerController::AlVolverMision);
		Mision->OnCuentaTerminada.AddUObject(this, &AQuibarPlayerController::AlTerminarCuentaMision);
	}
	Mision->Preparar(Nivel);
	if (!Mision->IsInViewport())
	{
		Mision->AddToViewport(100);
	}
	if (bPartidaDirecta)
	{
		UGameplayStatics::SetGamePaused(this, true); // el reloj y los enemigos esperan a ¡JUGAR!
	}
	bShowMouseCursor = false;
	FInputModeUIOnly Modo;
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modo);
	Inactivo = 0.f;
}

void AQuibarPlayerController::AlJugarMision()
{
	if (!Mision)
	{
		return;
	}
	if (bMisionDirecta)
	{
		// El juego sigue en pausa durante la cuenta y la cámara no se actualiza sola: su última vista es la del propio controlador
		// (punto de inicio, mirando a +X, FOV 90). Se cambia al buzo y se actualiza ya, para ver la cámara lateral de siempre.
		if (APawn* Peon = GetPawn())
		{
			SetViewTarget(Peon);
			if (PlayerCameraManager)
			{
				PlayerCameraManager->bGameCameraCutThisFrame = true;
				PlayerCameraManager->UpdateCamera(0.f);
			}
		}
		Mision->IniciarCuenta(); // niveles 2 y 3: cuenta 3-2-1-¡YA! y se reanuda el juego
		return;
	}
	// Nivel 1: el Blueprint (OnJugarSolicitado -> OcultarMenu -> ArrancarPartida) hace el resto.
	if (MenuRoot)
	{
		MenuRoot->OnJugarSolicitado.Broadcast(static_cast<EDificultadQuibar>(FMath::Clamp(AQuibarSelectorController::DificultadElegida, 0, 2)), TEXT("lvl1"));
	}
	else
	{
		OcultarMenu();
	}
}

void AQuibarPlayerController::AlVolverMision()
{
	if (bMisionDirecta)
	{
		UGameplayStatics::SetGamePaused(this, false);
	}
	VolverAlSelector(false);
}

void AQuibarPlayerController::AlTerminarCuentaMision()
{
	UGameplayStatics::SetGamePaused(this, false);
	QuitarMision();
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	Inactivo = 0.f;
}

void AQuibarPlayerController::QuitarMision()
{
	if (Mision)
	{
		Mision->RemoveFromParent();
	}
}

void AQuibarPlayerController::OcultarMenu()
{
	QuitarMision();
	if (MenuRoot)
	{
		MenuRoot->RemoveFromParent();
	}
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}
