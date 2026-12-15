#include "QuibarSombraSimple.h"

#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectIterator.h"

AQuibarSombraSimple::AQuibarSombraSimple()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	Plano = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plano"));
	RootComponent = Plano;
	Plano->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plano->SetCastShadow(false);
	Plano->SetGenerateOverlapEvents(false);
	Plano->SetMobility(EComponentMobility::Movable);
	Plano->SetHiddenInGame(true);
	Plano->SetTranslucentSortPriority(1);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaPlano(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (MallaPlano.Succeeded())
	{
		Plano->SetStaticMesh(MallaPlano.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatSombra(TEXT("/Game/Quibar/Materiales/M_SombraSimple.M_SombraSimple"));
	if (MatSombra.Succeeded())
	{
		Plano->SetMaterial(0, MatSombra.Object);
	}
}

void AQuibarSombraSimple::BeginPlay()
{
	Super::BeginPlay();
	Material = Plano->CreateDynamicMaterialInstance(0);
}

bool AQuibarSombraSimple::DebeMostrarse()
{
	static IConsoleVariable* CVarSombras = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ShadowQuality"));
	if (CVarSombras && CVarSombras->GetInt() > 0)
	{
		return false;
	}
	return bNivelConSombras;
}

void AQuibarSombraSimple::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();

	// Cada 2 s se revisa si el nivel tiene un sol que proyecte sombras (barato y cubre luces que aparecen tarde).
	TiempoRevision -= DeltaSeconds;
	if (TiempoRevision <= 0.f)
	{
		TiempoRevision = 2.f;
		bNivelConSombras = false;
		for (TObjectIterator<UDirectionalLightComponent> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsVisible() && It->CastShadows)
			{
				bNivelConSombras = true;
				break;
			}
		}
	}

	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const ACharacter* Personaje = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!Personaje || !DebeMostrarse())
	{
		Plano->SetHiddenInGame(true);
		return;
	}

	const UCapsuleComponent* Capsula = Personaje->GetCapsuleComponent();
	const float MediaAltura = Capsula ? Capsula->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Inicio = Personaje->GetActorLocation();
	const FVector Fin = Inicio - FVector(0.f, 0.f, DistanciaBusqueda);

	FCollisionQueryParams Consulta(SCENE_QUERY_STAT(QuibarSombraSimple), true, Personaje); // geometría real (complex)
	Consulta.AddIgnoredActor(this);
	FHitResult Golpe;
	if (!World->LineTraceSingleByChannel(Golpe, Inicio, Fin, ECC_Visibility, Consulta))
	{
		Plano->SetHiddenInGame(true);
		return;
	}

	const float Altura = FMath::Max(0.f, Golpe.Distance - MediaAltura);
	const float T = FMath::Clamp(Altura / AlturaMax, 0.f, 1.f);
	const float Escala = (Diametro / 100.f) * FMath::Lerp(1.f, 0.6f, T);

	SetActorLocationAndRotation(Golpe.ImpactPoint + Golpe.ImpactNormal * 4.f,
		FRotationMatrix::MakeFromZ(Golpe.ImpactNormal).Rotator());
	SetActorScale3D(FVector(Escala, Escala, 1.f));
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("Opacidad"), OpacidadMax * FMath::Lerp(1.f, 0.35f, T));
	}
	Plano->SetHiddenInGame(false);
}
