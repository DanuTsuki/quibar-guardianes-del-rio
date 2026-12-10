#include "QuibarSelectorController.h"
#include "QuibarAudioSubsystem.h"
#include "QuibarAjustesSonidoWidget.h"

#include "Camera/CameraActor.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "QuibarTransicionBase.h"
#include "QuibarNombreWidget.h"
#include "QuibarTablaWidget.h"
#include "QuibarControlesWidget.h"

int32 AQuibarSelectorController::DificultadElegida = 1;
bool AQuibarSelectorController::bVieneDelSelector = false;
bool AQuibarSelectorController::bVolviendo = false;
int32 AQuibarSelectorController::UltimoNivel = 0;
FString AQuibarSelectorController::NombreJugador;

AQuibarSelectorController::AQuibarSelectorController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AQuibarSelectorController::BeginPlay()
{
	Super::BeginPlay();

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Camara = GetWorld()->SpawnActor<ACameraActor>(UbicacionPanoramica, RotacionPanoramica, P);
	if (Camara)
	{
		Camara->GetCameraComponent()->SetFieldOfView(CampoVision);
		SetViewTarget(Camara);
	}
	BuscarObjetos();
	if (UClass* Clase = ClaseHud.LoadSynchronous())
	{
		if (UUserWidget* W = CreateWidget<UUserWidget>(this, Clase))
		{
			W->AddToViewport();
		}
	}
	// Tabla de mejores puntajes del nivel marcado (aparece al elegir nivel/dificultad).
	if (UQuibarTablaWidget* Tabla = CreateWidget<UQuibarTablaWidget>(this, UQuibarTablaWidget::StaticClass()))
	{
		Tabla->AddToViewport(5);
	}
	if (UQuibarControlesWidget* Ctrl = CreateWidget<UQuibarControlesWidget>(this, UQuibarControlesWidget::StaticClass()))
	{
		Ctrl->AddToViewport(5);
	}
	if (UClass* ClaseT = ClaseTransicion.LoadSynchronous())
	{
		Transicion = CreateWidget<UQuibarTransicionBase>(this, ClaseT);
		if (Transicion)
		{
			Transicion->AddToViewport(1000);
		}
	}
	IndiceDificultad = FMath::Clamp(DificultadElegida, 0, 2);
	if (bVolviendo)
	{
		// Venimos de un nivel: directamente sobre ese nivel, sin panorámica.
		bVolviendo = false;
		IndiceNivel = FMath::Clamp(UltimoNivel, 0, 2);
		Fase = EFaseSelector::Niveles;
		Tiempo = SegundosPanoramica + 1.f;
		FVector L;
		FRotator R;
		ObjetivoCamara(L, R);
		if (Camara)
		{
			Camara->SetActorLocationAndRotation(L, R);
		}
	}
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

AQuibarSelectorController::FObjetoFlota AQuibarSelectorController::Localizar(const FString& ParteNombre) const
{
	FObjetoFlota R;
	// Primero nombre exacto del asset; si no, coincidencia parcial.
	for (const bool bExacto : { true, false })
	{
		for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
		{
			const UStaticMeshComponent* C = It->GetStaticMeshComponent();
			if (!C || !C->GetStaticMesh())
			{
				continue;
			}
			const FString Nombre = C->GetStaticMesh()->GetName();
			if (bExacto ? Nombre.Equals(ParteNombre) : Nombre.Contains(ParteNombre))
			{
				R.Actor = *It;
				R.Base = It->GetActorLocation();
				const FBox Caja = It->GetComponentsBoundingBox();
				R.Min = Caja.Min;
				R.Max = Caja.Max;
				R.Centro = Caja.GetCenter();
				return R;
			}
		}
	}
	return R;
}

void AQuibarSelectorController::AgregarExtras(FObjetoFlota& O, std::initializer_list<const TCHAR*> Nombres) const
{
	for (const TCHAR* N : Nombres)
	{
		const FObjetoFlota E = Localizar(N);
		if (AActor* A = E.Actor.Get())
		{
			A->GetRootComponent()->SetMobility(EComponentMobility::Movable);
			O.Extras.Add(A);
			O.ExtrasBase.Add(A->GetActorLocation());
		}
	}
}

double AQuibarSelectorController::AlturaTerreno(double X, double Y, double ZPorDefecto) const
{
	if (const AActor* T = Terreno.Get())
	{
		if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(T->GetRootComponent()))
		{
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(SelectorTerreno), true);
			if (C->LineTraceComponent(Hit, FVector(X, Y, 12000.0), FVector(X, Y, -2000.0), Params))
			{
				return Hit.ImpactPoint.Z;
			}
		}
	}
	return ZPorDefecto;
}

double AQuibarSelectorController::SueloEn(double X, double Y, double ZPorDefecto) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SelectorSuelo), true);
	if (AActor* Q = Quibar.Get())
	{
		Params.AddIgnoredActor(Q);
	}
	if (GetWorld()->LineTraceSingleByChannel(Hit, FVector(X, Y, ZPorDefecto + 300.0), FVector(X, Y, ZPorDefecto - 4000.0), ECC_Visibility, Params))
	{
		return Hit.ImpactPoint.Z;
	}
	return ZPorDefecto;
}

void AQuibarSelectorController::BuscarObjetos()
{
	// Mapa del selector (GLB 16-11-2026): portal de cada nivel + altar de cristal + podio de cada dificultad.
	const TCHAR* NomPads[3] = { TEXT("SM_G_Portal_Nivel_1"), TEXT("SM_G_Portal_Nivel_2"), TEXT("SM_G_Portal_Nivel_3") };
	const TCHAR* NomEmb[3] = { TEXT("SM_G_Altar_Cristal_Nivel_1"), TEXT("SM_G_Altar_Cristal_Nivel_2"), TEXT("SM_G_Altar_Cristal_Nivel_3") };
	const TCHAR* NomTot[3] = { TEXT("SM_G_Dificultad_Facil_Podio"), TEXT("SM_G_Dificultad_Media_Podio"), TEXT("SM_G_Dificultad_Dificil_Podio") };
	for (int32 i = 0; i < 3; ++i)
	{
		Pads[i] = Localizar(NomPads[i]);
		Emblemas[i] = Localizar(NomEmb[i]);
		Totems[i] = Localizar(NomTot[i]);
		// Los que flotan se mueven en juego: deben ser Movable (si no, avisa cada cuadro).
		for (const FObjetoFlota* O : { &Pads[i], &Emblemas[i], &Totems[i] })
		{
			if (AActor* A = O->Actor.Get())
			{
				A->GetRootComponent()->SetMobility(EComponentMobility::Movable);
			}
		}
	}
	AgregarExtras(Pads[0], { TEXT("SM_G_Portal_Nivel_1_Estrellas") });
	AgregarExtras(Pads[1], { TEXT("SM_G_Portal_Nivel_2_Estrellas") });
	AgregarExtras(Pads[2], { TEXT("SM_G_Portal_Nivel_3_Estrellas") });
	AgregarExtras(Totems[0], { TEXT("SM_G_Dificultad_Facil_Estrellas") });
	AgregarExtras(Totems[1], { TEXT("SM_G_Dificultad_Media_Estrellas") });
	AgregarExtras(Totems[2], { TEXT("SM_G_Dificultad_Dificil_Estrellas"), TEXT("SM_G_Dificultad_Dificil_Fuego") });
	Consola = Localizar(TEXT("SM_G_Dificultad_Plaza_Empedrada"));
	if (Consola.Actor.IsValid())
	{
		CentroConsola = Consola.Centro;
	}
	Portico = Localizar(TEXT("SM_G_Edificio_Portico_Entrada"));
	Terreno = Localizar(TEXT("SM_G_Terreno_Valle_Angostura")).Actor;
	for (TActorIterator<ASkeletalMeshActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("QuibarSelector")))
		{
			Quibar = *It;
			It->SetActorRotation(FRotator(0.0, YawQuibar, 0.0));
			AnimarQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_Idle_Land.SKM_Quibar_Anim_Idle_Land"), true);
			// Luz de relleno que sigue a Quibar (el SkyLight no lo alcanza bien y se veía oscuro).
			FActorSpawnParameters PL;
			PL.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (APointLight* Luz = GetWorld()->SpawnActor<APointLight>(FVector::ZeroVector, FRotator::ZeroRotator, PL))
			{
				UPointLightComponent* LC = Luz->PointLightComponent;
				LC->SetMobility(EComponentMobility::Movable);
				LC->SetIntensityUnits(ELightUnits::Candelas);
				LC->SetIntensity(IntensidadLuzQuibar);
				LC->SetAttenuationRadius(1200.f);
				LC->SetCastShadows(false);
				LuzQuibar = Luz;
			}
			break;
		}
	}
}

bool AQuibarSelectorController::NivelDisponible(int32 Indice) const
{
	return MapasNiveles.IsValidIndex(Indice) && !MapasNiveles[Indice].IsNone();
}

void AQuibarSelectorController::ObjetivoCamara(FVector& OutLoc, FRotator& OutRot) const
{
	if (Fase == EFaseSelector::Panoramica || Fase == EFaseSelector::Nombre)
	{
		OutLoc = UbicacionPanoramica;
		OutRot = RotacionPanoramica;
		return;
	}
	FVector Objetivo;
	FVector Dist;
	if (Fase == EFaseSelector::Niveles)
	{
		const FObjetoFlota& P = Pads[IndiceNivel];
		Objetivo = P.Actor.IsValid() ? FVector(P.Centro.X, P.Centro.Y, P.Min.Z + 120.0) : FVector::ZeroVector;
		Dist = DistanciaPads;
	}
	else
	{
		// Vista frontal de los tres tótems a la altura de los ojos (como la consola de dificultad real).
		const double ZSuelo = Consola.Actor.IsValid() ? Consola.Max.Z : 300.0;
		Objetivo = FVector(CentroConsola.X, CentroConsola.Y, ZSuelo + 60.0);
		Dist = DistanciaConsola;
	}
	OutLoc = Objetivo + Dist;
	if (Terreno.IsValid())
	{
		OutLoc.Z = FMath::Max(OutLoc.Z, AlturaTerreno(OutLoc.X, OutLoc.Y, OutLoc.Z) + HolguraCamara);
	}
	OutRot = (Objetivo - OutLoc).Rotation();
}

void AQuibarSelectorController::Flotar(FObjetoFlota& O, bool bSeleccionado, float T) const
{
	if (AActor* A = O.Actor.Get())
	{
		const double Z = bSeleccionado ? 30.0 + 25.0 * FMath::Sin(T * 3.0) : 0.0;
		const FVector Destino = O.Base + FVector(0, 0, Z);
		const FVector Nueva = FMath::VInterpTo(A->GetActorLocation(), Destino, GetWorld()->GetDeltaSeconds(), 8.f);
		A->SetActorLocation(Nueva);
		for (int32 k = 0; k < O.Extras.Num(); ++k)
		{
			if (AActor* E = O.Extras[k].Get())
			{
				E->SetActorLocation(O.ExtrasBase[k] + (Nueva - O.Base));
			}
		}
	}
}

void AQuibarSelectorController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	Tiempo += DeltaTime;

	if (Fase == EFaseSelector::Panoramica && Tiempo >= SegundosPanoramica)
	{
		AvanzarDePanoramica();
	}

	// En la pantalla de nombre la entrada la lleva ese widget (modo solo UI).
	if (Fase != EFaseSelector::Cargando && Fase != EFaseSelector::Nombre && !PantallaAjustes && !UQuibarTransicionBase::EstaOcupada())
	{
		// Ajustes de sonido (para el personal del kiosco): TAB en el teclado, Y / triángulo en el mando.
		if ((Fase == EFaseSelector::Niveles || Fase == EFaseSelector::Dificultad)
			&& (WasInputKeyJustPressed(EKeys::Tab) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)))
		{
			AbrirAjustes();
			return;
		}
		const bool bIzq = WasInputKeyJustPressed(EKeys::Left) || WasInputKeyJustPressed(EKeys::A)
			|| WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left);
		const bool bDer = WasInputKeyJustPressed(EKeys::Right) || WasInputKeyJustPressed(EKeys::D)
			|| WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right);
		// Stick izquierdo con flanco (un paso por empujón).
		const float Stick = GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		const bool bStickIzq = Stick < -0.6f && StickPrevio >= -0.6f;
		const bool bStickDer = Stick > 0.6f && StickPrevio <= 0.6f;
		StickPrevio = Stick;

		if (bIzq || bStickIzq) { Mover(-1); }
		else if (bDer || bStickDer) { Mover(+1); }

		if (WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar)
			|| WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
		{
			Aceptar();
		}
		if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::BackSpace)
			|| WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
		{
			Volver();
		}
	}

	// Cámara: vuelo suave al punto de la fase actual.
	if (Camara)
	{
		FVector Loc;
		FRotator Rot;
		ObjetivoCamara(Loc, Rot);
		Camara->SetActorLocation(FMath::VInterpTo(Camara->GetActorLocation(), Loc, DeltaTime, VelocidadCamara));
		Camara->SetActorRotation(FMath::RInterpTo(Camara->GetActorRotation(), Rot, DeltaTime, VelocidadCamara * 1.2f));
	}

	ActualizarQuibar(DeltaTime);
	if (AActor* PorticoActor = Portico.Actor.Get())
	{
		PorticoActor->SetActorHiddenInGame(Fase == EFaseSelector::Dificultad || Fase == EFaseSelector::Cargando);
	}

	// El pad/emblema del nivel elegido y el tótem de la dificultad elegida flotan.
	const bool bNiv = Fase == EFaseSelector::Niveles;
	const bool bDif = Fase == EFaseSelector::Dificultad || Fase == EFaseSelector::Cargando;
	for (int32 i = 0; i < 3; ++i)
	{
		const bool bSelNivel = (bNiv || bDif) && i == IndiceNivel;
		Flotar(Pads[i], bSelNivel, Tiempo);
		Flotar(Emblemas[i], bSelNivel, Tiempo);
		Flotar(Totems[i], bDif && i == IndiceDificultad, Tiempo);
	}
}

void AQuibarSelectorController::AnimarQuibar(const TCHAR* Ruta, bool bBucle)
{
	ASkeletalMeshActor* Q = Cast<ASkeletalMeshActor>(Quibar.Get());
	UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr, Ruta);
	if (Q && Anim)
	{
		Q->GetSkeletalMeshComponent()->PlayAnimation(Anim, bBucle);
	}
}

void AQuibarSelectorController::ActualizarQuibar(float DeltaTime)
{
	AActor* Q = Quibar.Get();
	if (!Q)
	{
		return;
	}
	// Dónde se para Quibar: delante del pad del nivel elegido o delante del tótem de la dificultad elegida.
	if (Fase == EFaseSelector::Dificultad || Fase == EFaseSelector::Cargando)
	{
		const FObjetoFlota& T = Totems[IndiceDificultad];
		if (T.Actor.IsValid())
		{
			// Delante del podio de la dificultad elegida, sobre la plaza.
			const double YQ = T.Max.Y + 150.0;
			QuibarObjetivo = FVector(T.Centro.X, YQ, SueloEn(T.Centro.X, YQ, T.Min.Z));
		}
	}
	else
	{
		const FObjetoFlota& P = Pads[IndiceNivel];
		if (P.Actor.IsValid())
		{
			const FObjetoFlota& E = Emblemas[IndiceNivel];
			const double YFrente = FMath::Max(P.Max.Y, E.Actor.IsValid() ? E.Max.Y : P.Max.Y) + 220.0;
			// A un lado del emblema para no taparlo.
			const double XQ = P.Centro.X - 330.0;
			QuibarObjetivo = FVector(XQ, YFrente, SueloEn(XQ, YFrente, P.Min.Z));
		}
	}
	const bool bEnDif = Fase == EFaseSelector::Dificultad || Fase == EFaseSelector::Cargando;
	if (!bQuibarInicializado)
	{
		EscalaQuibar = Q->GetActorScale3D();
		Q->SetActorLocation(QuibarObjetivo);
		bQuibarInicializado = true;
		bQuibarEnDificultad = bEnDif;
	}
	else if (FVector::DistSquared(Q->GetActorLocation(), QuibarObjetivo) > 1.0 && !(bEnDif && bQuibarEnDificultad))
	{
		// Entre niveles (y al entrar/salir de la dificultad) no camina: aparece limpio en el destino con un "pop".
		Q->SetActorLocation(QuibarObjetivo);
		PopQuibar = 0.f;
		bQuibarCorre = false;
		AnimarQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_Idle_Land.SKM_Quibar_Anim_Idle_Land"), true);
	}
	bQuibarEnDificultad = bEnDif;
	if (PopQuibar < 1.f)
	{
		PopQuibar = FMath::Min(1.f, PopQuibar + DeltaTime * 5.f);
		const float S = PopQuibar < 1.f ? 1.f + 0.25f * FMath::Sin(PopQuibar * PI) - (1.f - PopQuibar) * 0.9f : 1.f;
		Q->SetActorScale3D(EscalaQuibar * FMath::Max(0.05f, S));
	}
	const FVector Pos = Q->GetActorLocation();
	const bool bCorriendo = FVector::Dist2D(Pos, QuibarObjetivo) > 25.0 || FMath::Abs(Pos.Z - QuibarObjetivo.Z) > 25.0;
	const FVector Nueva = FMath::VInterpConstantTo(Pos, QuibarObjetivo, DeltaTime, 2600.f);
	Q->SetActorLocation(Nueva);
	if (AActor* Luz = LuzQuibar.Get())
	{
		Luz->SetActorLocation(Nueva + FVector(120.0, 380.0, 330.0));
	}
	if (bCorriendo && !bQuibarCorre)
	{
		AnimarQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_Run.SKM_Quibar_Anim_Run"), true);
	}
	else if (!bCorriendo && bQuibarCorre)
	{
		AnimarQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_Idle_Land.SKM_Quibar_Anim_Idle_Land"), true);
	}
	bQuibarCorre = bCorriendo;
	// Mira hacia donde corre; en reposo mira a la cámara.
	FRotator Rot(0.0, YawQuibar, 0.0);
	if (bCorriendo)
	{
		const FVector D = (QuibarObjetivo - Pos).GetSafeNormal2D();
		Rot = FRotator(0.0, D.Rotation().Yaw + (YawQuibar - 90.f) + 0.f, 0.0);
		Rot.Yaw = D.Rotation().Yaw - 0.f + (YawQuibar - 90.f);
	}
	Q->SetActorRotation(FMath::RInterpTo(Q->GetActorRotation(), Rot, DeltaTime, 12.f));
}

void AQuibarSelectorController::Mover(int32 Delta)
{
	if (Fase == EFaseSelector::Panoramica)
	{
		AvanzarDePanoramica();
		return;
	}
	const int32 NivelAntes = IndiceNivel;
	const int32 DificultadAntes = IndiceDificultad;
	if (Fase == EFaseSelector::Niveles)
	{
		IndiceNivel = FMath::Clamp(IndiceNivel + Delta, 0, 2);
	}
	else if (Fase == EFaseSelector::Dificultad)
	{
		IndiceDificultad = FMath::Clamp(IndiceDificultad + Delta, 0, 2);
	}
	if (IndiceNivel != NivelAntes || IndiceDificultad != DificultadAntes)
	{
		SonarUI(EQuibarSonido::UI_Mover);
	}
}

void AQuibarSelectorController::SonarUI(EQuibarSonido Sonido) const
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(Sonido);
	}
}

void AQuibarSelectorController::Aceptar()
{
	if (Fase == EFaseSelector::Panoramica)
	{
		SonarUI(EQuibarSonido::UI_Confirmar);
		AvanzarDePanoramica();
	}
	else if (Fase == EFaseSelector::Niveles)
	{
		if (NivelDisponible(IndiceNivel))
		{
			SonarUI(EQuibarSonido::UI_Confirmar);
			Fase = EFaseSelector::Dificultad;
		}
		else
		{
			SonarUI(EQuibarSonido::UI_Bloqueado);
		}
	}
	else if (Fase == EFaseSelector::Dificultad)
	{
		SonarUI(EQuibarSonido::Cuenta_Ya);
		DificultadElegida = IndiceDificultad;
		UltimoNivel = IndiceNivel;
		bVieneDelSelector = true;
		Fase = EFaseSelector::Cargando;
		AnimarQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_Celebrate_Land.SKM_Quibar_Anim_Celebrate_Land"), true);
		bQuibarCorre = false;
		if (Transicion && NivelDisponible(IndiceNivel))
		{
			Transicion->IrAMapa(MapasNiveles[IndiceNivel], FString::Printf(TEXT("Dificultad=%d"), DificultadElegida));
		}
		else
		{
			GetWorldTimerManager().SetTimer(TimerAbrir, this, &AQuibarSelectorController::AbrirNivel, 0.8f, false);
		}
	}
}

void AQuibarSelectorController::Volver()
{
	if (Fase == EFaseSelector::Dificultad)
	{
		SonarUI(EQuibarSonido::UI_Borrar);
		Fase = EFaseSelector::Niveles;
	}
	else if (Fase == EFaseSelector::Niveles)
	{
		SonarUI(EQuibarSonido::UI_Borrar);
		Fase = EFaseSelector::Panoramica;
		Tiempo = -1000.f; // se queda en panorámica hasta que se pulse algo
		NombreJugador.Empty(); // la panorámica es el reposo del kiosco: el próximo visitante dirá su nombre
	}
}

void AQuibarSelectorController::AvanzarDePanoramica()
{
	if (!NombreJugador.IsEmpty())
	{
		Fase = EFaseSelector::Niveles;	// sesión en curso (p. ej. volvió desde un nivel): ya tenemos nombre
		return;
	}
	if (PantallaNombre)
	{
		return;
	}
	Fase = EFaseSelector::Nombre;
	PantallaNombre = CreateWidget<UQuibarNombreWidget>(this, UQuibarNombreWidget::StaticClass());
	if (!PantallaNombre)
	{
		Fase = EFaseSelector::Niveles;
		return;
	}
	PantallaNombre->AddToViewport(60);
	FInputModeUIOnly Modo;
	Modo.SetWidgetToFocus(PantallaNombre->TakeWidget());
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modo);
	bShowMouseCursor = false;
}

void AQuibarSelectorController::AbrirAjustes()
{
	if (PantallaAjustes)
	{
		return;
	}
	PantallaAjustes = CreateWidget<UQuibarAjustesSonidoWidget>(this, UQuibarAjustesSonidoWidget::StaticClass());
	if (!PantallaAjustes)
	{
		return;
	}
	SonarUI(EQuibarSonido::UI_Confirmar);
	PantallaAjustes->OnCerrado.AddUObject(this, &AQuibarSelectorController::CerrarAjustes);
	PantallaAjustes->AddToViewport(70);
	FInputModeUIOnly Modo;
	Modo.SetWidgetToFocus(PantallaAjustes->TakeWidget());
	Modo.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modo);
	bShowMouseCursor = true;	// también se ajusta con el ratón o tocando la pantalla
}

static FAutoConsoleCommandWithWorld GCmdQuibarAjustes(TEXT("Quibar.Ajustes"),
	TEXT("Abre la pantalla AJUSTES DE SONIDO del selector (lvl_selector)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Mundo)
	{
		if (AQuibarSelectorController* C = Mundo ? Cast<AQuibarSelectorController>(Mundo->GetFirstPlayerController()) : nullptr)
		{
			C->AbrirAjustes();
		}
	}));

void AQuibarSelectorController::CerrarAjustes()
{
	PantallaAjustes = nullptr;	// el widget ya guardó y se quitó solo
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AQuibarSelectorController::CerrarPantallaNombre()
{
	if (PantallaNombre)
	{
		PantallaNombre->RemoveFromParent();
		PantallaNombre = nullptr;
	}
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void AQuibarSelectorController::NombreConfirmado(const FString& Nombre)
{
	NombreJugador = Nombre;
	CerrarPantallaNombre();
	Fase = EFaseSelector::Niveles;
}

void AQuibarSelectorController::NombreCancelado()
{
	NombreJugador.Empty();
	CerrarPantallaNombre();
	Fase = EFaseSelector::Panoramica;
	Tiempo = -1000.f;	// vuelve a la panorámica hasta que alguien pulse algo
}

void AQuibarSelectorController::AbrirNivel()
{
	if (NivelDisponible(IndiceNivel))
	{
		UGameplayStatics::OpenLevel(this, MapasNiveles[IndiceNivel], true,
			FString::Printf(TEXT("Dificultad=%d"), DificultadElegida));
	}
}
