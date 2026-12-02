#include "QuibarParedesCorredor.h"

#include "Components/BoxComponent.h"

AQuibarParedesCorredor::AQuibarParedesCorredor()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Static);	// las cajas son estáticas: no se pueden asociar a una raíz móvil
	SetRootComponent(Raiz);
	SetActorHiddenInGame(true);
}

void AQuibarParedesCorredor::CrearTramo(const FVector& A, const FVector& B)
{
	const FVector2D D(B.X - A.X, B.Y - A.Y);
	const float Largo = D.Size();
	if (Largo < 1.f)
	{
		return;
	}
	const float ZMin = FMath::Min(A.Z, B.Z) - Profundidad;
	const float ZMax = FMath::Max(A.Z, B.Z) + Altura;
	UBoxComponent* Caja = NewObject<UBoxComponent>(this, NAME_None, RF_Transient);
	Caja->SetupAttachment(GetRootComponent());
	Caja->SetMobility(EComponentMobility::Static);
	Caja->SetBoxExtent(FVector(Largo * 0.5f + Grosor * 0.5f, Grosor * 0.5f, (ZMax - ZMin) * 0.5f));
	Caja->SetWorldLocationAndRotation(FVector((A.X + B.X) * 0.5f, (A.Y + B.Y) * 0.5f, (ZMin + ZMax) * 0.5f),
		FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0.f));
	// Solo bloquea peones: las trazas (suelo del tronco, etc.) la atraviesan.
	Caja->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Caja->SetCollisionResponseToAllChannels(ECR_Ignore);
	Caja->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Caja->SetCollisionObjectType(ECC_WorldStatic);
	Caja->SetHiddenInGame(true);
	Caja->ShapeColor = FColor(255, 60, 60);
	Caja->bDrawOnlyIfSelected = true;	// en el editor solo se dibujan al seleccionar el actor (tapaban la vista)
	Caja->RegisterComponent();
	Cajas.Add(Caja);
}

void AQuibarParedesCorredor::BeginPlay()
{
	Super::BeginPlay();
	// Las cajas son transitorias: en PIE no se copian del editor, así que se vuelven a crear.
	if (Cajas.Num() == 0)
	{
		OnConstruction(GetActorTransform());
	}
}

void AQuibarParedesCorredor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UBoxComponent* C : Cajas)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	Cajas.Reset();

	for (const TArray<FVector>* Borde : { &PuntosIzquierda, &PuntosDerecha })
	{
		for (int32 i = 0; i + 1 < Borde->Num(); ++i)
		{
			CrearTramo((*Borde)[i], (*Borde)[i + 1]);
		}
	}
	if (bCerrarExtremos && PuntosIzquierda.Num() > 1 && PuntosIzquierda.Num() == PuntosDerecha.Num())
	{
		CrearTramo(PuntosIzquierda[0], PuntosDerecha[0]);
		CrearTramo(PuntosIzquierda.Last(), PuntosDerecha.Last());
	}
}
