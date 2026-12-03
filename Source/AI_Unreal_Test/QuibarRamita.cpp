#include "QuibarRamita.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "QuibarGIAcceso.h"
#include "UObject/ConstructorHelpers.h"

AQuibarRamita::AQuibarRamita()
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
	// El origen de la malla está en la base de la rama (z 2…23 cm, centro en x≈5, y≈4): se centra en la zona.
	Malla->SetRelativeLocation(FVector(-5.f, -4.f, -13.f));

	Halo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Halo"));
	Halo->SetupAttachment(Zona);
	Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Halo->SetCastShadow(false);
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaRamita(TEXT("/Game/Quibar/Meshes/SM_Ramita.SM_Ramita"));
	if (MallaRamita.Succeeded())
	{
		Malla->SetStaticMesh(MallaRamita.Object);
	}
}

void AQuibarRamita::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Zona->SetSphereRadius(RadioRecoger);
	Halo->SetRelativeScale3D(FVector(DiametroHalo / 100.f));	// el plano base mide 100 cm
}

void AQuibarRamita::BeginPlay()
{
	Super::BeginPlay();
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarRamita::AlSolapar);
	EscalaBase = Malla->GetRelativeScale3D();
	PosBase = Malla->GetRelativeLocation();
	Fase = FMath::FRandRange(0.f, TWO_PI);	// cada ramita flota con su propio desfase
	MatRama = Malla->CreateAndSetMaterialInstanceDynamic(0);
	MatHalo = Halo->CreateAndSetMaterialInstanceDynamic(0);
}

void AQuibarRamita::AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
	int32 Indice, bool bBarrido, const FHitResult& Hit)
{
	const APawn* Peon = Cast<APawn>(Otro);
	if (!bRecogida && Peon && Peon->IsPlayerControlled())
	{
		Recoger();
	}
}

void AQuibarRamita::Recoger()
{
	bRecogida = true;
	TRecogida = 0.f;
	Zona->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UObject* GI = UGameplayStatics::GetGameInstance(this);
	QuibarGI::EscribirInt(GI, TEXT("Elementos"), QuibarGI::LeerInt(GI, TEXT("Elementos")) + Valor);
}

void AQuibarRamita::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Reloj += DeltaTime;
	if (bRecogida)
	{
		// Salto de escala hacia arriba y se encoge hasta desaparecer.
		TRecogida += DeltaTime;
		const float A = FMath::Clamp(TRecogida / 0.3f, 0.f, 1.f);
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
	// Optimización: fuera de cámara no se anima (cada ramita mueve 3 componentes y 2 materiales por cuadro; hay ~47).
	if (!Malla->WasRecentlyRendered(0.25f) && !Halo->WasRecentlyRendered(0.25f))
	{
		return;
	}
	Malla->AddRelativeRotation(FRotator(0.f, VelocidadGiro * DeltaTime, 0.f));

	// Destello: la estrella late (crece, brilla y se apaga) mirando a la cámara, y la rama brilla con ella.
	const float Ciclo = FMath::Frac(Reloj * 0.35f + Fase / TWO_PI);
	const float Pico = FMath::Pow(FMath::Max(0.f, FMath::Sin(Ciclo * PI)), 3.f);
	if (MatRama)
	{
		MatRama->SetScalarParameterValue(TEXT("Brillo"), BrilloRama * (0.7f + 0.8f * Pico));
	}
	if (MatHalo)
	{
		MatHalo->SetScalarParameterValue(TEXT("Intensidad"), IntensidadHalo * (0.15f + 1.2f * Pico));
	}
	Halo->SetRelativeScale3D(FVector(DiametroHalo / 100.f * (0.5f + 0.5f * Pico)));
	FVector HaciaCamara = FVector(0.f, 1.f, 0.f);
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		HaciaCamara = (Cam->GetCameraLocation() - GetActorLocation()).GetSafeNormal();
	}
	Halo->SetWorldLocation(GetActorLocation() + HaciaCamara * 40.f);	// un poco hacia la cámara para que la rama no la tape
	Halo->SetWorldRotation(FRotationMatrix::MakeFromZ(HaciaCamara).ToQuat() * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Reloj * 35.f + Fase * 20.f)));

	Malla->SetRelativeLocation(PosBase + FVector(0.f, 0.f, AmplitudFlote * FMath::Sin(Reloj * VelocidadFlote + Fase)));
}
