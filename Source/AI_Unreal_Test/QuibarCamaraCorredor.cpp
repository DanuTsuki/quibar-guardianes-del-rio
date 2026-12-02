#include "QuibarCamaraCorredor.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

AQuibarCamaraCorredor::AQuibarCamaraCorredor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;	// después de mover al peón
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
	SetActorHiddenInGame(true);
}

void AQuibarCamaraCorredor::ConstruirLinea()
{
	LineaCentral.Reset();
	TangentesLinea.Reset();
	if (PuntosIzquierda.Num() < 2 || PuntosIzquierda.Num() != PuntosDerecha.Num())
	{
		return;
	}
	for (int32 i = 0; i < PuntosIzquierda.Num(); ++i)
	{
		LineaCentral.Add((PuntosIzquierda[i] + PuntosDerecha[i]) * 0.5f);
	}
	const int32 N = LineaCentral.Num();
	for (int32 i = 0; i < N; ++i)
	{
		const FVector A = LineaCentral[FMath::Max(i - 1, 0)];
		const FVector B = LineaCentral[FMath::Min(i + 1, N - 1)];
		TangentesLinea.Add(FVector(B.X - A.X, B.Y - A.Y, 0.f).GetSafeNormal());
	}
}

bool AQuibarCamaraCorredor::ConsultarRuta(const FVector& P, FVector& OutCentro, FVector& OutTangente) const
{
	const int32 N = LineaCentral.Num();
	if (N < 2)
	{
		return false;
	}
	float MejorD2 = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < N; ++i)
	{
		const FVector2D A(LineaCentral[i]), B(LineaCentral[i + 1]), Q(P.X, P.Y);
		const FVector2D AB = B - A;
		const float L2 = AB.SizeSquared();
		const float t = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(Q - A, AB) / L2, 0.f, 1.f) : 0.f;
		const float D2 = FVector2D::DistSquared(A + AB * t, Q);
		if (D2 < MejorD2)
		{
			MejorD2 = D2;
			OutCentro = FMath::Lerp(LineaCentral[i], LineaCentral[i + 1], t);
			OutTangente = FMath::Lerp(TangentesLinea[i], TangentesLinea[i + 1], t).GetSafeNormal();
		}
	}
	return true;
}

void AQuibarCamaraCorredor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bActiva)
	{
		return;
	}
	if (LineaCentral.Num() == 0)
	{
		ConstruirLinea();
		if (LineaCentral.Num() == 0)
		{
			return;
		}
	}
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Peon = PC ? PC->GetPawn() : nullptr;
	USpringArmComponent* Brazo = Peon ? Peon->FindComponentByClass<USpringArmComponent>() : nullptr;
	if (!Brazo)
	{
		return;
	}
	if (BrazoConfigurado.Get() != Brazo)
	{
		Brazo->SetUsingAbsoluteLocation(true);
		Brazo->SetUsingAbsoluteRotation(true);
		Brazo->bUsePawnControlRotation = false;
		Brazo->bInheritPitch = false;
		Brazo->bInheritYaw = false;
		Brazo->bInheritRoll = false;
		Brazo->bDoCollisionTest = false;
		if (DistanciaCamara > 0.f)
		{
			Brazo->TargetArmLength = DistanciaCamara;
		}
		BrazoConfigurado = Brazo;
		bCamaraInicializada = false;
	}

	const FVector P = Peon->GetActorLocation();
	FVector Centro = P, Tangente(0.f, -1.f, 0.f);
	const bool bRuta = ConsultarRuta(P, Centro, Tangente);
	const float YawObjetivo = bRuta ? FMath::RadiansToDegrees(FMath::Atan2(Tangente.Y, Tangente.X)) : -90.f;
	FVector PivoteObjetivo = P;
	if (bRuta)
	{
		Centro.Z = P.Z;
		PivoteObjetivo = FMath::Lerp(P, Centro, CentradoCamara) + Tangente * AdelantoCamara;
		PivoteObjetivo.Z = P.Z;
	}

	if (!bCamaraInicializada || DeltaTime <= 0.f || FVector::DistSquared(PivoteCamara, PivoteObjetivo) > FMath::Square(1500.f))
	{
		YawCamara = YawObjetivo;
		PivoteCamara = PivoteObjetivo;
		bCamaraInicializada = true;
	}
	else
	{
		const float Delta = FMath::FindDeltaAngleDegrees(YawCamara, YawObjetivo);
		YawCamara = FRotator::NormalizeAxis(YawCamara + Delta * (1.f - FMath::Exp(-SuavizadoGiroCamara * DeltaTime)));
		PivoteCamara = FMath::VInterpTo(PivoteCamara, PivoteObjetivo, DeltaTime, 10.f);
	}
	Brazo->SetWorldLocation(PivoteCamara);
	Brazo->SetWorldRotation(FRotator(PitchCamara, YawCamara, 0.f));
	// "adelante" del mando/teclado sigue el camino
	PC->SetControlRotation(FRotator(PitchCamara, YawCamara, 0.f));
}
