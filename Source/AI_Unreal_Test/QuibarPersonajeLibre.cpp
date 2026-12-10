#include "QuibarPersonajeLibre.h"
#include "QuibarAudioSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarAnimadorTierra.h"
#include "EngineUtils.h"
#include "QuibarFinalNido.h"
#include "QuibarGIAcceso.h"
#include "QuibarMenuRootWidget.h"
#include "QuibarPlayerController.h"
#include "QuibarSelectorController.h"
#include "QuibarHudNivel3.h"
#include "QuibarParedesCorredor.h"
#include "UObject/ConstructorHelpers.h"

AQuibarPersonajeLibre::AQuibarPersonajeLibre()
{
	PrimaryActorTick.bCanEverTick = true;

	// Valores de BP_QuibarRunner (nivel 1).
	GetCapsuleComponent()->InitCapsuleSize(35.f, 90.f);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MallaQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar.SKM_Quibar"));
	if (MallaQuibar.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MallaQuibar.Object);
	}
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -89.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, 270.f, 0.f));

	UCharacterMovementComponent* M = GetCharacterMovement();
	M->JumpZVelocity = 700.f;
	M->GravityScale = 1.6f;
	M->AirControl = 0.5f;
	M->MaxWalkSpeed = 700.f;
	M->MaxAcceleration = 2400.f;
	M->BrakingDecelerationWalking = 2000.f;
	M->GroundFriction = 8.f;
	M->MaxStepHeight = 80.f;	// el mapa trae barandas/troncos bajos (hasta ~65 cm) que no deben obligar a saltar
	M->bOrientRotationToMovement = true;
	M->RotationRate = FRotator(0.f, 720.f, 0.f);
	bUseControllerRotationYaw = false;
	JumpMaxCount = 1;

	Brazo = CreateDefaultSubobject<USpringArmComponent>(TEXT("Brazo"));
	Brazo->SetupAttachment(GetRootComponent());
	Brazo->SetUsingAbsoluteRotation(true);
	Brazo->SetUsingAbsoluteLocation(true);	// el pivote lo coloca ActualizarCamara (centro del camino)
	Brazo->bDoCollisionTest = false;
	Brazo->bInheritPitch = false;
	Brazo->bInheritYaw = false;
	Brazo->bInheritRoll = false;
	// Sin "lag" del brazo: ActualizarCamara ya suaviza el pivote, y el lag arrancaba desde el origen del mundo (el brazo no
	// avanza mientras el juego está en pausa, p. ej. misión + cuenta atrás) → cámara dentro del personaje/bajo el mapa.
	Brazo->bEnableCameraLag = false;
	Brazo->CameraLagSpeed = 8.f;
	Brazo->PrimaryComponentTick.bTickEvenWhenPaused = true;	// que la cámara quede bien puesta también con el juego en pausa
	Brazo->TargetArmLength = DistanciaCamara;
	Brazo->SetRelativeRotation(FRotator(PitchCamara, -90.f, 0.f));

	Camara = CreateDefaultSubobject<UCameraComponent>(TEXT("Camara"));
	Camara->SetupAttachment(Brazo, USpringArmComponent::SocketName);

	// Luz de relleno: luz puntual sobre/detrás de Quíbar (del lado de la cámara), sin sombras, solo canal 1 (Quíbar).
	// Forward shading solo admite UNA luz direccional (el sol/luna); por eso el relleno es una luz local.
	LuzRelleno = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzRelleno"));
	LuzRelleno->SetupAttachment(GetRootComponent());
	LuzRelleno->SetUsingAbsoluteRotation(true);
	LuzRelleno->SetRelativeLocation(FVector(0.f, 220.f, 260.f));
	LuzRelleno->SetIntensityUnits(ELightUnits::Candelas);
	LuzRelleno->SetIntensity(IntensidadRelleno);
	LuzRelleno->SetAttenuationRadius(900.f);
	LuzRelleno->SetSourceRadius(60.f);
	LuzRelleno->SetLightColor(FLinearColor(1.f, 0.95f, 0.88f));
	LuzRelleno->SetCastShadows(false);
	LuzRelleno->LightingChannels.bChannel0 = false;
	LuzRelleno->LightingChannels.bChannel1 = true;
	GetMesh()->LightingChannels.bChannel0 = true;
	GetMesh()->LightingChannels.bChannel1 = true;

	Animador = CreateDefaultSubobject<UQuibarAnimadorTierra>(TEXT("AnimadorTierra"));

	AutoPossessPlayer = EAutoReceiveInput::Disabled; // lo posee el GameMode
}

void AQuibarPersonajeLibre::BeginPlay()
{
	Super::BeginPlay();
	EscalaMallaBase = GetMesh()->GetRelativeScale3D();
	PuntoReaparicion = GetActorLocation();
	RotacionReaparicion = GetActorRotation();
	Brazo->TargetArmLength = DistanciaCamara;
	Brazo->SetWorldRotation(FRotator(PitchCamara, -90.f, 0.f));
	LargoBrazo = DistanciaCamara;
	PitchActual = PitchCamara;
	ConstruirLineaCentral();
	ActualizarCamara(0.f);
}

void AQuibarPersonajeLibre::ConstruirLineaCentral()
{
	LineaCentral.Reset();
	TangentesLinea.Reset();
	const AQuibarParedesCorredor* C = Cast<AQuibarParedesCorredor>(UGameplayStatics::GetActorOfClass(this, AQuibarParedesCorredor::StaticClass()));
	if (!C || C->PuntosIzquierda.Num() < 2 || C->PuntosIzquierda.Num() != C->PuntosDerecha.Num())
	{
		return;
	}
	for (int32 i = 0; i < C->PuntosIzquierda.Num(); ++i)
	{
		LineaCentral.Add((C->PuntosIzquierda[i] + C->PuntosDerecha[i]) * 0.5f);
	}
	const int32 N = LineaCentral.Num();
	for (int32 i = 0; i < N; ++i)
	{
		const FVector A = LineaCentral[FMath::Max(i - 1, 0)];
		const FVector B = LineaCentral[FMath::Min(i + 1, N - 1)];
		FVector T(B.X - A.X, B.Y - A.Y, 0.f);
		TangentesLinea.Add(T.GetSafeNormal());
	}
}

bool AQuibarPersonajeLibre::ConsultarRuta(const FVector& P, FVector& OutCentro, FVector& OutTangente) const
{
	const int32 N = LineaCentral.Num();
	if (N < 2)
	{
		return false;
	}
	float MejorD2 = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < N; ++i)
	{
		const FVector2D A(LineaCentral[i]), B(LineaCentral[i + 1]), Q(P.X, P.Y);
		const FVector2D AB = B - A;
		const float L2 = AB.SizeSquared();
		const float t = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(Q - A, AB) / L2, 0.f, 1.f) : 0.f;
		const FVector2D R = A + AB * t;
		const float D2 = FVector2D::DistSquared(R, Q);
		if (D2 < MejorD2)
		{
			MejorD2 = D2;
			OutCentro = FMath::Lerp(LineaCentral[i], LineaCentral[i + 1], t);
			OutTangente = FMath::Lerp(TangentesLinea[i], TangentesLinea[i + 1], t).GetSafeNormal();
		}
	}
	return true;
}

void AQuibarPersonajeLibre::PonerCamaraAtras(bool bAtras)
{
	bCamaraAtras = bAtras;
}

void AQuibarPersonajeLibre::SaltarHacia(FVector Destino, float Tiempo)
{
	UCharacterMovementComponent* CM = GetCharacterMovement();
	Tiempo = FMath::Max(Tiempo, 0.2f);
	CM->GravityScale = 1.f;	// con el control bloqueado `Tick` no la cambia
	const float G = -CM->GetGravityZ();
	const FVector D = Destino - GetActorLocation();
	const FVector V(D.X / Tiempo, D.Y / Tiempo, D.Z / Tiempo + 0.5f * G * Tiempo);
	LaunchCharacter(V, true, true);
}

void AQuibarPersonajeLibre::ActualizarCamara(float DeltaTime)
{
	const FVector P = GetActorLocation();
	FVector Centro = P, Tangente(0.f, -1.f, 0.f);
	const bool bRuta = bCamaraSigueRuta && ConsultarRuta(P, Centro, Tangente);

	const float YawRuta = bRuta ? FMath::RadiansToDegrees(FMath::Atan2(Tangente.Y, Tangente.X)) : -90.f;
	const float YawObjetivo = YawRuta + (bCamaraAtras ? 180.f : 0.f);
	FVector PivoteObjetivo = P;
	if (bRuta)
	{
		Centro.Z = P.Z;
		const FVector Base = FMath::Lerp(P, Centro, CentradoCamara);
		PivoteObjetivo = bCamaraAtras ? Base - Tangente * DesfaseCamaraAtras : Base + Tangente * AdelantoCamara;
		PivoteObjetivo.Z = P.Z;
	}
	else if (bCamaraAtras)
	{
		PivoteObjetivo = P + FVector(0.f, DesfaseCamaraAtras, 0.f);
	}

	const float LargoObjetivo = bCamaraAtras ? DistanciaCamaraAtras : DistanciaCamara;
	const float PitchObjetivo = bCamaraAtras ? PitchCamaraAtras : PitchCamara;
	if (!bCamaraInicializada || DeltaTime <= 0.f || FVector::DistSquared(PivoteCamara, PivoteObjetivo) > FMath::Square(1500.f))
	{
		// primer cuadro o teletransporte (reaparición): sin interpolar
		YawCamara = YawObjetivo;
		YawControl = YawRuta;
		PivoteCamara = PivoteObjetivo;
		LargoBrazo = LargoObjetivo;
		PitchActual = PitchObjetivo;
		bCamaraInicializada = true;
	}
	else
	{
		const float Delta = FMath::FindDeltaAngleDegrees(YawCamara, YawObjetivo);
		YawCamara = FRotator::NormalizeAxis(YawCamara + Delta * (1.f - FMath::Exp(-SuavizadoGiroCamara * DeltaTime)));
		const float DeltaC = FMath::FindDeltaAngleDegrees(YawControl, YawRuta);
		YawControl = FRotator::NormalizeAxis(YawControl + DeltaC * (1.f - FMath::Exp(-SuavizadoGiroCamara * DeltaTime)));
		PivoteCamara = FMath::VInterpTo(PivoteCamara, PivoteObjetivo, DeltaTime, bCamaraAtras ? 6.f : 10.f);
		LargoBrazo = FMath::FInterpTo(LargoBrazo, LargoObjetivo, DeltaTime, 3.f);
		PitchActual = FMath::FInterpTo(PitchActual, PitchObjetivo, DeltaTime, 3.f);
	}
	Brazo->TargetArmLength = LargoBrazo;
	Brazo->SetWorldLocation(PivoteCamara);
	Brazo->SetWorldRotation(FRotator(PitchActual, YawCamara, 0.f));
}

void AQuibarPersonajeLibre::BloquearControl(bool bBloquear)
{
	bControlBloqueado = bBloquear;
	if (bBloquear)
	{
		StopJumping();
		bSaltoPulsado = false;
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void AQuibarPersonajeLibre::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bCayendo)
	{
		ActualizarCamara(DeltaTime);	// durante la caída la cámara queda quieta
	}
	AnimarAplastado(DeltaTime);

	const APlayerController* PC = Cast<APlayerController>(GetController());
	// DEBUG: la tecla C teletransporta casi al final (por delante de la zona del final), para probar el nido y la Loica.
	if (PC && !bControlBloqueado && PC->WasInputKeyJustPressed(EKeys::C))
	{
		for (TActorIterator<AQuibarFinalNido> It(GetWorld()); It; ++It)
		{
			const FVector Destino = It->GetActorLocation() + FVector(0.f, DistanciaDebugC, 150.f);
			GetCharacterMovement()->StopMovementImmediately();
			bTengoSuelo = false;	// el salto de la depuración no cuenta como caída
			TeleportTo(Destino, GetActorRotation(), false, true);
			break;
		}
	}
	if (PC && !bControlBloqueado)
	{
		auto Abajo = [PC](std::initializer_list<FKey> Teclas)
		{
			for (const FKey& K : Teclas)
			{
				if (PC->IsInputKeyDown(K))
				{
					return 1.f;
				}
			}
			return 0.f;
		};
		float X = Abajo({ EKeys::D, EKeys::Right }) - Abajo({ EKeys::A, EKeys::Left }) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		float Y = Abajo({ EKeys::W, EKeys::Up }) - Abajo({ EKeys::S, EKeys::Down }) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
		X = FMath::Clamp(X, -1.f, 1.f);
		Y = FMath::Clamp(Y, -1.f, 1.f);
		// Cámara fija mirando a -Y: avanzar = -Y, derecha = +X (igual que en el nivel 1).
		if (!FMath::IsNearlyZero(X) || !FMath::IsNearlyZero(Y))
		{
			// Controles relativos a la cámara (que mira por el camino): arriba = avanzar. Con camino recto hacia -Y equivale al mapeo anterior.
				const float YawRad = FMath::DegreesToRadians(YawControl);	// yaw del camino (no el de la cámara: con la cámara hacia atrás arriba sigue siendo avanzar)
				const FVector Adelante(FMath::Cos(YawRad), FMath::Sin(YawRad), 0.f);
				const FVector Derecha = FVector(-Adelante.Y, Adelante.X, 0.f) * (bCamaraAtras ? -1.f : 1.f);
				AddMovementInput((Adelante * Y + Derecha * X).GetClampedToMaxSize(1.f), 1.f);
		}

		// Tiempo de gracia en los bordes: pasado TiempoCoyote en el aire ya no se puede saltar (UE permite un salto en caída libre).
		UCharacterMovementComponent* CM = GetCharacterMovement();
		if (CM->IsMovingOnGround())
		{
			RelojAire = 0.f;
		}
		else
		{
			RelojAire += DeltaTime;
			if (CM->IsFalling() && RelojAire > TiempoCoyote && JumpCurrentCount == 0)
			{
				JumpCurrentCount = JumpMaxCount;
			}
		}
		RelojBuffer += DeltaTime;
		// Más gravedad al caer: el alcance del salto cuesta abajo (suelo que se aleja) crece mucho menos.
		CM->GravityScale = (CM->IsFalling() && CM->Velocity.Z < 0.f) ? GravedadCaida : GravedadSubida;

		const bool bSalto = PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
		if (bSalto && !bSaltoPulsado)
		{
			RelojBuffer = 0.f;
			Jump();
		}
		else if (!bSalto && bSaltoPulsado)
		{
			StopJumping();
			// Salto variable: soltar pronto da un salto más corto.
			if (CM->IsFalling() && CM->Velocity.Z > 150.f)
			{
				CM->Velocity.Z *= CorteSaltoAlSoltar;
			}
		}
		bSaltoPulsado = bSalto;
	}

	if (!bCayendo)
	{
		UCharacterMovementComponent* CMov = GetCharacterMovement();
		const float Z = GetActorLocation().Z;
		if (CMov->IsMovingOnGround() && CMov->CurrentFloor.IsWalkableFloor())
		{
			// Aterrizó en suelo mucho más abajo del último que pisó (fondo de un foso, bajó de una plataforma que se rompió...):
			// es una caída aunque no haya pasado por una `AQuibarZonaCaida` (que solo cubre parte de cada foso).
			if (bTengoSuelo && UltimoSueloZ - Z > UmbralAterrizajeCaida)
			{
				Caer(false, FVector::ZeroVector, -90.f);
			}
			else
			{
				RegistrarSuelo();
			}
		}
		const bool bLibre = bTengoSuelo && CMov->IsFalling() && CMov->Velocity.Z < 0.f && Z < UltimoSueloZ - UmbralCaidaLibre;
		if (Z < CaidaMortalZ || bLibre)
		{
			Caer(false, FVector::ZeroVector, -90.f);
		}
	}
}

bool AQuibarPersonajeLibre::HaySuelo(const FVector& P, float Alcance) const
{
	const UWorld* Mundo = GetWorld();
	if (!Mundo)
	{
		return false;
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(QuibarLibreSuelo), true, this);
	const FVector Ini = P + FVector(0.f, 0.f, 120.f);
	const FVector Fin = P - FVector(0.f, 0.f, Alcance);
	return Mundo->LineTraceTestByChannel(Ini, Fin, ECC_Visibility, Q) || Mundo->LineTraceTestByChannel(Ini, Fin, ECC_WorldStatic, Q);
}

bool AQuibarPersonajeLibre::EsPuntoFirme(const FVector& P) const
{
	const float Alcance = GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 200.f;
	if (!HaySuelo(P, Alcance))
	{
		return false;
	}
	static const FVector2D Dirs[4] = {FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f)};
	for (const FVector2D& D : Dirs)
	{
		if (!HaySuelo(P + FVector(D.X * 80.f, D.Y * 80.f, 0.f), Alcance))
		{
			return false;
		}
	}
	return true;
}

void AQuibarPersonajeLibre::RegistrarSuelo()
{
	const FVector L = GetActorLocation();
	UltimoSueloZ = L.Z;
	bTengoSuelo = true;
	if (Historial.Num() == 0 || FVector::Dist(L, Historial.Last()) >= 200.f)
	{
		if (EsPuntoFirme(L))
		{
			Historial.Add(L);
			if (Historial.Num() > 60)
			{
				Historial.RemoveAt(0);
			}
		}
	}
}

void AQuibarPersonajeLibre::Caer(bool bUsarDestino, FVector Destino, float Guinada)
{
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	if (bCayendo || QuibarGI::LeerBool(GI, TEXT("Agotado")) || QuibarGI::LeerBool(GI, TEXT("Meta")))
	{
		return;
	}
	// Una caída durante un tropiezo manda: se cancela para que no devuelva el control a mitad de la caída.
	GetWorldTimerManager().ClearTimer(TimerTropiezo);
	Tropezando = false;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarCaida();
	}
	TerminarParpadeo();
	bCayendo = true;
	bUsarDestinoPend = bUsarDestino;
	DestinoPend = Destino;
	GuinadaPend = Guinada;
	BloquearControl(true);	// la cámara se queda quieta (ver Tick) y se ve la caída

	for (int32 i = 0; i < VidasPorCaida; ++i)
	{
		QuibarGI::Llamar(GI, TEXT("QuitarVida"));
	}
	// `QuitarVida` (BP) marca `Agotado` ya al quedar 1 vida (en el nivel 1 lo recalcula cada cuadro `ActualizarTiempo`; aquí nadie lo hace):
	// solo se acaba la partida con 0 vidas (o sin tiempo, lo decide el GameMode).
	QuibarGI::EscribirBool(GI, TEXT("Agotado"), QuibarGI::LeerInt(GI, TEXT("Vidas"), 1) <= 0);
	GetWorldTimerManager().SetTimer(TimerCaida, this, &AQuibarPersonajeLibre::TerminarCaida, TiempoCaida, false);
}

void AQuibarPersonajeLibre::Aplastar(FVector Destino, float Guinada)
{
	if (bCayendo)
	{
		return;
	}
	const float TiempoNormal = TiempoCaida;
	TiempoCaida = TiempoAplastado;
	Caer(true, Destino, Guinada);
	TiempoCaida = TiempoNormal;
	if (!bCayendo)
	{
		return;	// Caer se ignoró (partida terminada o en la meta)
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetMesh()->bPauseAnims = true;	// queda congelado en la pose del momento del golpe
	bAplastado = true;
	RelojAplastado = 0.f;
	RelojRecuperar = 10.f;
}

void AQuibarPersonajeLibre::AnimarAplastado(float DeltaTime)
{
	static constexpr float DuracionAchatar = 0.08f;
	static constexpr float DuracionRecuperar = 0.45f;
	if (bAplastado)
	{
		RelojAplastado += DeltaTime;
		const float A = FMath::Clamp(RelojAplastado / DuracionAchatar, 0.f, 1.f);
		GetMesh()->SetRelativeScale3D(EscalaMallaBase * FMath::Lerp(FVector::OneVector, EscalaAplastado, A));
		return;
	}
	if (RelojRecuperar >= DuracionRecuperar)
	{
		return;
	}
	RelojRecuperar += DeltaTime;
	const float T = FMath::Clamp(RelojRecuperar / DuracionRecuperar, 0.f, 1.f);
	const float E = 1.f - FMath::Cube(1.f - T);
	const float Rebote = FMath::Sin(T * PI) * 0.22f;	// se estira un poco al pasar por la forma normal
	const FVector Escala(
		FMath::Lerp(EscalaAplastado.X, 1.f, E) - Rebote * 0.5f,
		FMath::Lerp(EscalaAplastado.Y, 1.f, E) - Rebote * 0.5f,
		FMath::Lerp(EscalaAplastado.Z, 1.f, E) + Rebote);
	GetMesh()->SetRelativeScale3D(EscalaMallaBase * (T >= 1.f ? FVector::OneVector : Escala));
}

void AQuibarPersonajeLibre::Tropezar()
{
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	if (Tropezando || bCayendo || bControlBloqueado || QuibarGI::LeerBool(GI, TEXT("Agotado")) || QuibarGI::LeerBool(GI, TEXT("Meta")))
	{
		return;
	}
	Tropezando = true;
	BloquearControl(true);
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarDanio(EQuibarSonido::Tropiezo);
	}

	QuibarGI::Llamar(GI, TEXT("QuitarVida"));
	// Igual que en `Caer`: la partida solo se acaba con 0 vidas.
	QuibarGI::EscribirBool(GI, TEXT("Agotado"), QuibarGI::LeerInt(GI, TEXT("Vidas"), 1) <= 0);

	FTimerManager& T = GetWorldTimerManager();
	T.SetTimer(TimerTropiezo, this, &AQuibarPersonajeLibre::TerminarTropiezo, TiempoTropiezo, false);
	T.SetTimer(TimerParpadeo, this, &AQuibarPersonajeLibre::Parpadear, 0.25f, true); // < 3 destellos/s (fotosensibilidad)
	T.SetTimer(TimerFinParpadeo, this, &AQuibarPersonajeLibre::TerminarParpadeo, FMath::Max(TiempoParpadeo, 0.1f), false);
}

void AQuibarPersonajeLibre::TerminarTropiezo()
{
	Tropezando = false;
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	if (QuibarGI::LeerInt(GI, TEXT("Vidas"), 1) > 0 && !QuibarGI::LeerBool(GI, TEXT("Agotado")))
	{
		BloquearControl(false);
	}
}

void AQuibarPersonajeLibre::Parpadear()
{
	GetMesh()->SetVisibility(!GetMesh()->IsVisible());
}

void AQuibarPersonajeLibre::TerminarParpadeo()
{
	GetWorldTimerManager().ClearTimer(TimerParpadeo);
	GetWorldTimerManager().ClearTimer(TimerFinParpadeo);
	GetMesh()->SetVisibility(true);
}

void AQuibarPersonajeLibre::TerminarCaida()
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Reaparecer);
	}
	const float Ahora = GetWorld()->GetTimeSeconds();
	FVector Punto = PuntoReaparicion;
	float Yaw = RotacionReaparicion.Yaw;
	if (bUsarDestinoPend)
	{
		Punto = DestinoPend;
		Yaw = GuinadaPend;
	}
	else
	{
		// Punto firme reciente del recorrido; si cae otra vez pronto, más atrás cada vez (nunca en bucle sobre el mismo borde).
		Reincidencias = (Ahora - UltimaCaida <= VentanaReincidencia) ? Reincidencias + 1 : 1;
		const int32 Retroceso = RetrocesoBase + (Reincidencias - 1) * RetrocesoPorReincidencia;
		for (int32 i = FMath::Clamp(Historial.Num() - 1 - Retroceso, 0, FMath::Max(0, Historial.Num() - 1)); i >= 0 && Historial.IsValidIndex(i); --i)
		{
			if (EsPuntoFirme(Historial[i]))
			{
				Punto = Historial[i] + FVector(0.f, 0.f, 15.f);
				Historial.SetNum(i + 1);
				break;
			}
		}
	}
	UltimaCaida = Ahora;
	bCayendo = false;
	if (bAplastado)
	{
		bAplastado = false;
		RelojRecuperar = 0.f;	// AnimarAplastado devuelve la forma con un rebote
		GetMesh()->bPauseAnims = false;
	}
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocationAndRotation(Punto, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	UltimoSueloZ = Punto.Z;
	bCamaraInicializada = false;
	ActualizarCamara(0.f);	// cámara de golpe al punto de reaparición

	UObject* GI = UGameplayStatics::GetGameInstance(this);
	if (QuibarGI::LeerInt(GI, TEXT("Vidas"), 1) > 0 && !QuibarGI::LeerBool(GI, TEXT("Agotado")))
	{
		BloquearControl(false);
	}
}

void AQuibarPersonajeLibre::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	// Buffer de salto: si se pulsó justo antes de tocar el suelo (y sigue pulsado), salta al aterrizar.
	if (bSaltoPulsado && RelojBuffer < TiempoBufferSalto)
	{
		RelojBuffer = 10.f;
		Jump();
	}
}

AQuibarNivel3GameMode::AQuibarNivel3GameMode()
{
	DefaultPawnClass = AQuibarPersonajeLibre::StaticClass();
	PlayerControllerClass = AQuibarPlayerControllerNivel3::StaticClass();	// HUD del nivel 3 (ramitas + pajarera)
	PrimaryActorTick.bCanEverTick = true;
}

void AQuibarNivel3GameMode::BeginPlay()
{
	Super::BeginPlay();
	TiempoLimite *= AQuibarSelectorController::FactorTiempo(); // dificultad elegida en el selector
	// El Game Instance sobrevive al cambio de nivel: la partida empieza limpia (igual que el nivel 2).
	if (UObject* GI = UGameplayStatics::GetGameInstance(this))
	{
		QuibarGI::EscribirInt(GI, TEXT("VidasMax"), Vidas);
		QuibarGI::EscribirInt(GI, TEXT("Vidas"), Vidas);
		QuibarGI::EscribirFloat(GI, TEXT("TiempoLimite"), TiempoLimite);
		QuibarGI::EscribirFloat(GI, TEXT("TiempoRestante"), TiempoLimite);
		QuibarGI::EscribirBool(GI, TEXT("Meta"), false);
		QuibarGI::EscribirBool(GI, TEXT("Agotado"), false);
	}
	Restante = TiempoLimite;
	bAgotado = false;
}

void AQuibarNivel3GameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	if (bAgotado || !GI || QuibarGI::LeerBool(GI, TEXT("Meta")))
	{
		return;
	}
	const AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (QPC && QPC->MenuRoot && QPC->MenuRoot->IsInViewport())
	{
		return; // el reloj arranca cuando termina el menú del kiosco
	}
	AQuibarPersonajeLibre* Pj = Cast<AQuibarPersonajeLibre>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Pj)
	{
		return;
	}
	Restante = FMath::Max(0.f, Restante - DeltaSeconds);
	QuibarGI::EscribirFloat(GI, TEXT("TiempoRestante"), Restante);
	// Sin vidas (caídas) o sin tiempo: fin de la partida. El animador deja a Quíbar desplomado/cansado y muestra el panel.
	if (Restante <= 0.f || QuibarGI::LeerInt(GI, TEXT("Vidas"), 1) <= 0)
	{
		bAgotado = true;
		QuibarGI::EscribirBool(GI, TEXT("Agotado"), true);
		Pj->BloquearControl(true);
	}
}
