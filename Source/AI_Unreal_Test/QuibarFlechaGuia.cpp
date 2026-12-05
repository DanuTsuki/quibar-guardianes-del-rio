#include "QuibarFlechaGuia.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarNadoGameMode.h"
#include "QuibarRedRescate.h"
#include "UObject/ConstructorHelpers.h"

AQuibarFlechaGuia::AQuibarFlechaGuia()
{
	PrimaryActorTick.bCanEverTick = true;

	// Todo Movable: las mallas estáticas nacen Static y no seguirían al actor (quedarían en el origen).
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Raiz);

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetupAttachment(Raiz);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCastShadow(false);

	// Malla lowpoly de 100 cm apuntando a +X con el material M_FlechaGuia ya asignado (paleta amarillo/naranja).
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Flecha(TEXT("/Game/Quibar/Materiales/SM_FlechaGuia.SM_FlechaGuia"));
	if (Flecha.Succeeded())
	{
		Malla->SetStaticMesh(Flecha.Object);
	}
}

void AQuibarFlechaGuia::BeginPlay()
{
	Super::BeginPlay();
	SetActorHiddenInGame(true);

	for (TActorIterator<AQuibarRedRescate> It(GetWorld()); It; ++It)
	{
		Red = *It;
		break;
	}
	GameModeCache = Cast<AQuibarNadoGameMode>(UGameplayStatics::GetGameMode(this));
	NadadorCache = UGameplayStatics::GetPlayerPawn(this, 0);
	CamaraCache = UGameplayStatics::GetPlayerCameraManager(this, 0);
}

bool AQuibarFlechaGuia::DebeMostrarse() const
{
	if (const AQuibarNadoGameMode* GM = GameModeCache.Get())
	{
		if (GM->EstaAgotado() || GM->EstaTerminado())
		{
			return false;
		}
	}
	return !(Red && Red->EstaLiberado());
}

void AQuibarFlechaGuia::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!Red)
	{
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
		return;
	}
	if (!NadadorCache.IsValid())
	{
		NadadorCache = UGameplayStatics::GetPlayerPawn(this, 0);
	}
	const APawn* Nadador = NadadorCache.Get();
	if (!Nadador)
	{
		SetActorHiddenInGame(true);
		return;
	}

	const bool bMostrar = DebeMostrarse();
	Visible = FMath::FInterpConstantTo(Visible, bMostrar ? 1.f : 0.f, DeltaTime, 3.f);
	SetActorHiddenInGame(Visible <= 0.01f);
	if (Visible <= 0.01f)
	{
		if (!bMostrar)
		{
			SetActorTickEnabled(false);
		}
		return;
	}

	Reloj += DeltaTime;
	const float Latido = 1.f + 0.1f * FMath::Sin(Reloj * VelocidadLatido);

	// Compensa la distancia de cámara: nadando está a 32 m y a pie a 13 m; la flecha mantiene el mismo tamaño en pantalla.
	float Factor = 1.f;
	if (!CamaraCache.IsValid())
	{
		CamaraCache = UGameplayStatics::GetPlayerCameraManager(this, 0);
	}
	if (const APlayerCameraManager* Cam = CamaraCache.Get())
	{
		Factor = FMath::Clamp(FVector::Dist(Cam->GetCameraLocation(), Nadador->GetActorLocation()) / DistanciaCamaraReferencia, 0.2f, 3.f);
	}

	// Posición: sobre Quíbar, con balanceo suave.
	FVector Pos = Nadador->GetActorLocation();
	Pos.Z += (AlturaSobreNadador + Balanceo * FMath::Sin(Reloj * VelocidadLatido * 0.5f)) * Factor;
	Pos.Y -= AdelantoHaciaCamara * Factor; // la cámara lateral del nivel 2 mira hacia +Y
	SetActorLocation(Pos);

	// Dirección hacia el pez en el plano de la cámara lateral (X horizontal, Z vertical).
	const FVector Objetivo = Red->GetActorLocation();
	FVector Dir(Objetivo.X - Pos.X, 0.f, Objetivo.Z - Pos.Z);
	if (!Dir.Normalize())
	{
		Dir = FVector::ForwardVector;
	}
	RotActual = FMath::RInterpTo(RotActual, Dir.Rotation(), DeltaTime, VelocidadGiro);
	SetActorRotation(RotActual);

	// Aparece creciendo y late.
	SetActorScale3D(FVector(Escala * Factor * Latido * FMath::SmoothStep(0.f, 1.f, Visible)));
}
