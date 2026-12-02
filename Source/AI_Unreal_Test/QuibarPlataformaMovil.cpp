#include "QuibarPlataformaMovil.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AQuibarPlataformaMovil::AQuibarPlataformaMovil()
{
	PrimaryActorTick.bCanEverTick = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cubo.Succeeded())
	{
		Malla->SetStaticMesh(Cubo.Object);
	}
}

void AQuibarPlataformaMovil::BeginPlay()
{
	Super::BeginPlay();
	Origen = GetActorLocation();
	Reloj = Fase * Periodo;
}

void AQuibarPlataformaMovil::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Reloj += DeltaTime;
	const float T = 0.5f - 0.5f * FMath::Cos(2.f * PI * Reloj / FMath::Max(Periodo, 0.1f));
	SetActorLocation(Origen + Desplazamiento * T);
}
