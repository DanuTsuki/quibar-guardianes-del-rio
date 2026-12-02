#include "QuibarAguaRio.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AQuibarAguaRio::AQuibarAguaRio()
{
	PrimaryActorTick.bCanEverTick = false;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plano(TEXT("/Engine/BasicShapes/Plane.Plane"));

	auto Crear = [&](const TCHAR* Nombre)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		if (Plano.Succeeded())
		{
			C->SetStaticMesh(Plano.Object);
		}
		return C;
	};
	Superficie = Crear(TEXT("Superficie"));
	CortinaIzq = Crear(TEXT("CortinaIzq"));
	CortinaDer = Crear(TEXT("CortinaDer"));

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatSup(TEXT("/Game/Nivel2_Biobio/MI_AguaSuperficie.MI_AguaSuperficie"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatCor(TEXT("/Game/Nivel2_Biobio/MI_AguaCortina.MI_AguaCortina"));
	if (MatSup.Succeeded())
	{
		MaterialSuperficie = MatSup.Object;
	}
	if (MatCor.Succeeded())
	{
		MaterialCortina = MatCor.Object;
	}
}

void AQuibarAguaRio::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Aplicar();
}

void AQuibarAguaRio::SetActivada(bool bNueva)
{
	bActivada = bNueva;
	Aplicar();
}

void AQuibarAguaRio::Aplicar()
{
	// El plano base mide 100x100 cm en XY; la cortina se levanta girándola 90° sobre X.
	Superficie->SetRelativeLocation(FVector(0.f, 0.f, ZSuperficie));
	Superficie->SetRelativeScale3D(FVector(Largo / 100.f, Ancho / 100.f, 1.f));

	const FVector EscalaCortina(Largo / 100.f, AltoCortina / 100.f, 1.f);
	const float ZCortina = ZSuperficie - AltoCortina * 0.5f;
	CortinaIzq->SetRelativeLocation(FVector(0.f, -Ancho * 0.5f, ZCortina));
	CortinaDer->SetRelativeLocation(FVector(0.f, Ancho * 0.5f, ZCortina));
	CortinaIzq->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	CortinaDer->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	CortinaIzq->SetRelativeScale3D(EscalaCortina);
	CortinaDer->SetRelativeScale3D(EscalaCortina);

	// El material trabaja en coordenadas de mundo.
	const FVector Pos = GetActorLocation();
	const FLinearColor DatosB(Pos.Z + ZSuperficie, Pos.X - Largo * 0.5f, LargoEspuma, 0.f);

	auto Preparar = [&](UMaterialInterface* Base, TObjectPtr<UMaterialInstanceDynamic>& Mid, float EsCortina, UStaticMeshComponent* A, UStaticMeshComponent* B)
	{
		if (!Base)
		{
			return;
		}
		if (!Mid || Mid->Parent != Base)
		{
			Mid = UMaterialInstanceDynamic::Create(Base, this);
		}
		Mid->SetVectorParameterValue(TEXT("ColorProfundo"), ColorProfundo);
		Mid->SetVectorParameterValue(TEXT("ColorClaro"), ColorClaro);
		Mid->SetVectorParameterValue(TEXT("DatosA"), FLinearColor(Opacidad, Velocidad, EsCortina, AltoCortina));
		Mid->SetVectorParameterValue(TEXT("DatosB"), DatosB);
		A->SetMaterial(0, Mid);
		if (B)
		{
			B->SetMaterial(0, Mid);
		}
	};
	Preparar(MaterialSuperficie, MidSuperficie, 0.f, Superficie, nullptr);
	Preparar(MaterialCortina, MidCortina, 1.f, CortinaIzq, CortinaDer);

	Superficie->SetVisibility(bActivada);
	CortinaIzq->SetVisibility(bActivada);
	CortinaDer->SetVisibility(bActivada);
}
