#include "QuibarBloqueo.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AQuibarBloqueo::AQuibarBloqueo()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Caja = CreateDefaultSubobject<UBoxComponent>(TEXT("Caja"));
	SetRootComponent(Caja);
	Caja->SetHiddenInGame(true);
	Caja->ShapeColor = FColor(230, 60, 60);
	Caja->SetBoxExtent(Extension);
	SetActivo(true);
}

void AQuibarBloqueo::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Caja->SetBoxExtent(Extension);
}

void AQuibarBloqueo::BeginPlay()
{
	Super::BeginPlay();
	const bool bPorPosicion = CerrarCuandoXMayorA > -1.0e9f;
	SetActivo(bPorPosicion ? false : bActivoAlInicio);
	SetActorTickEnabled(bPorPosicion);
}

void AQuibarBloqueo::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const APawn* Peon = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Peon && Peon->GetActorLocation().X > CerrarCuandoXMayorA)
	{
		SetActivo(true);
		SetActorTickEnabled(false);
	}
}

void AQuibarBloqueo::SetActivo(bool bActivo)
{
	Caja->SetCollisionProfileName(bActivo ? TEXT("BlockAll") : TEXT("NoCollision"));
}
