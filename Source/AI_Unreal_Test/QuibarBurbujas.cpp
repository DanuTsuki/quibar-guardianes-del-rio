#include "QuibarBurbujas.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "UObject/ConstructorHelpers.h"

AQuibarBurbujas::AQuibarBurbujas()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	Instancias = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Instancias"));
	Instancias->SetupAttachment(Raiz);
	Instancias->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Instancias->SetCastShadow(false);
	Instancias->NumCustomDataFloats = 1;	// desvanecimiento por instancia

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esfera(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Esfera.Succeeded())
	{
		Instancias->SetStaticMesh(Esfera.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Game/Nivel2_Biobio/MI_Burbuja.MI_Burbuja"));
	if (Mat.Succeeded())
	{
		Material = Mat.Object;
	}
}

void AQuibarBurbujas::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Reconstruir();
}

void AQuibarBurbujas::BeginPlay()
{
	Super::BeginPlay();
	// Al jugar, el actor del nivel no vuelve a construirse y Datos (no serializado) queda vacío: las burbujas se verían quietas.
	if (Datos.Num() != Cantidad)
	{
		Reconstruir();
	}
}

void AQuibarBurbujas::SetActivadas(bool bNuevas)
{
	bActivadas = bNuevas;
	Instancias->SetVisibility(bActivadas);
}

void AQuibarBurbujas::Reconstruir()
{
	if (Material)
	{
		if (!Mid || Mid->Parent != Material)
		{
			Mid = UMaterialInstanceDynamic::Create(Material, this);
		}
		Mid->SetVectorParameterValue(TEXT("ColorBurbuja"), ColorBurbuja);
		Mid->SetScalarParameterValue(TEXT("Opacidad"), Opacidad);
		Instancias->SetMaterial(0, Mid);
	}

	Instancias->ClearInstances();
	Instancias->NumCustomDataFloats = 1;
	Instancias->SetVisibility(bActivadas);
	Datos.Reset();

	FRandomStream Azar(Semilla);
	const float MargenY = Balanceo + 10.f;
	for (int32 i = 0; i < Cantidad; ++i)
	{
		FBurbuja B;
		B.X0 = Azar.FRandRange(-Largo * 0.5f, Largo * 0.5f);
		B.Y0 = Azar.FRandRange(FMath::Min(-Ancho * 0.5f + MargenY, 0.f), FMath::Max(Ancho * 0.5f - MargenY, 0.f));
		B.Tamano = Azar.FRandRange(TamanoMin, FMath::Max(TamanoMin, TamanoMax));
		B.Velocidad = Azar.FRandRange(VelocidadMin, FMath::Max(VelocidadMin, VelocidadMax));
		B.Fase = Azar.FRand();
		B.Balanceo = Azar.FRandRange(0.25f, 1.f) * Balanceo;
		B.Desfase = Azar.FRandRange(0.f, TWO_PI);
		Datos.Add(B);
		Instancias->AddInstance(FTransform::Identity, false);
	}
	Actualizar(0.f);
}

void AQuibarBurbujas::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Sin calcular nada si están apagadas o fuera de cámara.
	if (!bActivadas || Datos.Num() == 0 || !Instancias->WasRecentlyRendered(0.5f))
	{
		return;
	}

	const float Altura = FMath::Max(ZSuperficie - ZFondo, 1.f);
	for (FBurbuja& B : Datos)
	{
		B.Fase += DeltaTime * B.Velocidad / Altura;
		B.Fase -= FMath::FloorToFloat(B.Fase);
	}
	Actualizar(GetWorld()->GetTimeSeconds());
}

void AQuibarBurbujas::Actualizar(float Tiempo)
{
	const float Altura = FMath::Max(ZSuperficie - ZFondo, 1.f);
	for (int32 i = 0; i < Datos.Num(); ++i)
	{
		const FBurbuja& B = Datos[i];
		const float Ang = Tiempo * 1.3f + B.Desfase;
		const FVector Pos(B.X0 + FMath::Sin(Ang) * B.Balanceo,
			B.Y0 + FMath::Cos(Ang * 0.7f) * B.Balanceo,
			ZFondo + B.Fase * Altura);
		Instancias->UpdateInstanceTransform(i, FTransform(FRotator::ZeroRotator, Pos, FVector(B.Tamano / 100.f)), false, false, true);

		// Nacen y rompen suavemente.
		const float Aparece = FMath::SmoothStep(0.f, 0.04f, B.Fase);
		const float Rompe = 1.f - FMath::SmoothStep(0.92f, 1.f, B.Fase);
		Instancias->SetCustomDataValue(i, 0, Aparece * Rompe, false);
	}
	Instancias->MarkRenderStateDirty();
}
