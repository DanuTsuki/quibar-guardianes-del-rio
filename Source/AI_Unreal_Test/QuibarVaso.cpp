#include "QuibarVaso.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "QuibarGIAcceso.h"
#include "UObject/ConstructorHelpers.h"

AQuibarVaso::AQuibarVaso()
{
	PrimaryActorTick.bCanEverTick = true;

	Zona = CreateDefaultSubobject<USphereComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetSphereRadius(RadioRecoger);
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Zona);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetCastShadow(false);
	// El tarro contaminante mide ~160 cm de alto (escala 1 = ~160 cm, a la medida de los peces) y su origen está en la base: se centra en la zona y se agranda para que se vea desde la cámara.
	Malla->SetRelativeLocation(FVector(0.f, 0.f, -80.f * 1.0f));
	Malla->SetRelativeScale3D(FVector(1.0f));

	Halo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Halo"));
	Halo->SetupAttachment(Zona);
	Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Halo->SetCastShadow(false);
	// Destello en forma de estrella ("hay botín"): un plano con la textura de estrella, siempre de cara a la cámara lateral (+Y)
	// y sin heredar la rotación del vaso (que puede estar inclinado o tirado).
	Halo->SetUsingAbsoluteRotation(true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plano(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plano.Succeeded())
	{
		Halo->SetStaticMesh(Plano.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatH(TEXT("/Game/Quibar/Recolectable/M_Vaso_Destello.M_Vaso_Destello"));
	if (MatH.Succeeded())
	{
		Halo->SetMaterial(0, MatH.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaVaso(TEXT("/Game/Quibar/Recolectable/SM_TarroContaminante.SM_TarroContaminante"));
	if (MallaVaso.Succeeded())
	{
		Malla->SetStaticMesh(MallaVaso.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Quibar/Recolectable/Mat_Tarro_Contaminante_Rio.Mat_Tarro_Contaminante_Rio"));
	if (Mat.Succeeded())
	{
		Malla->SetMaterial(0, Mat.Object);
	}
}

void AQuibarVaso::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Zona->SetSphereRadius(RadioRecoger);
	Halo->SetRelativeScale3D(FVector(DiametroHalo / 100.f));	// el plano base mide 100 cm
	Halo->SetWorldRotation(FQuat(FRotator(0.f, 0.f, 90.f)));
}

void AQuibarVaso::BeginPlay()
{
	Super::BeginPlay();
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarVaso::AlSolapar);
	EscalaBase = Malla->GetRelativeScale3D();
	// Cada vaso flota con su propio desfase, para que no suban y bajen todos a la vez.
	Fase = FMath::FRandRange(0.f, TWO_PI);
	MatVaso = Malla->CreateAndSetMaterialInstanceDynamic(0);
	MatHalo = Halo->CreateAndSetMaterialInstanceDynamic(0);
}

void AQuibarVaso::AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
	int32 Indice, bool bBarrido, const FHitResult& Hit)
{
	const APawn* Peon = Cast<APawn>(Otro);
	if (!bRecogido && Peon && Peon->IsPlayerControlled())
	{
		Recoger();
	}
}

void AQuibarVaso::Recoger()
{
	bRecogido = true;
	TRecogido = 0.f;
	Zona->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UObject* GI = UGameplayStatics::GetGameInstance(this);
	QuibarGI::EscribirInt(GI, TEXT("Basura"), QuibarGI::LeerInt(GI, TEXT("Basura")) + Valor);
}

void AQuibarVaso::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Reloj += DeltaTime;
	if (bRecogido)
	{
		// Salto de escala hacia arriba y se encoge hasta desaparecer.
		TRecogido += DeltaTime;
		const float A = FMath::Clamp(TRecogido / 0.3f, 0.f, 1.f);
		Malla->SetRelativeScale3D(EscalaBase * (1.f + 0.6f * FMath::Sin(A * PI * 0.5f)) * (1.f - A));
		Malla->AddRelativeRotation(FRotator(0.f, VelocidadGiro * 6.f * DeltaTime, 0.f));
		Halo->SetRelativeScale3D(FVector(DiametroHalo / 100.f * (1.f + 1.2f * A)));
		if (MatHalo)
		{
			MatHalo->SetScalarParameterValue(TEXT("Intensidad"), IntensidadHalo * 2.f * (1.f - A));
		}
		if (A >= 1.f)
		{
			Destroy();
		}
		return;
	}
	// Destello de botín: cada cierto tiempo la estrella parpadea (crece, brilla y se apaga) girando despacio; cada vaso con su propio ritmo.
	const float Ciclo = FMath::Frac(Reloj * 0.3f + Fase / TWO_PI);
	const float Pico = FMath::Pow(FMath::Max(0.f, FMath::Sin(Ciclo * PI)), 4.f);
	if (MatVaso)
	{
		MatVaso->SetScalarParameterValue(TEXT("Brillo"), BrilloVaso * (0.8f + 0.5f * Pico));
	}
	if (MatHalo)
	{
		MatHalo->SetScalarParameterValue(TEXT("Intensidad"), IntensidadHalo * (0.1f + 1.3f * Pico));
	}
	Halo->SetRelativeScale3D(FVector(DiametroHalo / 100.f * (0.45f + 0.55f * Pico)));
	Halo->SetWorldLocation(GetActorLocation() + FVector(0.f, 35.f, 0.f));	// un poco hacia la cámara para que el vaso no la tape
	Halo->SetWorldRotation(FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Reloj * 35.f + Fase * 20.f)) * FQuat(FRotator(0.f, 0.f, 90.f)));
}
