#include "QuibarPlataformaTrampa.h"
#include "QuibarAudioSubsystem.h"

#include "QuibarNadador.h"
#include "QuibarPlataformasDatos.inl"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AQuibarPlataformaTrampa::AQuibarPlataformaTrampa()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	auto Pieza = [this](const TCHAR* Nombre, bool bColision) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(GetRootComponent());
		C->SetCollisionProfileName(bColision ? TEXT("BlockAll") : TEXT("NoCollision"));
		C->SetMobility(EComponentMobility::Movable);
		return C;
	};
	Base = Pieza(TEXT("Base"), true);
	PeligroA = Pieza(TEXT("PeligroA"), false);
	PeligroB = Pieza(TEXT("PeligroB"), false);
	Extra = Pieza(TEXT("Extra"), false);
	PeligroA->SetCastShadow(false);
	PeligroB->SetCastShadow(false);

	ZonaPie = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaPie"));
	ZonaPie->SetupAttachment(GetRootComponent());
	ZonaPie->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	ZonaPie->SetGenerateOverlapEvents(true);
	ZonaPie->SetHiddenInGame(true);
	ZonaPie->ShapeColor = FColor(80, 220, 120);
	ZonaPie->SetBoxExtent(FVector(200.f, 180.f, 50.f));
	ZonaPie->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
}

void AQuibarPlataformaTrampa::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Base->SetStaticMesh(MallaBase);
	PeligroA->SetStaticMesh(MallaPeligroA);
	PeligroB->SetStaticMesh(MallaPeligroB);
	Extra->SetStaticMesh(MallaExtra);

	// El balancín (11) tiene el tablero en Extra, con colisión; en la 5 Extra es solo el volante.
	Extra->SetCollisionProfileName(Indice == 11 ? TEXT("BlockAll") : TEXT("NoCollision"));

	// La zona de pisada cubre la superficie de la pieza más ancha.
	float MediaX = 0.f, MediaY = 0.f;
	for (const UStaticMeshComponent* C : { Base.Get(), Extra.Get() })
	{
		if (C && C->GetStaticMesh())
		{
			const FBoxSphereBounds B = C->GetStaticMesh()->GetBounds();
			MediaX = FMath::Max(MediaX, B.BoxExtent.X + FMath::Abs(B.Origin.X));
			MediaY = FMath::Max(MediaY, B.BoxExtent.Y);
		}
	}
	MediaX = MediaX > 0.f ? MediaX : 200.f;
	MediaY = MediaY > 0.f ? MediaY : 180.f;
	ZonaPie->SetBoxExtent(FVector(MediaX * 0.96f, MediaY * 0.94f, 50.f));
	MediaLongitud = MediaX;
}

void AQuibarPlataformaTrampa::BeginPlay()
{
	Super::BeginPlay();
	OnConstruction(GetActorTransform()); // MediaLongitud no se guarda: en PIE el actor no repite la construcción
	Origen = GetActorLocation();
	// Signo para que un ángulo positivo baje el lado +X del balancín (depende de la convención de rotación).
	const FQuat Q(FVector::RightVector, 0.2f);
	SignoInclinacion = Q.RotateVector(FVector(100.f, 0.f, 0.f)).Z < 0.f ? 1.f : -1.f;
	if (Indice == 11 && Extra)
	{
		PeligroA->AttachToComponent(Extra, FAttachmentTransformRules::KeepRelativeTransform); // los pinchos del centro se inclinan con el tablero
	}
}

float AQuibarPlataformaTrampa::AlturaCiclo(float Tiempo) const
{
	const float TiempoSubida = 0.12f, TiempoBajada = 0.4f;
	const float Ciclo = TiempoReposo + TiempoAviso + TiempoSubida + TiempoArriba + TiempoBajada;
	float T = FMath::Fmod(Tiempo + Desfase, Ciclo);
	if (T < 0.f)
	{
		T += Ciclo;
	}
	if (T < TiempoReposo)
	{
		return 0.f;
	}
	T -= TiempoReposo;
	if (T < TiempoAviso)
	{
		return 0.3f * (T / FMath::Max(TiempoAviso, 0.01f)); // asoman y tiemblan
	}
	T -= TiempoAviso;
	if (T < TiempoSubida)
	{
		return FMath::Lerp(0.3f, 1.f, T / TiempoSubida);
	}
	T -= TiempoSubida;
	if (T < TiempoArriba)
	{
		return 1.f;
	}
	T -= TiempoArriba;
	return 1.f - FMath::Clamp(T / TiempoBajada, 0.f, 1.f);
}

bool AQuibarPlataformaTrampa::EstaEncima(const AQuibarNadador* N) const
{
	return N && N->EstaEnTierra() && !N->GetCharacterMovement()->IsFalling() && ZonaPie->IsOverlappingActor(N);
}

bool AQuibarPlataformaTrampa::PinchosTocan(const UStaticMeshComponent* Comp, int32 Slot, const AQuibarNadador* N) const
{
	const FQuibarEsferaDato* Datos = nullptr;
	int32 Num = 0;
	QuibarEsferasPlataforma(Indice, Slot, Datos, Num);
	if (!Comp || !Datos || Num == 0)
	{
		return false;
	}
	const FTransform T = Comp->GetComponentTransform();
	const FVector Centro = N->GetActorLocation();
	const float Mitad = N->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Radio = N->GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.85f;
	const FVector A = Centro - FVector(0.f, 0.f, FMath::Max(Mitad - Radio, 0.f));
	const FVector B = Centro + FVector(0.f, 0.f, FMath::Max(Mitad - Radio, 0.f));
	for (int32 i = 0; i < Num; ++i)
	{
		FVector P = T.TransformPosition(FVector(Datos[i].X, Datos[i].Y, Datos[i].Z));
		P.Y = Centro.Y; // el juego es 2D (plano del nadador): las filas de pinchos de delante y detrás cuentan como una sola
		const float Cerca = FVector::Dist(P, FMath::ClosestPointOnSegment(P, A, B));
		if (Cerca < Datos[i].R + Radio)
		{
			return true;
		}
	}
	return false;
}

void AQuibarPlataformaTrampa::Danar(AQuibarNadador* N)
{
	// Reaparece sobre la plataforma, en el extremo del que venía (la cinta siempre lo devuelve al inicio).
	const float Lado = (Indice == 9 || N->GetActorLocation().X < GetActorLocation().X) ? -1.f : 1.f;
	const FVector Destino = GetActorLocation() + FVector(Lado * (MediaLongitud - 70.f), 0.f, 115.f);
	N->FijarPuntoReaparicion(Destino);
	N->Reaparecer();
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarDanio(EQuibarSonido::Pinchos);
	}
	EnfriamientoDanio = 0.9f;
}

void AQuibarPlataformaTrampa::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	if (!Mundo || !Mundo->IsGameWorld())
	{
		return;
	}
	Reloj += DeltaTime;
	EnfriamientoDanio = FMath::Max(0.f, EnfriamientoDanio - DeltaTime);
	EnfriamientoRebote = FMath::Max(0.f, EnfriamientoRebote - DeltaTime);
	AQuibarNadador* N = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0));

	bool bPinchosA = true, bPinchosB = true; // ¿hacen daño ahora?

	switch (Indice)
	{
	case 1:
	case 4:
	{
		// Retráctiles: se aplastan en Z contra su base (así no asoman por debajo de la plataforma). En la 4 las dos trampas se alternan.
		const float Ciclo = TiempoReposo + TiempoAviso + 0.12f + TiempoArriba + 0.4f;
		const float AltA = AlturaCiclo(Reloj);
		const float AltB = Indice == 4 ? AlturaCiclo(Reloj + Ciclo * 0.5f) : 0.f;
		const float Temblor = 2.5f * FMath::Sin(Reloj * 55.f);
		PeligroA->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(0.03f, AltA)));
		PeligroA->SetRelativeLocation(FVector((AltA < 0.35f && AltA > 0.f) ? Temblor : 0.f, 0.f, 0.f));
		bPinchosA = AltA >= UmbralDanio;
		if (Indice == 4)
		{
			PeligroB->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(0.03f, AltB)));
			PeligroB->SetRelativeLocation(FVector((AltB < 0.35f && AltB > 0.f) ? Temblor : 0.f, 0.f, 0.f));
			bPinchosB = AltB >= UmbralDanio;
		}
		break;
	}
	case 3:
		PeligroA->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(VelocidadGiro) * Reloj));
		break;
	case 5:
		Extra->SetRelativeRotation(FQuat(FVector::RightVector, 0.8f * FMath::Sin(Reloj * 1.5f))); // volante que se balancea
		break;
	case 6:
		if (N)
		{
			if (EstadoRejilla == 0 && EstaEncima(N))
			{
				EstadoRejilla = 1;
				TiempoRejilla = 0.f;
				if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
				{
					Audio->ReproducirSFX(EQuibarSonido::Crujido);
				}
			}
		}
		TiempoRejilla += DeltaTime;
		if (EstadoRejilla == 1)
		{
			SetActorLocation(Origen + FVector(0.f, 0.f, 2.5f * FMath::Sin(Reloj * 60.f)), false);
			if (TiempoRejilla >= TiempoQuebrar)
			{
				EstadoRejilla = 2;
				TiempoRejilla = 0.f;
				if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
				{
					Audio->ReproducirSFX(EQuibarSonido::Rejilla);
				}
			}
		}
		else if (EstadoRejilla == 2)
		{
			SetActorLocation(Origen - FVector(0.f, 0.f, 0.5f * 1800.f * TiempoRejilla * TiempoRejilla), false);
			if (TiempoRejilla > 0.2f)
			{
				Base->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			if (TiempoRejilla > 1.3f)
			{
				EstadoRejilla = 3;
				TiempoRejilla = 0.f;
				SetActorHiddenInGame(true);
			}
		}
		else if (EstadoRejilla == 3 && TiempoRejilla > TiempoRegreso)
		{
			EstadoRejilla = 0;
			SetActorLocation(Origen, false);
			SetActorHiddenInGame(false);
			Base->SetCollisionProfileName(TEXT("BlockAll"));
		}
		bPinchosA = EstadoRejilla < 2;
		break;
	case 7:
		SetActorLocation(Origen + FVector(0.f, 0.f, AmplitudElevador * FMath::Sin(Reloj * 2.f * PI / PeriodoElevador)), false);
		break;
	case 8:
		if (N && EnfriamientoRebote <= 0.f && N->EstaEnTierra() && ZonaPie->IsOverlappingActor(N) && N->GetVelocity().Z <= 80.f)
		{
			N->LaunchCharacter(FVector(0.f, 0.f, FuerzaRebote), false, true);
			EnfriamientoRebote = 0.5f;
			if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
			{
				Audio->ReproducirSFX(EQuibarSonido::Trampolin);
			}
		}
		break;
	case 9:
		if (EstaEncima(N))
		{
			N->AddActorWorldOffset(FVector(VelocidadCinta * DeltaTime, 0.f, 0.f), true);
		}
		break;
	case 10:
	{
		const float W = 2.f * PI / PeriodoPendulo;
		PeligroA->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(AmplitudPendulo) * FMath::Sin(Reloj * W)));
		PeligroB->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(AmplitudPendulo) * FMath::Sin(Reloj * W + PI)));
		break;
	}
	case 11:
	{
		float Objetivo = 0.f;
		if (EstaEncima(N))
		{
			Objetivo = FMath::Clamp((N->GetActorLocation().X - GetActorLocation().X) / FMath::Max(MediaLongitud, 1.f), -1.f, 1.f) * InclinacionMax;
		}
		InclinacionActual = FMath::FInterpTo(InclinacionActual, Objetivo, DeltaTime, 2.5f);
		Extra->SetRelativeRotation(FQuat(FVector::RightVector, SignoInclinacion * FMath::DegreesToRadians(InclinacionActual)));
		break;
	}
	case 12:
		PeligroA->SetRelativeRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(VelocidadGiro * 0.5f) * Reloj));
		break;
	default:
		break;
	}

	// Daño por pinchos.
	if (N && N->EstaEnTierra() && EnfriamientoDanio <= 0.f && !(Indice == 6 && EstadoRejilla >= 2))
	{
		if ((bPinchosA && PinchosTocan(PeligroA, 0, N)) || (bPinchosB && PinchosTocan(PeligroB, 1, N)))
		{
			Danar(N);
		}
	}
}
