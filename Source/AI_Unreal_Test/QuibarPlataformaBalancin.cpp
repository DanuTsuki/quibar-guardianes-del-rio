#include "QuibarPlataformaBalancin.h"
#include "QuibarAudioSubsystem.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

AQuibarPlataformaBalancin::AQuibarPlataformaBalancin()
{
	PrimaryActorTick.bCanEverTick = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
}

void AQuibarPlataformaBalancin::BeginPlay()
{
	Super::BeginPlay();
	Reposo = GetActorRotation();
	if (const UStaticMesh* Asset = Malla->GetStaticMesh())
	{
		SemiLargo = FMath::Max(Asset->GetBounds().BoxExtent.X * GetActorScale3D().X, 1.f);
	}
}

void AQuibarPlataformaBalancin::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const ACharacter* Personaje = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const UPrimitiveComponent* Base = Personaje ? Cast<UPrimitiveComponent>(Personaje->GetMovementBaseObject()) : nullptr;

	float Objetivo = 0.f;
	float VelocidadFija = 0.f; // > 0: gira a velocidad constante (vuelco)
	if (Volcada > 0.f)
	{
		// Se mantiene inclinada y deja pasar al personaje para que caiga limpio.
		Volcada -= DeltaTime;
		Objetivo = Angulo;
	}
	else if (!bAtraviesa && Base && Base->GetOwner() == this)
	{
		// -1 = punta izquierda, 1 = punta derecha. Pitch negativo baja el lado +X.
		const float Lado = FMath::Clamp((Personaje->GetActorLocation().X - GetActorLocation().X) / SemiLargo, -1.f, 1.f);
		if (FMath::Abs(Lado) >= ZonaEsquina)
		{
			Objetivo = -FMath::Sign(Lado) * AnguloVuelco;
			// Hasta la inclinación normal responde igual de rápido; de ahí en adelante baja de a poco (da tiempo a salir).
			if (Angulo * FMath::Sign(Objetivo) >= FMath::Abs(Lado) * AnguloMaximo - 1.f)
			{
				VelocidadFija = VelocidadVuelco;
			}
			else
			{
				Objetivo = -Lado * AnguloMaximo;
			}
		}
		else
		{
			Objetivo = -Lado * AnguloMaximo;
		}
	}

	Angulo = VelocidadFija > 0.f ? FMath::FInterpConstantTo(Angulo, Objetivo, DeltaTime, VelocidadFija)
	                             : FMath::FInterpTo(Angulo, Objetivo, DeltaTime, Rapidez);

	if (!bAtraviesa && FMath::Abs(Angulo) >= AnguloVuelco - 0.5f)
	{
		bAtraviesa = true;
		Volcada = TiempoVolcada;
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::Crujido);
		}
		Malla->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	else if (bAtraviesa && Volcada <= 0.f && FMath::Abs(Angulo) < 3.f)
	{
		bAtraviesa = false;
		Malla->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}

	SetActorRotation(FRotator(Reposo.Pitch + Angulo, Reposo.Yaw, Reposo.Roll));
}
