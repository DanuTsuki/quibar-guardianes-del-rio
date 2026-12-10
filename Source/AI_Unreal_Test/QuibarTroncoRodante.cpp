#include "QuibarTroncoRodante.h"
#include "QuibarAudioSubsystem.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AQuibarTroncoRodante::AQuibarTroncoRodante()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Raiz);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("NoCollision"));	// el golpe se calcula por distancia
	Malla->SetCastShadow(true);

	ZonaActivacion = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaActivacion"));
	ZonaActivacion->SetupAttachment(Raiz);
	ZonaActivacion->SetCollisionProfileName(TEXT("NoCollision"));
	ZonaActivacion->SetBoxExtent(FVector(400.f, 400.f, 300.f));
	ZonaActivacion->SetRelativeLocation(FVector(0.f, 0.f, 300.f));
	ZonaActivacion->ShapeColor = FColor(255, 160, 40);
}

void AQuibarTroncoRodante::BeginPlay()
{
	Super::BeginPlay();
	PuntoInicio = GetActorLocation();
	// La zona de activación se queda quieta en el mundo; el actor se mueve con el tronco.
	ZonaActivacion->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

	RadioEfectivo = Radio;
	if (Malla->GetStaticMesh())
	{
		const FVector E = Malla->GetStaticMesh()->GetBounds().BoxExtent * Malla->GetComponentScale();
		if (RadioEfectivo <= 0.f)
		{
			RadioEfectivo = FMath::Max(E.X, E.Z);
		}
		MedioLargo = FMath::Max(E.Y - RadioEfectivo * 0.2f, 0.f);	// el eje del golpe es un segmento algo más corto que el tronco
	}
	RadioEfectivo = FMath::Max(RadioEfectivo, 30.f);
	// Signo con el que un ángulo positivo sobre el eje Y hace avanzar la parte alta hacia +X (convención de rotación de UE).
	const FQuat Q(FVector::RightVector, 0.2f);
	SignoRodar = Q.RotateVector(FVector(0.f, 0.f, 100.f)).X > 0.f ? 1.f : -1.f;
	Reiniciar();
}

void AQuibarTroncoRodante::Reiniciar()
{
	Fase = EFase::Espera;
	SetActorLocation(PuntoInicio);
	SetActorRotation(FRotator::ZeroRotator);
	Malla->SetRelativeRotation(FRotator::ZeroRotator);
	Malla->SetVisibility(false);
	Velocidad = 0.f;
	AnguloRodar = 0.f;
	RelojFase = 0.f;
	VelocidadVertical = FVector::ZeroVector;
	bJugadorDentroAntes = true;	// obliga a salir y volver a entrar para reactivarlo
}

bool AQuibarTroncoRodante::BuscarSuelo(const FVector& Centro, float& OutZ) const
{
	FHitResult Hit;
	FCollisionQueryParams P(SCENE_QUERY_STAT(TroncoSuelo), false, this);
	if (APawn* J = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		P.AddIgnoredActor(J);
	}
	const FVector Inicio = Centro + FVector(0.f, 0.f, RadioEfectivo * 0.5f);
	const FVector Fin = Centro - FVector(0.f, 0.f, RadioEfectivo + 250.f);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Inicio, Fin, ECC_Visibility, P))
	{
		OutZ = Hit.ImpactPoint.Z;
		return true;
	}
	return false;
}

void AQuibarTroncoRodante::Activar()
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::TroncoCae);
		Audio->ReproducirSFX(EQuibarSonido::TroncoRueda);
	}
	Fase = EFase::Cayendo;
	RelojFase = 0.f;
	Malla->SetVisibility(true);
	SetActorLocation(PuntoInicio + FVector(0.f, 0.f, AlturaCaida));
	VelocidadVertical = FVector::ZeroVector;
	Velocidad = VelocidadInicial;
	// Mira de entrada hacia el jugador.
	if (const APawn* J = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector D = J->GetActorLocation() - GetActorLocation();
		Rumbo = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	}
	SetActorRotation(FRotator(0.f, Rumbo, 0.f));
	AlActivarse.Broadcast();
}

void AQuibarTroncoRodante::ComprobarGolpe(float Dt)
{
	CooldownGolpe = FMath::Max(0.f, CooldownGolpe - Dt);
	ACharacter* J = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!J || CooldownGolpe > 0.f)
	{
		return;
	}
	// Distancia del jugador al eje del tronco (segmento a lo largo de Y local), no a su centro: el tronco puede ser muy largo.
	const FVector Eje = GetActorRightVector();
	const FVector Rel = J->GetActorLocation() - GetActorLocation();
	const float T = FMath::Clamp(FVector::DotProduct(Rel, Eje), -MedioLargo, MedioLargo);
	const FVector D = Rel - Eje * T;
	const float Alcance = RadioEfectivo + 55.f;	// radio del tronco + cápsula del personaje
	if (D.SizeSquared() < Alcance * Alcance)
	{
		CooldownGolpe = EnfriamientoGolpe;
		FVector Dir = D.GetSafeNormal2D();
		if (Dir.IsNearlyZero())
		{
			Dir = GetActorForwardVector();
		}
		J->LaunchCharacter(Dir * EmpujeHorizontal + FVector(0.f, 0.f, EmpujeVertical), true, true);
		if (Danio > 0.f)
		{
			UGameplayStatics::ApplyDamage(J, Danio, nullptr, this, nullptr);
		}
		AlGolpearJugador.Broadcast(J);
	}
}

void AQuibarTroncoRodante::Rodar(float Dt)
{
	// Giro hacia el jugador con velocidad limitada.
	if (const APawn* J = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const FVector D = J->GetActorLocation() - GetActorLocation();
		const float Objetivo = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		const float Delta = FMath::FindDeltaAngleDegrees(Rumbo, Objetivo);
		Rumbo += FMath::Clamp(Delta, -TasaGiro * Dt, TasaGiro * Dt);
		if (DistanciaMaxima > 0.f && D.Size2D() > DistanciaMaxima)
		{
			Fase = EFase::Terminado;
			RelojFase = 0.f;
			Malla->SetVisibility(false);
			return;
		}
	}
	Velocidad = FMath::Min(Velocidad + Aceleracion * Dt, VelocidadMaxima);
	const FVector Dir = FRotator(0.f, Rumbo, 0.f).Vector();
	FVector Pos = GetActorLocation() + Dir * Velocidad * Dt;

	float ZSuelo = 0.f;
	if (BuscarSuelo(Pos, ZSuelo))
	{
		const float ZObjetivo = ZSuelo + RadioEfectivo;
		Pos.Z = FMath::FInterpTo(Pos.Z, ZObjetivo, Dt, 14.f);
	}
	else
	{
		// Hueco: conserva la velocidad horizontal y se despeña.
		Fase = EFase::Despenando;
		VelocidadHorizontal = Dir * Velocidad;
		VelocidadVertical = FVector::ZeroVector;
		AlCaerEnHueco.Broadcast();
	}
	SetActorLocation(Pos);
	SetActorRotation(FRotator(0.f, Rumbo, 0.f));
	AnguloRodar += SignoRodar * FMath::RadiansToDegrees(Velocidad * Dt / RadioEfectivo);
	Malla->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(AnguloRodar)));
}

void AQuibarTroncoRodante::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	DeltaTime = FMath::Min(DeltaTime, 0.05f);	// movimiento cinemático: un cuadro largo no debe atravesar el suelo
	RelojFase += DeltaTime;

	switch (Fase)
	{
	case EFase::Espera:
	{
		const APawn* J = UGameplayStatics::GetPlayerPawn(this, 0);
		bool bDentro = false;
		if (J)
		{
			const FVector L = ZonaActivacion->GetComponentTransform().InverseTransformPositionNoScale(J->GetActorLocation());
			const FVector E = ZonaActivacion->GetUnscaledBoxExtent() * ZonaActivacion->GetComponentScale();
			bDentro = FMath::Abs(L.X) <= E.X && FMath::Abs(L.Y) <= E.Y && FMath::Abs(L.Z) <= E.Z;
		}
		if (bDentro && !bJugadorDentroAntes)
		{
			Activar();
		}
		bJugadorDentroAntes = bDentro;
		break;
	}
	case EFase::Cayendo:
	{
		VelocidadVertical.Z -= Gravedad * DeltaTime;
		const FVector Anterior = GetActorLocation();
		FVector Pos = Anterior + VelocidadVertical * DeltaTime;
		// Traza barrida: de la posición anterior a donde quedaría la base del tronco, para no atravesar el suelo en un cuadro largo.
		FHitResult Impacto;
		FCollisionQueryParams P(SCENE_QUERY_STAT(TroncoCaida), false, this);
		if (APawn* J = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			P.AddIgnoredActor(J);
		}
		if (VelocidadVertical.Z < 0.f && GetWorld()->LineTraceSingleByChannel(Impacto, Anterior + FVector(0.f, 0.f, RadioEfectivo * 0.25f), Pos - FVector(0.f, 0.f, RadioEfectivo), ECC_Visibility, P))
		{
			Pos.Z = Impacto.ImpactPoint.Z + RadioEfectivo;
			Fase = EFase::Rodando;
		}
		SetActorLocation(Pos);
		// Gira un poco mientras cae.
		AnguloRodar += SignoRodar * 180.f * DeltaTime;
		Malla->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(AnguloRodar)));
		ComprobarGolpe(DeltaTime);
		if (Pos.Z < PuntoInicio.Z - ProfundidadCaida)	// cayó fuera del mundo sin encontrar suelo
		{
			Fase = EFase::Terminado;
			RelojFase = 0.f;
			Malla->SetVisibility(false);
		}
		break;
	}
	case EFase::Rodando:
		Rodar(DeltaTime);
		ComprobarGolpe(DeltaTime);
		break;
	case EFase::Despenando:
	{
		VelocidadVertical.Z -= Gravedad * DeltaTime;
		const FVector Pos = GetActorLocation() + (VelocidadHorizontal + VelocidadVertical) * DeltaTime;
		SetActorLocation(Pos);
		AnguloRodar += SignoRodar * FMath::RadiansToDegrees(VelocidadHorizontal.Size() * DeltaTime / RadioEfectivo);
		Malla->SetRelativeRotation(FQuat(FVector::RightVector, FMath::DegreesToRadians(AnguloRodar)));
		ComprobarGolpe(DeltaTime);
		if (Pos.Z < PuntoInicio.Z - ProfundidadCaida)
		{
			Fase = EFase::Terminado;
			RelojFase = 0.f;
			Malla->SetVisibility(false);
		}
		break;
	}
	case EFase::Terminado:
		if (RelojFase >= TiempoReinicio)
		{
			Reiniciar();
			bJugadorDentroAntes = true;
		}
		break;
	}
}
