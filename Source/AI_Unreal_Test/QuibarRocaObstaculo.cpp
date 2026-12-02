#include "QuibarRocaObstaculo.h"

#include "Components/StaticMeshComponent.h"
#include "QuibarPersonajeLibre.h"

AQuibarRocaObstaculo::AQuibarRocaObstaculo()
{
	ConfigurarColision();
}

void AQuibarRocaObstaculo::ConfigurarColision()
{
	if (UStaticMeshComponent* M = GetStaticMeshComponent())
	{
		// Solo consulta y solo contra peones: se atraviesa (como en el nivel 1) y los rastreos de suelo la ignoran.
		M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		M->SetCollisionResponseToAllChannels(ECR_Ignore);
		M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		M->SetGenerateOverlapEvents(true);
	}
}

void AQuibarRocaObstaculo::BeginPlay()
{
	Super::BeginPlay();
	ConfigurarColision(); // por si la instancia guardó otro perfil
	GetStaticMeshComponent()->OnComponentBeginOverlap.AddUniqueDynamic(this, &AQuibarRocaObstaculo::AlSolapar);
}

void AQuibarRocaObstaculo::AlSolapar(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (AQuibarPersonajeLibre* Pj = Cast<AQuibarPersonajeLibre>(Otro))
	{
		Pj->Tropezar();
	}
}
