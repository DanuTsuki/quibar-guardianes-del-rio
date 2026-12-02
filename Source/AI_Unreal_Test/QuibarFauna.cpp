#include "QuibarFauna.h"

#include "QuibarFaunaDatos.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Qué animación del GLB usar al caminar y al comer, y a qué velocidad (cm/s del modelo a escala 1). */
	struct FConfigEspecie { const TCHAR* Nombre; int32 Caminar; int32 Comer; float Velocidad; };
	const FConfigEspecie Config[] = {
		{TEXT("Huala"), 0, 1, 40.f},
		{TEXT("Pimpollo"), 0, 1, 35.f},
		{TEXT("Tagua"), 1, 0, 40.f},
		{TEXT("GarzaGrande"), 0, 1, 30.f},
		{TEXT("GarzaCuca"), 0, 1, 30.f},
		{TEXT("PatoJergon"), 0, 1, 40.f},
		{TEXT("MartinPescador"), 1, 0, 40.f},
		{TEXT("Vaca"), 0, 1, 70.f},
		{TEXT("Oveja"), 1, 0, 60.f},
		{TEXT("Caballo"), 0, 1, 130.f},
	};

	FTransform Pose(const float* T, const float* Q)
	{
		return FTransform(FQuat(Q[0], Q[1], Q[2], Q[3]).GetNormalized(), FVector(T[0], T[1], T[2]));
	}
}

AQuibarFauna::AQuibarFauna()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

void AQuibarFauna::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Construir();
}

void AQuibarFauna::BeginPlay()
{
	Super::BeginPlay();
	// En PIE/juego el actor viene duplicado del editor y sus partes (transitorias) no: se arman de nuevo
	if (IndiceEspecie == INDEX_NONE || Partes.Num() == 0 || !Partes[0])
	{
		Construir();
	}
}

void AQuibarFauna::Construir()
{
	for (USceneComponent* P : Partes)
	{
		if (P)
		{
			P->DestroyComponent();
		}
	}
	Partes.Reset();
	if (RaizModelo)
	{
		RaizModelo->DestroyComponent();
		RaizModelo = nullptr;
	}

	IndiceEspecie = INDEX_NONE;
	for (int32 i = 0; i < QuibarFauna::NumEspecies; ++i)
	{
		if (Especie == FName(ANSI_TO_TCHAR(QuibarFauna::Especies[i].Nombre)))
		{
			IndiceEspecie = i;
			break;
		}
	}
	if (IndiceEspecie == INDEX_NONE)
	{
		return;
	}
	for (const FConfigEspecie& C : Config)
	{
		if (Especie == FName(C.Nombre))
		{
			AnimCaminar = C.Caminar;
			AnimComer = C.Comer;
			VelocidadEspecie = C.Velocidad;
		}
	}

	const QuibarFauna::FEspecie& E = QuibarFauna::Especies[IndiceEspecie];
	RaizModelo = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
	RaizModelo->SetupAttachment(GetRootComponent());
	RaizModelo->RegisterComponent();
	RaizModelo->SetRelativeScale3D(FVector(Escala));

	Partes.SetNum(E.NumHuesos);
	for (int32 i = 0; i < E.NumHuesos; ++i)
	{
		const QuibarFauna::FHueso& H = E.Huesos[i];
		USceneComponent* Comp = nullptr;
		if (H.Malla && H.Malla[0])
		{
			const FString Nom = ANSI_TO_TCHAR(H.Malla);
			UStaticMesh* Malla = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Quibar/Fauna/Mallas/%s.%s"), *Nom, *Nom));
			UStaticMeshComponent* SM = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
			SM->SetStaticMesh(Malla);
			SM->SetMobility(EComponentMobility::Movable);
			SM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			SM->SetCastShadow(false);
			Comp = SM;
		}
		else
		{
			Comp = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
		}
		USceneComponent* Padre = H.Padre >= 0 ? Partes[H.Padre].Get() : RaizModelo.Get();
		Comp->SetupAttachment(Padre);
		Comp->RegisterComponent();
		Partes[i] = Comp;
	}
	Evaluar(AnimCaminar, 0.f);

	// cartel con el nombre
	if (TextoSombra)
	{
		TextoSombra->DestroyComponent();
		TextoSombra = nullptr;
	}
	if (TextoNombre)
	{
		TextoNombre->DestroyComponent();
		TextoNombre = nullptr;
	}
	if (bMostrarNombre)
	{
		FText Nombre = NombreMostrado;
		if (Nombre.IsEmpty())
		{
			struct FNom { const TCHAR* Id; const TCHAR* Texto; };
			static const FNom Nombres[] = {
				{TEXT("Huala"), TEXT("Huala")}, {TEXT("Pimpollo"), TEXT("Pimpollo")}, {TEXT("Tagua"), TEXT("Tagua")},
				{TEXT("GarzaGrande"), TEXT("Garza grande")}, {TEXT("GarzaCuca"), TEXT("Garza cuca")},
				{TEXT("PatoJergon"), TEXT("Pato jergón")}, {TEXT("MartinPescador"), TEXT("Martín pescador")},
				{TEXT("Vaca"), TEXT("Vaca")}, {TEXT("Oveja"), TEXT("Oveja")}, {TEXT("Caballo"), TEXT("Caballo")}};
			Nombre = FText::FromName(Especie);
			for (const FNom& N : Nombres)
			{
				if (Especie == FName(N.Id))
				{
					Nombre = FText::FromString(N.Texto);
				}
			}
		}
		TextoNombre = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		TextoNombre->SetupAttachment(GetRootComponent());
		TextoNombre->RegisterComponent();
		TextoNombre->SetText(Nombre);
		TextoNombre->SetWorldSize(TamanoNombre);
		TextoNombre->SetTextRenderColor(FColor(255, 244, 214));
		TextoNombre->SetHorizontalAlignment(EHTA_Center);
		TextoNombre->SetVerticalAlignment(EVRTA_TextBottom);
		TextoNombre->SetCastShadow(false);
		// justo encima del animal (altura real de sus partes en la pose de caminar)
		float AlturaMax = 0.f;
		for (USceneComponent* P : Partes)
		{
			if (const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(P))
			{
				if (SM->GetStaticMesh())
				{
					AlturaMax = FMath::Max(AlturaMax, SM->Bounds.GetBox().Max.Z - GetActorLocation().Z);
				}
			}
		}
		TextoNombre->SetRelativeLocation(FVector(0.f, 0.f, AlturaMax + 30.f));

		// sombra oscura detrás de las letras para que se lean sobre el follaje
		TextoSombra = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		TextoSombra->SetupAttachment(TextoNombre);
		TextoSombra->RegisterComponent();
		TextoSombra->SetText(Nombre);
		TextoSombra->SetWorldSize(TamanoNombre);
		TextoSombra->SetTextRenderColor(FColor(30, 22, 12));
		TextoSombra->SetHorizontalAlignment(EHTA_Center);
		TextoSombra->SetVerticalAlignment(EVRTA_TextBottom);
		TextoSombra->SetCastShadow(false);
		TextoSombra->SetRelativeLocation(FVector(-1.5f, 0.f, -TamanoNombre * 0.07f));
		TextoSombra->SetRelativeScale3D(FVector(1.f, 1.08f, 1.08f));
	}
}

void AQuibarFauna::Evaluar(int32 IndiceAnim, float Tiempo)
{
	if (IndiceEspecie == INDEX_NONE)
	{
		return;
	}
	const QuibarFauna::FEspecie& E = QuibarFauna::Especies[IndiceEspecie];
	if (IndiceAnim < 0 || IndiceAnim >= E.NumAnimaciones)
	{
		return;
	}
	const QuibarFauna::FAnimacion& A = E.Animaciones[IndiceAnim];
	const float T = A.Duracion > KINDA_SMALL_NUMBER ? FMath::Fmod(Tiempo, A.Duracion) : 0.f;
	const float* Tiempos = QuibarFauna::TiemposGlobal();
	const float* Valores = QuibarFauna::ValoresGlobal();

	// pose por hueso: reposo + pistas
	TArray<FVector, TInlineAllocator<16>> Trans;
	TArray<FQuat, TInlineAllocator<16>> Rot;
	for (int32 i = 0; i < E.NumHuesos; ++i)
	{
		const QuibarFauna::FHueso& H = E.Huesos[i];
		Trans.Add(FVector(H.ReposoT[0], H.ReposoT[1], H.ReposoT[2]));
		Rot.Add(FQuat(H.ReposoQ[0], H.ReposoQ[1], H.ReposoQ[2], H.ReposoQ[3]));
	}
	for (int32 p = 0; p < A.NumPistas; ++p)
	{
		const QuibarFauna::FPista& P = E.Pistas[A.PrimeraPista + p];
		const float* Ts = Tiempos + P.OffsetTiempos;
		const int32 N = P.NumClaves;
		if (N <= 0)
		{
			continue;
		}
		int32 k = 0;
		while (k + 1 < N && Ts[k + 1] <= T)
		{
			++k;
		}
		const int32 k1 = FMath::Min(k + 1, N - 1);
		const float Span = Ts[k1] - Ts[k];
		const float Alfa = Span > KINDA_SMALL_NUMBER ? FMath::Clamp((T - Ts[k]) / Span, 0.f, 1.f) : 0.f;
		if (P.bRotacion)
		{
			const float* V0 = Valores + P.OffsetValores + k * 4;
			const float* V1 = Valores + P.OffsetValores + k1 * 4;
			Rot[P.Hueso] = FQuat::Slerp(FQuat(V0[0], V0[1], V0[2], V0[3]), FQuat(V1[0], V1[1], V1[2], V1[3]), Alfa).GetNormalized();
		}
		else
		{
			const float* V0 = Valores + P.OffsetValores + k * 3;
			const float* V1 = Valores + P.OffsetValores + k1 * 3;
			Trans[P.Hueso] = FMath::Lerp(FVector(V0[0], V0[1], V0[2]), FVector(V1[0], V1[1], V1[2]), Alfa);
		}
	}
	for (int32 i = 0; i < E.NumHuesos && i < Partes.Num(); ++i)
	{
		if (!Partes[i])
		{
			continue;
		}
		const QuibarFauna::FHueso& H = E.Huesos[i];
		const FTransform Mid = Pose(H.MidT, H.MidQ);
		const FTransform Anim(Rot[i], Trans[i]);
		Partes[i]->SetRelativeTransform(Anim * Mid);
	}
}

void AQuibarFauna::CambiarA(EEstado Nuevo)
{
	Estado = Nuevo;
	TiempoEstado = Nuevo == EEstado::Comer ? FMath::FRandRange(PausaSegundos.X, FMath::Max(PausaSegundos.X, PausaSegundos.Y)) : 0.f;
}

void AQuibarFauna::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (IndiceEspecie == INDEX_NONE || !GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	if (TextoNombre)
	{
		// el cartel mira siempre a la cámara y se oculta si está lejos
		if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector CamLoc = Cam->GetCameraLocation();
			const FVector Hacia = CamLoc - TextoNombre->GetComponentLocation();
			TextoNombre->SetWorldRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Hacia.Y, Hacia.X)), 0.f));
			TextoNombre->SetVisibility(Hacia.SizeSquared() < FMath::Square(DistanciaNombre));
		}
	}
	if (!bYawInicializado)
	{
		YawActual = GetActorRotation().Yaw;
		bYawInicializado = true;
		TiempoAnim = FMath::FRandRange(0.f, 3.f);	// que no vayan todos sincronizados
		// la ruta es local al actor tal como se colocó; al jugar se fija en mundo y el animal empieza en el primer punto
		const FTransform Base = GetActorTransform();
		RutaMundo.Reset();
		for (const FVector& P : Ruta)
		{
			RutaMundo.Add(Base.TransformPosition(P));
		}
		if (RutaMundo.Num() >= 2)
		{
			SetActorLocation(RutaMundo[0]);
			PuntoDestino = 1;
		}
	}

	TiempoAnim += DeltaTime;
	if (Estado == EEstado::Comer)
	{
		TiempoEstado -= DeltaTime;
		if (TiempoEstado <= 0.f)
		{
			CambiarA(EEstado::Caminar);
		}
	}
	else if (RutaMundo.Num() >= 2)
	{
		const float V = (Velocidad > 0.f ? Velocidad : VelocidadEspecie * Escala);
		const FVector Pos = GetActorLocation();
		const FVector Dest = RutaMundo[PuntoDestino];
		FVector Dir = Dest - Pos;
		Dir.Z = 0.f;
		const float Dist = Dir.Size();
		if (Dist <= V * DeltaTime + 1.f)
		{
			SetActorLocation(FVector(Dest.X, Dest.Y, Dest.Z));
			PuntoDestino = (PuntoDestino + 1) % RutaMundo.Num();
			CambiarA(EEstado::Comer);
		}
		else
		{
			Dir /= Dist;
			const FVector Nueva = Pos + Dir * V * DeltaTime;
			const float Alt = FMath::Lerp(Pos.Z, Dest.Z, FMath::Clamp(V * DeltaTime / Dist, 0.f, 1.f));
			SetActorLocation(FVector(Nueva.X, Nueva.Y, Alt));
			const float YawObjetivo = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)) + AjusteYaw;
			YawActual = FMath::FixedTurn(YawActual, YawObjetivo, 120.f * DeltaTime);
			SetActorRotation(FRotator(0.f, YawActual, 0.f));
		}
	}
	else
	{
		CambiarA(EEstado::Comer);
	}

	// no animar lo que no se ve o está lejos
	bool bAnimar = true;
	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		bAnimar = FVector::DistSquared(Cam->GetCameraLocation(), GetActorLocation()) < FMath::Square(DistanciaAnimacion);
	}
	if (bAnimar)
	{
		Evaluar(Estado == EEstado::Caminar ? AnimCaminar : AnimComer, TiempoAnim);
	}
}
