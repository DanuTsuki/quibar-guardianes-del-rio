#include "QuibarZonaTierra.h"

#include "QuibarNadador.h"
#include "Components/BoxComponent.h"

AQuibarZonaTierra::AQuibarZonaTierra()
{
	PrimaryActorTick.bCanEverTick = false;
	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);
	Zona->SetHiddenInGame(true);
	Zona->ShapeColor = FColor(80, 220, 120);
	Zona->SetBoxExtent(Extension);
}

void AQuibarZonaTierra::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Zona->SetBoxExtent(Extension);
	Zona->OnComponentBeginOverlap.RemoveDynamic(this, &AQuibarZonaTierra::AlEntrar);
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarZonaTierra::AlEntrar);
	Zona->OnComponentEndOverlap.RemoveDynamic(this, &AQuibarZonaTierra::AlSalir);
	Zona->OnComponentEndOverlap.AddDynamic(this, &AQuibarZonaTierra::AlSalir);
}

void AQuibarZonaTierra::AlEntrar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Resultado)
{
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(Otro))
	{
		if (!Nadador->EstaEnTierra())
		{
			Nadador->FijarPuntoReaparicion(Nadador->GetActorLocation());
			Nadador->SetModoTierra(true);
		}
	}
}

void AQuibarZonaTierra::AlSalir(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice)
{
	// Cambiar de modo cambia el tamaño de la cápsula y puede disparar un fin de solape falso: solo se sale si ya no la toca.
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(Otro))
	{
		if (Nadador->EstaEnTierra() && !Zona->IsOverlappingActor(Nadador))
		{
			Nadador->SetModoTierra(false);
		}
	}
}
