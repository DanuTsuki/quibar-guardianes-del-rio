#include "QuibarLimitesRio.h"

#include "Components/BoxComponent.h"

AQuibarLimitesRio::AQuibarLimitesRio()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	auto Crear = [this, Raiz](const TCHAR* Nombre) -> UBoxComponent*
	{
		UBoxComponent* C = CreateDefaultSubobject<UBoxComponent>(Nombre);
		C->SetupAttachment(Raiz);
		C->SetCollisionProfileName(TEXT("BlockAll"));
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
		C->SetHiddenInGame(true);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	Techo = Crear(TEXT("Techo"));
	TechoSala = Crear(TEXT("TechoSala"));
	TechoDer = Crear(TEXT("TechoDer"));
	Suelo = Crear(TEXT("Suelo"));
	ParedInicio = Crear(TEXT("ParedInicio"));
	ParedFinal = Crear(TEXT("ParedFinal"));
	PlanoFrente = Crear(TEXT("PlanoFrente"));
	PlanoFondo = Crear(TEXT("PlanoFondo"));
}

void AQuibarLimitesRio::Colocar(UBoxComponent* Caja, const FVector& Centro, const FVector& SemiMedidas) const
{
	Caja->SetWorldLocation(Centro);
	Caja->SetWorldRotation(FRotator::ZeroRotator);
	Caja->SetWorldScale3D(FVector::OneVector);
	Caja->SetBoxExtent(SemiMedidas);
}

void AQuibarLimitesRio::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	constexpr float Grosor = 100.f;           // semigrosor de cada plano
	const float CentroX = 0.5f * (XMin + XMax);
	const float SemiX = 0.5f * (XMax - XMin) + 2.f * Grosor;
	const float AltoMin = ZSuelo - Grosor;
	const float AltoMax = ZTecho + Grosor;
	const float CentroZ = 0.5f * (AltoMin + AltoMax);
	const float SemiZ = 0.5f * (AltoMax - AltoMin) + Grosor;

	if (SalaXMax > SalaXMin)
	{
		// Techo en tres tramos: río normal a los lados y más alto sobre la sala a pie.
		const float IzqSemi = 0.5f * (SalaXMin - XMin) + Grosor;
		Colocar(Techo, FVector(0.5f * (XMin + SalaXMin) - Grosor * 0.f, 0.f, ZTecho + Grosor), FVector(IzqSemi, SemiAncho, Grosor));
		Colocar(TechoSala, FVector(0.5f * (SalaXMin + SalaXMax), 0.f, ZTechoSala + Grosor), FVector(0.5f * (SalaXMax - SalaXMin), SemiAncho, Grosor));
		const float DerSemi = 0.5f * (XMax - SalaXMax) + Grosor;
		Colocar(TechoDer, FVector(0.5f * (SalaXMax + XMax), 0.f, ZTecho + Grosor), FVector(DerSemi, SemiAncho, Grosor));
		TechoSala->SetCollisionProfileName(TEXT("BlockAll"));
		TechoDer->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		Colocar(Techo, FVector(CentroX, 0.f, ZTecho + Grosor), FVector(SemiX, SemiAncho, Grosor));
		TechoSala->SetCollisionProfileName(TEXT("NoCollision"));
		TechoDer->SetCollisionProfileName(TEXT("NoCollision"));
	}
	Colocar(Suelo, FVector(CentroX, 0.f, ZSuelo - Grosor), FVector(SemiX, SemiAncho, Grosor));
	Colocar(ParedInicio, FVector(XMin - Grosor, 0.f, CentroZ), FVector(Grosor, SemiAncho, SemiZ));
	Colocar(ParedFinal, FVector(XMax + Grosor, 0.f, CentroZ), FVector(Grosor, SemiAncho, SemiZ));
	Colocar(PlanoFrente, FVector(CentroX, -SemiAncho - Grosor, CentroZ), FVector(SemiX, Grosor, SemiZ));
	Colocar(PlanoFondo, FVector(CentroX, SemiAncho + Grosor, CentroZ), FVector(SemiX, Grosor, SemiZ));
}
