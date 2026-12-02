#include "QuibarLucesPeligro.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AQuibarLucesPeligro::AQuibarLucesPeligro()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Quibar/Materiales/M_BalizaPeligro.M_BalizaPeligro"));
	if (Mat.Succeeded())
	{
		MaterialResplandor = Mat.Object;
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plano(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plano.Succeeded())
	{
		MallaPlano = Plano.Object;
	}
}

void AQuibarLucesPeligro::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	CrearLuces();
}

void AQuibarLucesPeligro::BeginPlay()
{
	Super::BeginPlay();
	// Las piezas son transitorias: el actor que llega a PIE o al juego cargado puede venir sin ellas.
	if (Luces.IsEmpty() || !Luces[0])
	{
		CrearLuces();
	}
}

void AQuibarLucesPeligro::CrearLuces()
{
	for (UPointLightComponent* L : Luces)
	{
		if (L)
		{
			L->DestroyComponent();
		}
	}
	Luces.Reset();
	for (UStaticMeshComponent* R : Resplandores)
	{
		if (R)
		{
			R->DestroyComponent();
		}
	}
	Resplandores.Reset();
	MidResplandores.Reset();

	for (int32 i = 0; i < Cantidad; ++i)
	{
		const float A = Cantidad > 1 ? static_cast<float>(i) / (Cantidad - 1) : 0.5f;
		const FVector Pos((A - 0.5f) * Largo, DesplazamientoY, 0.f);

		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable); // cambia de intensidad cada fotograma; las estacionarias sin luz horneada no valen
		L->SetupAttachment(GetRootComponent());
		L->SetRelativeLocation(Pos);
		L->SetCastShadows(false);
		L->SetAttenuationRadius(Radio);
		L->SetLightColor(Color);
		L->SetIntensity(Intensidad);
		L->RegisterComponent();
		Luces.Add(L);

		if (bResplandor && MallaPlano && MaterialResplandor)
		{
			UStaticMeshComponent* R = NewObject<UStaticMeshComponent>(this);
			R->SetStaticMesh(MallaPlano);
			R->SetMobility(EComponentMobility::Movable);
			R->SetupAttachment(GetRootComponent());
			R->SetRelativeLocation(Pos);
			R->SetRelativeRotation(FRotator(0.f, 0.f, 90.f)); // el plano base está tumbado en XY: de pie queda en XZ, de cara a la cámara lateral
			R->SetRelativeScale3D(FVector(TamanoResplandor / 100.f));
			R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			R->SetCastShadow(false);
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(MaterialResplandor, this);
			Mid->SetVectorParameterValue(TEXT("Color"), Color);
			Mid->SetScalarParameterValue(TEXT("Brillo"), BrilloResplandor);
			R->SetMaterial(0, Mid);
			R->RegisterComponent();
			Resplandores.Add(R);
			MidResplandores.Add(Mid);
		}
	}
}

void AQuibarLucesPeligro::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	if (!Mundo)
	{
		return;
	}
	const float T = Mundo->GetTimeSeconds() / FMath::Max(PeriodoParpadeo, 0.2f);
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		if (!Luces[i])
		{
			continue;
		}
		// Encendido franco y apagado casi total, como una baliza; las vecinas van desfasadas.
		const float Onda = FMath::Sin((T - i * DesfaseCadena - FaseInicial) * TWO_PI);
		const float Brillo = FMath::Clamp(Onda * 1.8f + 0.25f, 0.f, 1.f);
		Luces[i]->SetIntensity(Intensidad * (0.04f + 0.96f * Brillo));
		if (MidResplandores.IsValidIndex(i) && MidResplandores[i])
		{
			MidResplandores[i]->SetScalarParameterValue(TEXT("Brillo"), BrilloResplandor * Brillo);
		}
	}
}
