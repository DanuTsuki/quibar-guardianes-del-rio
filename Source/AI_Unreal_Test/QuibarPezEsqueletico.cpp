#include "QuibarPezEsqueletico.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarNadador.h"

AQuibarPezEsqueletico::AQuibarPezEsqueletico()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	Malla = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(Raiz);
	Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malla->SetGenerateOverlapEvents(false);
	Malla->SetCastShadow(false);
	Malla->SetAnimationMode(EAnimationMode::AnimationSingleNode);
}

void AQuibarPezEsqueletico::AplicarMalla()
{
	if (!Malla)
	{
		return;
	}
	Malla->SetRelativeRotation(FRotator(0.f, YawMalla, 0.f));
	if (MallaEsqueletica && Malla->GetSkeletalMeshAsset() != MallaEsqueletica)
	{
		Malla->SetSkeletalMesh(MallaEsqueletica);
	}
#if WITH_EDITOR
	// La animacion importada trae traslaciones de hueso que estiran el cuerpo: el esqueleto manda y la animacion solo gira.
	if (MallaEsqueletica)
	{
		if (USkeleton* Esq = MallaEsqueletica->GetSkeleton())
		{
			const int32 N = Esq->GetReferenceSkeleton().GetNum();
			for (int32 i = 1; i < N; ++i)
			{
				if (Esq->GetBoneTranslationRetargetingMode(i) != EBoneTranslationRetargetingMode::Skeleton)
				{
					Esq->Modify();
					Esq->SetBoneTranslationRetargetingMode(i, EBoneTranslationRetargetingMode::Skeleton, false);
					Esq->MarkPackageDirty();
				}
			}
		}
	}
#endif
	if (Animacion)
	{
		Malla->PlayAnimation(Animacion, true);
		// Aleteo acorde a lo que avanza: si nada despacio, la animacion tambien va despacio.
		const float Ritmo = VelocidadNado > 0.f ? FMath::Clamp(VelocidadNado / 250.f, 0.3f, 1.5f) : 1.f;
		Malla->SetPlayRate(VelocidadAnimacion * Ritmo);
	}
}

void AQuibarPezEsqueletico::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	AplicarMalla();
}

void AQuibarPezEsqueletico::BeginPlay()
{
	Super::BeginPlay();
	AplicarMalla();
	Inicio = GetActorLocation();
	if (bFaseAleatoria && Animacion && Malla)
	{
		Malla->SetPosition(FMath::FRand() * Animacion->GetPlayLength(), false);
	}
	FVector Centro, Extension;
	GetActorBounds(false, Centro, Extension);
	ZNombre = (Centro.Z + Extension.Z - GetActorLocation().Z) + AlturaNombre;
}

bool AQuibarPezEsqueletico::ObtenerCartel(FText& Texto, FColor& Color, FVector& Pos, float& Distancia) const
{
	if (NombreVisible.IsEmpty())
	{
		return false;
	}
	Texto = NombreVisible;
	Color = bEnemigo ? FColor(255, 60, 50) : FColor(255, 244, 200);
	// Centrado sobre el cuerpo (el pivote del actor no esta en el centro del pez).
	FVector Centro, Extension;
	GetActorBounds(false, Centro, Extension);
	Pos = FVector(Centro.X, GetActorLocation().Y, GetActorLocation().Z + ZNombre);
	const APawn* Nadador = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector D = Nadador ? Nadador->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	Distancia = FMath::Sqrt(D.X * D.X + D.Z * D.Z);
	return DistanciaNombre <= 0.f || Distancia <= DistanciaNombre;
}

void AQuibarPezEsqueletico::Bailar()
{
	if (bBailando)
	{
		return;
	}
	bBailando = true;
	TBaile = 0.f;
	PosBaile = GetActorLocation();
	EscalaBaile = GetActorScale3D();
	YawBaile = GetActorRotation().Yaw;
	if (Malla)
	{
		Malla->SetPlayRate(VelocidadAnimacion * 3.f);
	}
}

void AQuibarPezEsqueletico::AplicarBaile(float Dt)
{
	TBaile += Dt * VelocidadBaile;
	const float T = TBaile;
	// Cada pez con su propio ritmo y sentido de giro, asi no bailan sincronizados.
	const uint32 Hash = GetTypeHash(GetFName());
	const float Fase = (Hash & 0xFF) / 255.f * TWO_PI;
	const float Sentido = (Hash & 0x100) ? 1.f : -1.f;

	const float Brinco = AlturaBaile * FMath::Abs(FMath::Sin(T * 5.f + Fase));
	const FVector Pos = PosBaile + FVector(70.f * FMath::Sin(T * 3.f + Fase), 0.f, Brinco);
	const FRotator Rot(
		35.f * FMath::Sin(T * 4.f + Fase * 2.f),
		YawBaile + 45.f * FMath::Sin(T * 6.f + Fase),
		Sentido * T * 540.f);
	SetActorLocationAndRotation(Pos, Rot);
	SetActorScale3D(EscalaBaile * (1.f + 0.12f * FMath::Sin(T * 9.f + Fase)));
}

void AQuibarPezEsqueletico::ComprobarPica()
{
	AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Nadador)
	{
		return;
	}
	// Se compara en el plano de la pantalla (X/Z): la caja del cuerpo contra el centro del nadador.
	FVector Centro, Extension;
	GetActorBounds(false, Centro, Extension);
	const FVector P = Nadador->GetActorLocation();
	const float Radio = MargenPica + 45.f;
	const float Dx = FMath::Max(FMath::Abs(P.X - Centro.X) - Extension.X, 0.f);
	const float Dz = FMath::Max(FMath::Abs(P.Z - Centro.Z) - Extension.Z, 0.f);
	if (Dx * Dx + Dz * Dz <= Radio * Radio)
	{
		Nadador->Picar(Centro);
	}
}

void AQuibarPezEsqueletico::SeguirSuelo(float Dt)
{
	if (!bPiesMedidos)
	{
		// Base de la malla en reposo (limites locales del asset, Z hacia arriba) por la escala del actor.
		if (!MallaEsqueletica)
		{
			return;
		}
		const FBoxSphereBounds B = MallaEsqueletica->GetBounds();
		DistanciaPies = -(B.Origin.Z - B.BoxExtent.Z) * GetActorScale3D().Z;
		bPiesMedidos = true;
	}
	const FVector Pos = GetActorLocation();
	TimerSuelo -= Dt;
	if (TimerSuelo <= 0.f || !bTieneSuelo)
	{
		TimerSuelo = 0.05f;
		TArray<FHitResult> Golpes;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(QuibarSueloPez), false, this);
		GetWorld()->LineTraceMultiByChannel(Golpes, Pos + FVector(0.f, 0.f, 400.f), Pos - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Params);
		for (const FHitResult& Golpe : Golpes)
		{
			if (!ActoresSuelo.IsEmpty() && !ActoresSuelo.Contains(Golpe.GetActor()))
			{
				continue;
			}
			ZObjetivoSuelo = Golpe.ImpactPoint.Z + DistanciaPies + AlturaSobreSuelo;
			bTieneSuelo = true;
			break;
		}
	}
	if (bTieneSuelo)
	{
		SetActorLocation(FVector(Pos.X, Pos.Y, FMath::FInterpTo(Pos.Z, ZObjetivoSuelo, Dt, 8.f)));
	}
}

void AQuibarPezEsqueletico::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	const bool bJuego = Mundo && Mundo->IsGameWorld();
	if (!bJuego)
	{
		return;
	}
	if (bPicaAlTocar)
	{
		ComprobarPica();
	}
	if (bBailando)
	{
		AplicarBaile(DeltaTime);
		return;
	}

	if (VelocidadNado > 0.f && Recorrido > 0.f)
	{
		if (bGirando)
		{
			const float Paso = FMath::Min(VelocidadGiro * DeltaTime, 180.f - GiroHecho);
			AddActorWorldRotation(FRotator(0.f, Paso, 0.f));
			GiroHecho += Paso;
			if (GiroHecho >= 180.f - KINDA_SMALL_NUMBER)
			{
				bGirando = false;
				GiroHecho = 0.f;
				Avance = 0.f;
			}
		}
		else
		{
			// Avanza en horizontal aunque el cuerpo este inclinado (sube/baja).
			const float Paso = VelocidadNado * DeltaTime;
			AddActorWorldOffset(FRotator(0.f, GetActorRotation().Yaw, 0.f).Vector() * Paso);
			Avance += Paso;
			if (Avance >= Recorrido)
			{
				bGirando = true;
				GiroHecho = 0.f;
			}
		}
	}

	if (AmplitudVertical > 0.f)
	{
		// Reloj del mundo: no se desincroniza y se inclina hacia donde va.
		const float W = TWO_PI / FMath::Max(PeriodoVertical, 1.f);
		const float Angulo = Mundo->GetTimeSeconds() * W + FaseVertical * TWO_PI;
		FVector Pos = GetActorLocation();
		Pos.Z = Inicio.Z + AmplitudVertical * FMath::Sin(Angulo);
		SetActorLocation(Pos);
		const float Vz = AmplitudVertical * W * FMath::Cos(Angulo);
		const float Inclinacion = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Vz, FMath::Max(VelocidadNado, 150.f))), -70.f, 70.f);
		const FRotator Actual = GetActorRotation();
		SetActorRotation(FRotator(Inclinacion, Actual.Yaw, Actual.Roll));
	}

	if (bCaminarSuelo)
	{
		SeguirSuelo(DeltaTime);
	}
}
