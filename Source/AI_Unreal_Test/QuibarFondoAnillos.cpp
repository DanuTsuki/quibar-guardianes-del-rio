#include "QuibarFondoAnillos.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AQuibarFondoAnillos::AQuibarFondoAnillos()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;	// después de mover peón y cámara en el mismo cuadro

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCastShadow(false);
	Malla->bReceivesDecals = false;
}

void AQuibarFondoAnillos::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* Peon = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Peon)
	{
		return;
	}
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector CentroXY = Cam ? Cam->GetCameraLocation() : Peon->GetActorLocation();
	const float ZObjetivo = Peon->GetActorLocation().Z + OffsetZ;

	const float ZActual = GetActorLocation().Z;
	const float Z = bInicializado ? FMath::FInterpTo(ZActual, ZObjetivo, DeltaSeconds, VelocidadZ) : ZObjetivo;
	bInicializado = true;
	SetActorLocation(FVector(CentroXY.X, CentroXY.Y, Z));
}
