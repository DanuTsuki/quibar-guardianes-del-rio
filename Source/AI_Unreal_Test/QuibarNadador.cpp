#include "QuibarNadador.h"
#include "QuibarAudioSubsystem.h"

#include "QuibarLimitesCamara.h"
#include "QuibarNadoGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "QuibarElectricidad.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

AQuibarNadador::AQuibarNadador()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// Cápsula casi esférica: no depende de la orientación del cuerpo al nadar.
	GetCapsuleComponent()->InitCapsuleSize(55.f, 60.f);

	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->DefaultLandMovementMode = MOVE_Flying;
	Mov->GravityScale = 0.f;
	Mov->bOrientRotationToMovement = false;
	Mov->bConstrainToPlane = true;
	Mov->SetPlaneConstraintNormal(FVector::RightVector); // nunca hacia el fondo ni hacia delante de la pantalla
	Mov->bSnapToPlaneAtStart = true;

	USkeletalMeshComponent* Malla = GetMesh();
	// Quíbar (FBX con esqueleto de Gemini) y sus clips; sin Animation Blueprint: se reproduce un clip por estado.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MallaQuibar(TEXT("/Game/Quibar/Personaje/SKM_Quibar.SKM_Quibar"));
	if (MallaQuibar.Succeeded())
	{
		Malla->SetSkeletalMesh(MallaQuibar.Object);
	}
	Malla->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	auto Clip = [](const TCHAR* Nombre) -> UAnimSequence*
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_%s.SKM_Quibar_Anim_%s"), Nombre, Nombre);
		return ConstructorHelpers::FObjectFinder<UAnimSequence>(*Ruta).Object;
	};
	AnimIdle = Clip(TEXT("Idle_Swim"));
	AnimAdelante = Clip(TEXT("Swim_Forward"));
	AnimSubir = Clip(TEXT("Swim_Up"));
	AnimBajar = Clip(TEXT("Swim_Down"));
	AnimGirar = Clip(TEXT("Swim_Turn"));
	AnimCortar = Clip(TEXT("Cut_Net"));
	AnimCelebrar = Clip(TEXT("Celebrate"));
	AnimGolpe = Clip(TEXT("Hit"));
	AnimIdleTierra = Clip(TEXT("Idle_Land"));
	AnimCorrer = Clip(TEXT("Run"));
	AnimSaltoInicio = Clip(TEXT("Jump_Start"));
	AnimSaltoAire = Clip(TEXT("Jump_Loop"));
	AnimSaltoAterrizaje = Clip(TEXT("Jump_Land"));

	// Quíbar con la pecera de la Pocha (esqueleto propio): se usa solo en la sala a pie.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MallaConPecera(TEXT("/Game/Quibar/Personaje/Pecera/SKM_QuibarPecera.SKM_QuibarPecera"));
	if (MallaConPecera.Succeeded())
	{
		MallaPecera = MallaConPecera.Object;
	}
	auto ClipPecera = [](const TCHAR* Nombre) -> UAnimSequence*
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/Personaje/Pecera/SKM_QuibarPecera_Anim_Bowl_%s.SKM_QuibarPecera_Anim_Bowl_%s"), Nombre, Nombre);
		return ConstructorHelpers::FObjectFinder<UAnimSequence>(*Ruta).Object;
	};
	AnimPeceraIdle = ClipPecera(TEXT("Idle"));
	AnimPeceraCorrer = ClipPecera(TEXT("Run"));
	AnimPeceraSaltoInicio = ClipPecera(TEXT("Jump_Start"));
	AnimPeceraSaltoAire = ClipPecera(TEXT("Jump_Loop"));
	AnimPeceraSaltoAterrizaje = ClipPecera(TEXT("Jump_Land"));
	AnimPeceraCelebrar = ClipPecera(TEXT("Celebrate"));
	AnimPeceraElectrocutado = ClipPecera(TEXT("Electrocuted"));
	MallaCuboX = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube.Cube")).Object;
	MallaEsferaX = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Sphere.Sphere")).Object;
	MallaCilindroX = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")).Object;
	MatRayosX = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Energia_Activa.MI_Energia_Activa")).Object;
	MatHuesosX = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Quibar/Personaje/Pecera/M_RayosX_Huesos.M_RayosX_Huesos")).Object;
	MatCuerpoX = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/Quibar/Personaje/Pecera/M_RayosX_Cuerpo.M_RayosX_Cuerpo")).Object;

	Brazo = CreateDefaultSubobject<USpringArmComponent>(TEXT("Brazo"));
	Brazo->SetupAttachment(GetRootComponent());
	Brazo->SetUsingAbsoluteRotation(true);
	Brazo->SetWorldRotation(FRotator(0.f, -90.f, 0.f)); // la cámara queda en +Y mirando a -Y
	Brazo->bDoCollisionTest = false;
	Brazo->bInheritPitch = false;
	Brazo->bInheritYaw = false;
	Brazo->bInheritRoll = false;
	Brazo->bEnableCameraLag = true;

	Camara = CreateDefaultSubobject<UCameraComponent>(TEXT("Camara"));
	Camara->SetupAttachment(Brazo, USpringArmComponent::SocketName);
	Camara->SetFieldOfView(60.f);
}

void AQuibarNadador::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// La malla sigue a EscalaCuerpo; la cápsula (casi esférica) usa EscalaColision, más pequeña, para no atascarse en el muelle.
	GetCapsuleComponent()->SetCapsuleSize(55.f * EscalaColision, 60.f * EscalaColision);
	GetMesh()->SetRelativeScale3D(FVector(EscalaCuerpo));
	Brazo->TargetArmLength = DistanciaCamara;
	Brazo->CameraLagSpeed = SuavizadoCamara;
	Brazo->bEnableCameraLag = SuavizadoCamara > 0.f;
	Brazo->SetWorldRotation(FRotator(0.f, -90.f, 0.f));
	AplicarPose(0.f, FVector2D::ZeroVector, true);
}

void AQuibarNadador::BeginPlay()
{
	Super::BeginPlay();
	MallaZNado = GetMesh()->GetRelativeLocation().Z;
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->SetMovementMode(MOVE_Flying);
	Mov->MaxFlySpeed = VelocidadNado;
	Mov->MaxAcceleration = Aceleracion;
	Mov->BrakingDecelerationFlying = Frenado;
	Mov->SetPlaneConstraintOrigin(GetActorLocation());
	Brazo->SetWorldRotation(FRotator(0.f, -90.f, 0.f));
	PuntoReaparicion = GetActorLocation();
	{
		TArray<AActor*> Marcadas;
		UGameplayStatics::GetAllActorsWithTag(this, TagPlataforma, Marcadas);
		bHayPlataformasMarcadas = Marcadas.Num() > 0;
	}
	// Si el nivel tiene límites de cámara, el brazo deja de seguir al personaje en X y se coloca en Tick dentro de ellos.
	LimitesCamara = Cast<AQuibarLimitesCamara>(UGameplayStatics::GetActorOfClass(this, AQuibarLimitesCamara::StaticClass()));
	LargoBrazoObjetivo = Brazo->TargetArmLength;
	if (LimitesCamara)
	{
		Brazo->SetUsingAbsoluteLocation(true);
		FVector Inicio = GetActorLocation();
		Inicio.X = LimitesCamara->AjustarX(Inicio.X, Inicio.X);
		Brazo->SetWorldLocation(Inicio);
	}
	// La cámara empieza ya en su sitio: sin suavizado los primeros cuadros.
	Brazo->bEnableCameraLag = false;
	CuadrosSinSuavizado = 3;
	// Con el juego en pausa (misión y cuenta 3-2-1) el brazo no hace tick y la cámara se quedaría pegada al buzo: se coloca ya.
	Brazo->TickComponent(0.f, ELevelTick::LEVELTICK_All, nullptr);
	Reproducir(AnimIdle, true);
	// Al reintentar tras un panel (modo solo-UI) la entrada debe volver al juego: teclado y mando leen PC->IsInputKeyDown.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

void AQuibarNadador::SetControlActivo(bool bActivo)
{
	bControlActivo = bActivo;
}

FVector2D AQuibarNadador::LeerEntrada() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !bControlActivo)
	{
		return FVector2D::ZeroVector;
	}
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
	FVector2D E;
	E.X = Abajo({ EKeys::D, EKeys::Right }) - Abajo({ EKeys::A, EKeys::Left }) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	E.Y = Abajo({ EKeys::W, EKeys::Up, EKeys::SpaceBar }) - Abajo({ EKeys::S, EKeys::Down }) + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	if (E.SizeSquared() > 1.f)
	{
		E.Normalize();
	}
	return E;
}

void AQuibarNadador::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bElectrocutado)
	{
		ActualizarRayosX(DeltaTime);
	}

	EnfriamientoPortal = FMath::Max(0.f, EnfriamientoPortal - DeltaTime);
	if (Invulnerable > 0.f)
	{
		Invulnerable = FMath::Max(0.f, Invulnerable - DeltaTime);
		// Parpadeo mientras es intocable (no si está electrocutado: esa pose usa su propia vista).
		if (!bElectrocutado)
		{
			GetMesh()->SetVisibility(Invulnerable <= 0.f || FMath::Fmod(Invulnerable, 0.2f) > 0.1f);
		}
	}
	if (LargoBrazoObjetivo > 0.f)
	{
		Brazo->TargetArmLength = FMath::FInterpTo(Brazo->TargetArmLength, LargoBrazoObjetivo, DeltaTime, 2.5f);
	}
	if (CuadrosSinSuavizado > 0 && --CuadrosSinSuavizado == 0)
	{
		Brazo->bEnableCameraLag = SuavizadoCamara > 0.f;
	}

	if (Retroceso > 0.f)
	{
		// Empujón tras una picadura: unos cm hacia atrás, frenando, y se acabó.
		const float Fuerza = VelocidadRetroceso * (Retroceso / FMath::Max(DuracionRetroceso, 0.01f));
		Retroceso = FMath::Max(0.f, Retroceso - DeltaTime);
		AddActorWorldOffset(FVector(LadoRetroceso * Fuerza * DeltaTime, 0.f, 0.f), true);
		GetCharacterMovement()->Velocity.X = 0.f;
	}

	// DEBUG (temporal, borrar antes de entregar): la tecla L lleva a la sala seca.
	if (bTeclaDebugSala && !bGuiado && !bElectrocutado)
	{
		const APlayerController* PCDebug = Cast<APlayerController>(GetController());
		if (PCDebug && PCDebug->WasInputKeyJustPressed(EKeys::L))
		{
			bCaido = false;
			TeletransportarA(PuntoDebugSala, true);
			bControlActivo = true;
		}
	}

	FVector2D Entrada = LeerEntrada();
	if (bGuiado)
	{
		// Sigue nadando solo hacia el destino a velocidad constante; sin entrada del jugador.
		GuiaT = FMath::Min(GuiaT + DeltaTime, GuiaDuracion);
		const float A = GuiaT / FMath::Max(GuiaDuracion, 0.01f); // velocidad constante: se siente como seguir nadando
		SetActorLocation(FMath::Lerp(GuiaOrigen, GuiaDestino, A), false, nullptr, ETeleportType::TeleportPhysics);
		Entrada = FVector2D(FMath::Sign(GuiaDestino.X - GuiaOrigen.X), 0.f);
		if (GuiaT >= GuiaDuracion)
		{
			bGuiado = false;
		}
	}
	else
	{
		AddMovementInput(FVector::ForwardVector, Entrada.X);
	}
	if (bModoTierra && !bGuiado)
	{
		if (bControlActivo && LeerSalto())
		{
			Jump();
		}
		else
		{
			StopJumping();
		}
		const FVector Pos = GetActorLocation();
		if (bCaido)
		{
			// Tirado en el suelo: se endereza hacia el suelo (tumbado) y, pasado el tiempo, vuelve a la última plataforma.
			TCaido += DeltaTime;
			TumbadoCaida = FMath::FInterpTo(TumbadoCaida, 1.f, DeltaTime, 9.f);
			GetCharacterMovement()->Velocity.X = 0.f;
			if (TCaido >= DuracionCaida)
			{
				TerminarCaida();
			}
		}
		else if (!bElectrocutado)
		{
			const bool bAbajo = !GetCharacterMovement()->IsFalling();
			if (bAbajo)
			{
				TiempoApoyo += DeltaTime;
				if (bHayPlataformasMarcadas ? PisaPlataforma() : Pos.Z > AlturaSueloCaida)
				{
					if (TiempoApoyo >= TiempoApoyoMinimo)
					{
						GuardarApoyo();
					}
				}
				else if (bTieneApoyo)
				{
					IniciarCaida(); // llegó al suelo viniendo de una plataforma
				}
			}
			else
			{
				TiempoApoyo = 0.f;
			}
			if (!bCaido && (Pos.Z < PuntoReaparicion.Z - CaidaVacio || (Pos.Z < SueloMortalZ && Pos.X > SueloMortalDesdeX)))
			{
				// Se hundió en un hueco del suelo: si venía de una plataforma cuenta como caída; si no, reaparece como antes.
				if (bTieneApoyo)
				{
					IniciarCaida();
				}
				else
				{
					Reaparecer();
				}
			}
		}
	}
	else if (!bModoTierra)
	{
		if (!bGuiado)
		{
			AddMovementInput(FVector::UpVector, Entrada.Y);
		}
		// La velocidad de nado puede ajustarse en juego.
		GetCharacterMovement()->MaxFlySpeed = VelocidadNado;
	}
	AplicarPose(DeltaTime, Entrada, false);
	ActualizarAnimacion(DeltaTime, Entrada);

	if (LimitesCamara)
	{
		FVector Pos = GetActorLocation();
		Pos.X = LimitesCamara->AjustarX(Pos.X, Pos.X);
		Brazo->SetWorldLocation(Pos);
	}
}

UAnimSequence* AQuibarNadador::ClipParaMalla(UAnimSequence* Clip) const
{
	if (!bPeceraPuesta || !Clip)
	{
		return Clip;
	}
	if (Clip == AnimIdleTierra) return AnimPeceraIdle;
	if (Clip == AnimCorrer) return AnimPeceraCorrer;
	if (Clip == AnimSaltoInicio) return AnimPeceraSaltoInicio;
	if (Clip == AnimSaltoAire) return AnimPeceraSaltoAire;
	if (Clip == AnimSaltoAterrizaje) return AnimPeceraSaltoAterrizaje;
	if (Clip == AnimCelebrar) return AnimPeceraCelebrar;
	if (AnimPeceraElectrocutado && Clip == AnimPeceraElectrocutado) return AnimPeceraElectrocutado;
	return AnimPeceraIdle; // cualquier otro clip es de otro esqueleto
}

void AQuibarNadador::PonerMalla(bool bPecera)
{
	USkeletalMeshComponent* Malla = GetMesh();
	if (!MallaNormal)
	{
		MallaNormal = Malla->GetSkeletalMeshAsset();
	}
	USkeletalMesh* Destino = (bPecera && MallaPecera) ? MallaPecera.Get() : MallaNormal.Get();
	bPeceraPuesta = bPecera && MallaPecera;
	if (Destino && Malla->GetSkeletalMeshAsset() != Destino)
	{
		Malla->SetSkeletalMesh(Destino);
	}
}

void AQuibarNadador::Reproducir(UAnimSequence* Clip, bool bBucle)
{
	if (!Clip || (ClipActual == Clip && bBucle))
	{
		return;
	}
	ClipActual = Clip;
	if (UAnimSequence* Real = ClipParaMalla(Clip))
	{
		GetMesh()->PlayAnimation(Real, bBucle);
	}
}

void AQuibarNadador::ReproducirUnaVez(UAnimSequence* Clip)
{
	UAnimSequence* Real = ClipParaMalla(Clip);
	if (!Real)
	{
		return;
	}
	ClipActual = Clip;
	bAterrizando = false;
	GetMesh()->PlayAnimation(Real, false);
	TiempoClip = Real->GetPlayLength();
	bUnaVez = true;
}

void AQuibarNadador::ActualizarAnimacion(float Dt, const FVector2D& Entrada)
{
	// El aterrizaje no debe frenar la marcha: si el jugador ya se mueve, se corta y sigue la animación de correr.
	if (bUnaVez && bAterrizando && FMath::Abs(Entrada.X) > 0.1f)
	{
		bUnaVez = false;
		bAterrizando = false;
		ClipActual = nullptr;
	}
	if (bUnaVez)
	{
		TiempoClip -= Dt;
		if (TiempoClip > 0.f)
		{
			return;
		}
		bUnaVez = false;
		bAterrizando = false;
		ClipActual = nullptr;
		if (bCelebrarAlTerminar)
		{
			bCelebrarAlTerminar = false;
			bFinal = true;
			Reproducir(AnimCelebrar, true);
			return;
		}
		if (bReanudarAlTerminar)
		{
			bReanudarAlTerminar = false;
			bControlActivo = true; // sin celebración: vuelve a nadar enseguida
		}
	}
	if (bFinal)
	{
		return;
	}
	if (bAtrapado)
	{
		Reproducir(AnimIdle, true); // colgando del aparejo
		return;
	}
	if (bModoTierra)
	{
		const bool bEnAire = GetCharacterMovement()->IsFalling();
		if (bEnAire && !bEnAireAntes)
		{
			bEnAireAntes = true;
			ReproducirUnaVez(AnimSaltoInicio);
		}
		else if (!bEnAire && bEnAireAntes)
		{
			bEnAireAntes = false;
			if (FMath::Abs(Entrada.X) > 0.1f)
			{
				Reproducir(AnimCorrer, true); // aterriza corriendo: sin animación de aterrizaje
			}
			else
			{
				ReproducirUnaVez(AnimSaltoAterrizaje);
				bAterrizando = true;
			}
		}
		else if (bEnAire)
		{
			Reproducir(AnimSaltoAire, true);
		}
		else if (FMath::Abs(Entrada.X) > 0.1f)
		{
			Reproducir(AnimCorrer, true);
		}
		else
		{
			Reproducir(AnimIdleTierra, true);
		}
		return;
	}
	// Un clip por estado: arriba/abajo manda sobre el nado hacia delante, y sin entrada flota en el sitio.
	if (Entrada.Y > 0.3f)
	{
		Reproducir(AnimSubir, true);
	}
	else if (Entrada.Y < -0.3f)
	{
		Reproducir(AnimBajar, true);
	}
	else if (FMath::Abs(Entrada.X) > 0.1f)
	{
		Reproducir(AnimAdelante, true);
	}
	else
	{
		Reproducir(AnimIdle, true);
	}
}

void AQuibarNadador::SecuenciaRescate(bool bCelebrar)
{
	if (bFinal || bCelebrarAlTerminar || bReanudarAlTerminar)
	{
		return;
	}
	bControlActivo = false;
	bCelebrarAlTerminar = bCelebrar;
	bReanudarAlTerminar = !bCelebrar;
	ReproducirUnaVez(AnimCortar);
}

void AQuibarNadador::Atrapar()
{
	if (bAtrapado || bFinal)
	{
		return;
	}
	bAtrapado = true;
	bControlActivo = false;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarDanio(EQuibarSonido::Carrete);
	}
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->StopMovementImmediately();
	Mov->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ReproducirUnaVez(AnimGolpe);
}

void AQuibarNadador::Picar(const FVector& Desde)
{
	if (Invulnerable > 0.f || bElectrocutado || bAtrapado || bFinal || bCaido)
	{
		return;
	}
	AQuibarNadoGameMode* Partida = GetWorld() ? GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>() : nullptr;
	if (Partida && (Partida->EstaAgotado() || Partida->EstaTerminado()))
	{
		return;
	}
	Invulnerable = DuracionInvulnerable;
	Golpear();
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarDanio(EQuibarSonido::Tropiezo);
	}
	// Sale despedido hacia el lado contrario del bicho (en el plano de la pantalla).
	const float Lado = GetActorLocation().X >= Desde.X ? 1.f : -1.f;
	// Empujón corto y controlado (no un lanzamiento de física: en el agua no hay roce y no se detenía).
	GetCharacterMovement()->StopMovementImmediately();
	LadoRetroceso = Lado;
	Retroceso = DuracionRetroceso;
	if (Partida)
	{
		Partida->QuitarVida();
	}
}

bool AQuibarNadador::PisaPlataforma() const
{
	const UPrimitiveComponent* Base = GetCharacterMovement()->GetMovementBase();
	const AActor* Dueno = Base ? Base->GetOwner() : nullptr;
	return Dueno && Dueno->ActorHasTag(TagPlataforma);
}

void AQuibarNadador::GuardarApoyo()
{
	// Se guarda respecto a lo que pisa: las plataformas móviles se llevan el punto con ellas.
	UPrimitiveComponent* Base = GetCharacterMovement()->GetMovementBase();
	UltimoApoyo = GetActorLocation();
	BaseApoyo = Base;
	ApoyoLocal = Base ? Base->GetComponentTransform().InverseTransformPosition(UltimoApoyo) : UltimoApoyo;
	bTieneApoyo = true;
}

void AQuibarNadador::IniciarCaida()
{
	if (bCaido || bElectrocutado || bAtrapado || bFinal)
	{
		return;
	}
	AQuibarNadoGameMode* Partida = GetWorld() ? GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>() : nullptr;
	if (Partida && (Partida->EstaAgotado() || Partida->EstaTerminado()))
	{
		return;
	}
	bCaido = true;
	TCaido = 0.f;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarCaida();
	}
	TumbadoCaida = 0.f;
	bControlActivo = false;
	StopJumping();
	GetCharacterMovement()->Velocity.X = 0.f;
	if (Partida)
	{
		Partida->QuitarVida();
	}
	// Golpe contra el suelo; después queda tirado (la máquina de animación no interviene hasta que vuelve).
	ReproducirUnaVez(bPeceraPuesta ? AnimSaltoAterrizaje : AnimGolpe); // AnimGolpe no existe con la pecera: ClipParaMalla lo traduce al idle
	TiempoClip = DuracionCaida + 0.5f;
}

void AQuibarNadador::TerminarCaida()
{
	bCaido = false;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Reaparecer);
	}
	TumbadoCaida = 0.f;
	FVector Destino = BaseApoyo.IsValid() ? BaseApoyo->GetComponentTransform().TransformPosition(ApoyoLocal) : UltimoApoyo;
	Destino.Z += 30.f;
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->StopMovementImmediately();
	SetActorLocation(Destino, false, nullptr, ETeleportType::TeleportPhysics);
	Brazo->bEnableCameraLag = false;
	CuadrosSinSuavizado = 3;
	bUnaVez = false;
	bAterrizando = false;
	ClipActual = nullptr;
	TiempoApoyo = 0.f;
	Invulnerable = DuracionInvulnerable;
	// Si la caída se llevó la última vida, la partida ya está detenida y el control no vuelve.
	const AQuibarNadoGameMode* Partida = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>();
	bControlActivo = !(Partida && Partida->EstaAgotado());
}

void AQuibarNadador::Golpear()
{
	if (!bFinal && !bCelebrarAlTerminar && !bReanudarAlTerminar)
	{
		ReproducirUnaVez(AnimGolpe);
	}
}

void AQuibarNadador::AplicarPose(float Dt, const FVector2D& Entrada, bool bInstantaneo)
{
	if (FMath::Abs(Entrada.X) > 0.1f)
	{
		YawObjetivo = Entrada.X > 0.f ? 0.f : 180.f;
	}
	if (bInstantaneo)
	{
		YawActual = YawObjetivo;
		PitchVertical = 0.f;
	}
	else
	{
		// Tanto nadando como en tierra el giro pasa siempre por yaw 90 (de cara a la cámara, en +Y), nunca de espaldas.
		// YawActual se mantiene en [0,180], así que basta avanzar linealmente hacia el objetivo.
		YawActual = FMath::FInterpConstantTo(YawActual, YawObjetivo, Dt, VelocidadGiro);
		const float VelZ = GetVelocity().Z / FMath::Max(VelocidadNado, 1.f);
		PitchVertical = FMath::FInterpTo(PitchVertical, VelZ * InclinacionVertical, Dt, 8.f);
		Reloj += Dt;
	}

	if (bModoTierra)
	{
		// De pie: sin tumbar el cuerpo; los pies quedan en la base de la cápsula.
		const FQuat AlinearTierra(FRotator(0.f, -90.f, 0.f));
		const FQuat GirarTierra(FRotator(0.f, YawActual, 0.f));
		// Caído: tumbado hacia delante, de cara al suelo (igual que el cuerpo tumbado del nado); los pies siguen en la base de la cápsula.
		const FQuat TumbarTierra(FRotator(-90.f * TumbadoCaida, 0.f, 0.f));
		GetMesh()->SetRelativeRotation((GirarTierra * TumbarTierra * AlinearTierra).Rotator());
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 22.f * TumbadoCaida));
		return;
	}

	const float Rapidez = FMath::Clamp(GetVelocity().Size() / FMath::Max(VelocidadNado, 1.f), 0.f, 1.f);
	const float Onda = Ondulacion * Rapidez * FMath::Sin(Reloj * FrecuenciaOndulacion * 2.f * PI);

	// De pie, la cabeza apunta a +Z; un pitch negativo la lleva hacia +X (cuerpo tumbado, nadando). Primero se tumba y
	// después se gira alrededor de Z, así que subir/bajar inclina la cabeza igual mirando a +X o a -X.
	const FQuat Alinear(FRotator(0.f, -90.f, 0.f));                          // la malla mira a +Y en su espacio
	ExtraAtrapado = FMath::FInterpTo(ExtraAtrapado, bAtrapado ? -InclinacionAtrapado : 0.f, Dt, 3.f);
	const FQuat Tumbar(FRotator(-(InclinacionCuerpo + ExtraAtrapado - PitchVertical + Onda), 0.f, 0.f));
	const FQuat Girar(FRotator(0.f, YawActual, 0.f));
	const FQuat Pose = Girar * Tumbar * Alinear;
	GetMesh()->SetRelativeRotation(Pose.Rotator());
	// El origen de la malla está en los pies: se desplaza para que el centro del cuerpo coincida con la cápsula.
	GetMesh()->SetRelativeLocation(-Pose.RotateVector(FVector(0.f, 0.f, CentroCuerpo * EscalaCuerpo)));
}

bool AQuibarNadador::LeerSalto() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	return PC && (PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom));
}

void AQuibarNadador::AplicarModo()
{
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	UCapsuleComponent* Capsula = GetCapsuleComponent();
	PonerMalla(bModoTierra && bUsarPeceraEnTierra);
	if (bModoTierra)
	{
		// Cápsula más baja que el cuerpo (160 de 180 cm): bajo el tubo de la sala solo hay 170 cm de luz entre el suelo y la tapa del tubo.
		Capsula->SetCapsuleSize(34.f * EscalaCuerpoTierra, AlturaMediaCapsulaTierra * EscalaCuerpoTierra);
		GetMesh()->SetRelativeScale3D(FVector(EscalaCuerpoTierra));
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -AlturaMediaCapsulaTierra * EscalaCuerpoTierra));
		LargoBrazoObjetivo = DistanciaCamaraTierra;
		// Al aterrizar, UE5 vuelve a DefaultLandMovementMode: en Flying (el del nado) no se puede caminar ni saltar.
		Mov->DefaultLandMovementMode = MOVE_Walking;
		Mov->GravityScale = GravedadTierra;
		Mov->JumpZVelocity = VelocidadSalto;
		Mov->MaxWalkSpeed = VelocidadCorrer;
		Mov->MaxAcceleration = 3200.f;
		Mov->BrakingDecelerationWalking = 2800.f;
		Mov->GroundFriction = 8.f;
		Mov->AirControl = 0.8f;
		JumpMaxHoldTime = 0.18f;
		Mov->SetMovementMode(MOVE_Falling);
	}
	else
	{
		StopJumping();
		Capsula->SetCapsuleSize(55.f * EscalaColision, 60.f * EscalaColision);
		GetMesh()->SetRelativeScale3D(FVector(EscalaCuerpo));
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, MallaZNado));
		LargoBrazoObjetivo = DistanciaCamara;
		Mov->DefaultLandMovementMode = MOVE_Flying;
		Mov->GravityScale = 0.f;
		Mov->MaxAcceleration = Aceleracion;
		Mov->BrakingDecelerationFlying = Frenado;
		Mov->MaxFlySpeed = VelocidadNado;
		Mov->SetMovementMode(MOVE_Flying);
	}
	bEnAireAntes = false;
	bUnaVez = false;
	ClipActual = nullptr;
	Reproducir(bModoTierra ? AnimIdleTierra : AnimIdle, true); // evita un cuadro con un clip de otro esqueleto tras cambiar la malla
}

void AQuibarNadador::SetModoTierra(bool bTierra)
{
	// Cambiar el tamaño de la cápsula re-dispara solapes de AQuibarZonaTierra (entrar/salir) y eso vuelve aquí: sin guardia es un bucle infinito.
	if (bCambiandoModo || bModoTierra == bTierra)
	{
		return;
	}
	bCambiandoModo = true;
	bModoTierra = bTierra;
	AplicarModo();
	bCambiandoModo = false;
	// Salir del agua (sala a pie) o volver a ella: chapuzón y cambio de música y ambiente.
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Chapuzon);
		Audio->CambiarMusica(bTierra ? EQuibarMusica::Nivel2Sala : EQuibarMusica::Nivel2);
		Audio->CambiarAmbiente(bTierra ? EQuibarAmbiente::Sala : EQuibarAmbiente::Agua);
	}
}

void AQuibarNadador::TeletransportarA(const FVector& Destino, bool bTierra)
{
	SetModoTierra(bTierra);
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->StopMovementImmediately();
	SetActorLocation(Destino, false, nullptr, ETeleportType::TeleportPhysics);
	Mov->SetPlaneConstraintOrigin(Destino);
	PuntoReaparicion = Destino;
	bTieneApoyo = false;	// una plataforma de la zona anterior no vale como punto de regreso en la nueva
	bCaido = false;
	TumbadoCaida = 0.f;
	YawObjetivo = 0.f;
	YawActual = 0.f;
	EnfriamientoPortal = 1.5f;
	// La cámara salta con él (pantalla en negro): sin suavizado ni cambio gradual de distancia.
	Brazo->TargetArmLength = LargoBrazoObjetivo;
	Brazo->bEnableCameraLag = false;
	CuadrosSinSuavizado = 3;
	AplicarPose(0.f, FVector2D::ZeroVector, true);
}

void AQuibarNadador::Electrocutar(const FVector& Destino)
{
	// Intocable tras una descarga: como ya no se teletransporta, sigue dentro de la zona eléctrica y, sin esto, lo volverían a electrocutar enseguida.
	if (bElectrocutado || bCaido || Invulnerable > 0.f)
	{
		return;
	}
	bElectrocutado = true;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarDanio(EQuibarSonido::Chispazo);
	}
	if (AQuibarNadoGameMode* Partida = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>())
	{
		Partida->QuitarVida();
	}
	DestinoElectrocucion = Destino;
	bControlActivo = false;
	StopJumping();
	GetCharacterMovement()->StopMovementImmediately();
	float Duracion = 1.f;
	const float DuracionMinima = 1.8f; // el efecto de rayos X dura más que el clip (1,2 s) para que se aprecie
	TiempoElectro = 0.f;
	// Con el cuerpo oculto la pose dejaría de actualizarse y los huesos quedarían congelados: se fuerza el cálculo mientras dure el efecto.
	OpcionTickPoseAnterior = GetMesh()->VisibilityBasedAnimTickOption;
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	CrearRayosX();
	if (AnimPeceraElectrocutado && bPeceraPuesta)
	{
		ReproducirUnaVez(AnimPeceraElectrocutado);
		GetMesh()->PlayAnimation(AnimPeceraElectrocutado, true); // en bucle mientras dura el efecto
		Duracion = AnimPeceraElectrocutado->GetPlayLength();
	}
	else
	{
		ReproducirUnaVez(AnimGolpe);
	}
	Duracion = FMath::Max(Duracion, DuracionMinima);
	TiempoClip = Duracion; // la máquina de animación no interviene hasta que termina el efecto
	GetWorldTimerManager().SetTimer(TemporizadorElectrocucion, this, &AQuibarNadador::TerminarElectrocucion, Duracion, false);
}

void AQuibarNadador::CrearRayosX()
{
	USkeletalMeshComponent* M = GetMesh();
	if (!M || !MallaCuboX || !MallaEsferaX || !MallaCilindroX)
	{
		return;
	}
	if (!MIDSiluetaX && MatCuerpoX)
	{
		MIDSiluetaX = UMaterialInstanceDynamic::Create(MatCuerpoX, this);
		MIDSiluetaX->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.004f, 0.06f, 0.16f));
		MIDDestelloX = UMaterialInstanceDynamic::Create(MatCuerpoX, this);
		MIDDestelloX->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.75f, 0.95f, 1.f));
	}
	if (!MIDOjosX && MatHuesosX)
	{
		MIDOjosX = UMaterialInstanceDynamic::Create(MatHuesosX, this);
		MIDOjosX->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.f, 0.f, 0.01f));
	}
	const int32 N = M->GetNumBones();
	if (PalitosX.Num() != FMath::Max(N - 1, 0))
	{
		auto Nuevo = [this](UStaticMesh* Malla, UMaterialInterface* Mat, int32 Prioridad) -> UStaticMeshComponent*
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(Malla);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetMobility(EComponentMobility::Movable);
			if (Mat)
			{
				C->SetMaterial(0, Mat);
			}
			C->SetTranslucentSortPriority(Prioridad);
			C->SetVisibility(false);
			C->RegisterComponent();
			C->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
			return C;
		};
		PalitosX.Reset();
		NudosX.Reset();
		RayosX.Reset();
		ExtrasX.Reset();
		HuesosX.Reset();
		PadreHuesoX.Reset();
		for (int32 i = 0; i < N; ++i)
		{
			HuesosX.Add(M->GetBoneName(i));
			PadreHuesoX.Add(M->GetParentBone(M->GetBoneName(i)) == NAME_None ? INDEX_NONE : M->GetBoneIndex(M->GetParentBone(M->GetBoneName(i))));
			NudosX.Add(Nuevo(MallaEsferaX, MatHuesosX, 10));
			if (i > 0)
			{
				PalitosX.Add(Nuevo(MallaCilindroX, MatHuesosX, 10));
			}
		}
		ExtrasX.Add(Nuevo(MallaEsferaX, MatHuesosX, 10));  // cráneo
		ExtrasX.Add(Nuevo(MallaEsferaX, MIDOjosX, 20));    // cuenca izquierda
		ExtrasX.Add(Nuevo(MallaEsferaX, MIDOjosX, 20));    // cuenca derecha
		for (int32 i = 0; i < 3; ++i)
		{
			ExtrasX.Add(Nuevo(MallaCilindroX, MatHuesosX, 10)); // costillas
		}
		ExtrasX.Add(Nuevo(MallaEsferaX, MatHuesosX, 10));  // pelvis
		for (int32 i = 0; i < 10; ++i)
		{
			RayosX.Add(Nuevo(MallaCuboX, MatRayosX, 30));
		}
	}
	// Se recuerdan los materiales del cuerpo para devolverlos al terminar (el vidrio de la pecera no se toca).
	MatOriginalesX.Reset();
	for (int32 i = 0; i < M->GetNumMaterials(); ++i)
	{
		MatOriginalesX.Add(M->GetMaterial(i));
	}
}

void AQuibarNadador::PonerMaterialCuerpo(UMaterialInterface* Mat)
{
	USkeletalMeshComponent* M = GetMesh();
	for (int32 i = 0; i < MatOriginalesX.Num(); ++i)
	{
		const bool bVidrio = MatOriginalesX[i] && MatOriginalesX[i]->GetName().Contains(TEXT("Glass"));
		M->SetMaterial(i, (Mat && !bVidrio) ? Mat : MatOriginalesX[i].Get());
	}
}

void AQuibarNadador::OcultarRayosX()
{
	for (UStaticMeshComponent* C : PalitosX) { C->SetVisibility(false); }
	for (UStaticMeshComponent* C : NudosX) { C->SetVisibility(false); }
	for (UStaticMeshComponent* C : ExtrasX) { C->SetVisibility(false); }
	for (UStaticMeshComponent* C : RayosX) { C->SetVisibility(false); }
	PonerMaterialCuerpo(nullptr);
	GetMesh()->SetVisibility(true);
	GetMesh()->VisibilityBasedAnimTickOption = OpcionTickPoseAnterior;
}

void AQuibarNadador::ActualizarRayosX(float DeltaTime)
{
	TiempoElectro += DeltaTime;
	USkeletalMeshComponent* M = GetMesh();
	// Estroboscopio de dibujo animado (como el estudio): cuadro 1 = silueta oscura con los huesos por dentro, cuadro 2 = destello celeste.
	const int32 Tick = FMath::FloorToInt(TiempoElectro * 15.f);
	const bool bEsqueleto = (Tick % 2) == 0;
	M->SetVisibility(true);
	PonerMaterialCuerpo(bEsqueleto ? Cast<UMaterialInterface>(MIDSiluetaX) : Cast<UMaterialInterface>(MIDDestelloX));
	if (MIDSiluetaX && MIDDestelloX)
	{
		// Silueta con un leve brillo azul que late; el destello oscila entre celeste y casi blanco.
		MIDSiluetaX->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.004f, 0.06f + 0.05f * FMath::Sin(TiempoElectro * 40.f), 0.16f));
		MIDDestelloX->SetVectorParameterValue(TEXT("Color"), (Tick % 4 == 1) ? FLinearColor(1.f, 1.f, 1.f) : FLinearColor(0.55f, 0.9f, 1.f));
	}
	auto Hueso = [&](const TCHAR* Nombre, FVector& Pos) -> bool
	{
		const int32 Idx = HuesosX.IndexOfByKey(FName(Nombre));
		if (Idx == INDEX_NONE) { return false; }
		Pos = M->GetBoneLocation(HuesosX[Idx], EBoneSpaces::WorldSpace);
		return true;
	};
	const float Radio = 0.07f;
	for (int32 i = 1; i < HuesosX.Num() && i - 1 < PalitosX.Num(); ++i)
	{
		const FVector A = M->GetBoneLocation(HuesosX[PadreHuesoX[i] >= 0 ? PadreHuesoX[i] : 0], EBoneSpaces::WorldSpace);
		const FVector B = M->GetBoneLocation(HuesosX[i], EBoneSpaces::WorldSpace);
		const FVector D = B - A;
		const float L = D.Size();
		UStaticMeshComponent* Palito = PalitosX[i - 1];
		Palito->SetVisibility(bEsqueleto && L > 1.f);
		if (L > 1.f)
		{
			Palito->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(D).ToQuat(), (A + B) * 0.5f, FVector(Radio, Radio, L / 100.f)));
		}
		UStaticMeshComponent* Nudo = NudosX[i];
		Nudo->SetVisibility(bEsqueleto);
		Nudo->SetWorldTransform(FTransform(FQuat::Identity, B, FVector(0.13f)));
	}
	if (NudosX.Num() > 0)
	{
		NudosX[0]->SetVisibility(bEsqueleto);
		NudosX[0]->SetWorldTransform(FTransform(FQuat::Identity, M->GetBoneLocation(HuesosX[0], EBoneSpaces::WorldSpace), FVector(0.13f)));
	}
	// Cráneo con cuencas, costillas y pelvis, fijados a los huesos.
	if (ExtrasX.Num() == 7)
	{
		for (UStaticMeshComponent* C : ExtrasX) { C->SetVisibility(bEsqueleto); }
		FVector Cabeza, Cuello, Esp1, Esp2, Caderas;
		if (Hueso(TEXT("Head"), Cabeza) && Hueso(TEXT("Neck"), Cuello))
		{
			const FVector Arriba = (Cabeza - Cuello).GetSafeNormal();
			const FVector Centro = Cabeza + Arriba * 14.f;
			ExtrasX[0]->SetWorldTransform(FTransform(FQuat::Identity, Centro, FVector(0.34f, 0.3f, 0.3f)));
			ExtrasX[1]->SetWorldTransform(FTransform(FQuat::Identity, Centro + FVector(-7.f, -12.f, 1.f), FVector(0.11f, 0.06f, 0.13f)));
			ExtrasX[2]->SetWorldTransform(FTransform(FQuat::Identity, Centro + FVector(7.f, -12.f, 1.f), FVector(0.11f, 0.06f, 0.13f)));
		}
		if (Hueso(TEXT("Spine1"), Esp1) && Hueso(TEXT("Spine2"), Esp2))
		{
			for (int32 k = 0; k < 3; ++k)
			{
				const FVector P = FMath::Lerp(Esp1, Esp2, 0.15f + 0.35f * k);
				// Costilla = barra horizontal (eje X del mundo) cada vez más estrecha hacia abajo.
				ExtrasX[3 + k]->SetWorldTransform(FTransform(FRotator(0.f, 0.f, 90.f).Quaternion(), P, FVector(0.06f, 0.06f, 0.32f - 0.05f * k)));
			}
		}
		if (Hueso(TEXT("Hips"), Caderas))
		{
			ExtrasX[6]->SetWorldTransform(FTransform(FQuat::Identity, Caderas, FVector(0.3f, 0.16f, 0.16f)));
		}
	}
	for (int32 i = 0; i < RayosX.Num(); ++i)
	{
		RayosX[i]->SetVisibility((Tick + i) % 3 != 0); // los rayos parpadean desfasados
	}
	QuibarElectricidad::AnimarChispas(RayosX, TiempoElectro * 3.f, FVector(0.f, 0.f, 0.f), FVector(80.f, 30.f, 100.f), RayosX.Num(), 150.f);
}

void AQuibarNadador::TerminarElectrocucion()
{
	OcultarRayosX();
	bElectrocutado = false;
	// Se queda donde lo alcanzó la descarga (sin teletransporte). El punto de reaparición por caída no cambia.
	GetCharacterMovement()->StopMovementImmediately();
	Invulnerable = DuracionInvulnerable;	// parpadea y no recibe otra descarga mientras se aparta
	if (bPeceraPuesta)
	{
		// Se deja decidir la animación al estado (ver Reaparecer: el clip de golpe quedaría congelado).
		bUnaVez = false;
		bAterrizando = false;
		ClipActual = nullptr;
	}
	else
	{
		ReproducirUnaVez(AnimGolpe);
	}
	// Si la descarga se llevó la última vida, la partida ya está detenida y el control no vuelve.
	const AQuibarNadoGameMode* Partida = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>();
	bControlActivo = !(Partida && Partida->EstaAgotado());
}

void AQuibarNadador::Reaparecer()
{
	UCharacterMovementComponent* Mov = GetCharacterMovement();
	Mov->StopMovementImmediately();
	SetActorLocation(PuntoReaparicion, false, nullptr, ETeleportType::TeleportPhysics);
	Brazo->bEnableCameraLag = false;
	CuadrosSinSuavizado = 3;
	if (bPeceraPuesta)
	{
		// Sin clip de golpe propio: AnimGolpe se traduciría al idle y quedaría congelado en su último cuadro. Se deja decidir al estado.
		bUnaVez = false;
		bAterrizando = false;
		ClipActual = nullptr;
	}
	else
	{
		ReproducirUnaVez(AnimGolpe);
	}
}

void AQuibarNadador::GuiarHacia(const FVector& Destino, float Duracion)
{
	GetCharacterMovement()->StopMovementImmediately();
	GuiaOrigen = GetActorLocation();
	GuiaDestino = Destino;
	GuiaDuracion = FMath::Max(Duracion, 0.05f);
	GuiaT = 0.f;
	bGuiado = true;
}

void AQuibarNadador::Celebrar()
{
	if (bFinal)
	{
		return;
	}
	bControlActivo = false;
	bCelebrarAlTerminar = false;
	bReanudarAlTerminar = false;
	bUnaVez = false;
	bAterrizando = false;
	bFinal = true;
	ClipActual = nullptr;
	Reproducir(AnimCelebrar, true);
}

void AQuibarNadador::ReanudarTrasRescate()
{
	bFinal = false;
	bCelebrarAlTerminar = false;
	bReanudarAlTerminar = false;
	bUnaVez = false;
	ClipActual = nullptr;
	bControlActivo = true;
}
