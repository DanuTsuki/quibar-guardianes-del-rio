#include "QuibarLoica.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#include "QuibarLoicaDatos.inl"

namespace
{
	constexpr float PI_F = 3.14159265f;

	FQuat Euler(float X, float Y, float Z)
	{
		// Orden XYZ de three.js: R = Rx * Ry * Rz
		return FQuat(FVector(1, 0, 0), X) * FQuat(FVector(0, 1, 0), Y) * FQuat(FVector(0, 0, 1), Z);
	}
	float Suave(float X) { const float C = FMath::Clamp(X, 0.f, 1.f); return C * C * (3.f - 2.f * C); }
	float EaseOutBack(float X) { const float C = FMath::Clamp(X, 0.f, 1.f); const float S = 2.2f; return 1.f + (S + 1.f) * FMath::Pow(C - 1.f, 3.f) + S * FMath::Pow(C - 1.f, 2.f); }

	// glTF (Y arriba, +Z al frente) -> Unreal; el mismo mapeo (x, -z, y) de los conversores de mallas
	FVector CvV(const FVector& V) { return FVector(V.X, -V.Z, V.Y); }
	FQuat CvQ(const FQuat& Q) { return FQuat(Q.X, -Q.Z, Q.Y, Q.W); }
	FVector CvS(const FVector& S) { return FVector(S.X, S.Z, S.Y); }
}

AQuibarLoica::AQuibarLoica()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
	RaizAve = CreateDefaultSubobject<USceneComponent>(TEXT("RaizAve"));
	RaizAve->SetupAttachment(Raiz);

	Piezas.SetNum(P_Num);
	constexpr int32 N = UE_ARRAY_COUNT(GLoicaPiezas);
	static_assert(N == P_Num, "La tabla de piezas no coincide con el enum");
	for (int32 i = 0; i < N; ++i)
	{
		const FLoicaPieza& D = GLoicaPiezas[i];
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(D.Nombre);
		USceneComponent* Padre = RaizAve;
		if (D.Padre)
		{
			for (int32 k = 0; k < i; ++k)
			{
				if (FCString::Strcmp(GLoicaPiezas[k].Nombre, D.Padre) == 0)
				{
					Padre = Piezas[k];
					break;
				}
			}
		}
		C->SetupAttachment(Padre);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/Final/SM_Loica_%s.SM_Loica_%s"), D.Nombre, D.Nombre);
		ConstructorHelpers::FObjectFinder<UStaticMesh> Malla(*Ruta);
		if (Malla.Succeeded())
		{
			C->SetStaticMesh(Malla.Object);
		}
		Piezas[i] = C;
		IdxPadre[i] = -1;
		if (D.Padre)
		{
			for (int32 k = 0; k < i; ++k)
			{
				if (FCString::Strcmp(GLoicaPiezas[k].Nombre, D.Padre) == 0)
				{
					IdxPadre[i] = k;
					break;
				}
			}
		}
	}
	PoseNeutra();
	Aplicar();
}

void AQuibarLoica::BeginPlay()
{
	Super::BeginPlay();
	CrearPool();
	if (bAutoReproducir)
	{
		Reproducir(EscenaInicial, true);
	}
}

void AQuibarLoica::Reproducir(EQuibarEscenaLoica NuevaEscena, bool bNuevoConVuelo)
{
	Escena = NuevaEscena;
	bConVuelo = bNuevoConVuelo;
	Tiempo = 0.f;
	bActiva = true;
	LimpiarParticulas();
	SetActorHiddenInGame(false);
}

FVector AQuibarLoica::PosicionAve() const
{
	return RaizAve ? RaizAve->GetComponentLocation() : GetActorLocation();
}

float AQuibarLoica::DuracionCiclo() const
{
	const float Vuelo = bConVuelo ? 1.35f : 0.f;	// igual que DuracionVuelo en Tick
	switch (Escena)
	{
	case EQuibarEscenaLoica::Llorar: return Vuelo + 2.8f;	// AnimLlorar repite cada 2,8 s
	case EQuibarEscenaLoica::Pulgar: return Vuelo + 2.6f;	// el pulgar sube a los 0,7-1,1 s y luego queda meneándose
	case EQuibarEscenaLoica::Bailar: return Vuelo + 4.8f;	// toprock + headspin + freeze
	default: return 1.f / 0.55f;
	}
}

void AQuibarLoica::Ocultar()
{
	bActiva = false;
	LimpiarParticulas();
	SetActorHiddenInGame(true);
}

void AQuibarLoica::PoseNeutra()
{
	for (int32 i = 0; i < P_Num; ++i)
	{
		const FLoicaPieza& D = GLoicaPiezas[i];
		Pos[i] = FVector(D.Pos[0], D.Pos[1], D.Pos[2]);
		Rot[i] = Euler(D.Rot[0], D.Rot[1], D.Rot[2]);
		Esc[i] = FVector(D.Escala);
		bVis[i] = true;
	}
	bVis[P_LagrimaI] = bVis[P_LagrimaD] = false;
	RaizPos = FVector(0.f, 0.44f, 0.f);
	RaizRot = FQuat::Identity;
}

void AQuibarLoica::Aplicar()
{
	FVector RP = RaizPos;
	RP.Y *= EscalaAve;	// el ave crece alrededor de su centro: se sube lo mismo para que los pies sigan en el suelo
	RaizAve->SetRelativeLocationAndRotation(CvV(RP) * UnidadCm, CvQ(RaizRot));
	RaizAve->SetRelativeScale3D(FVector(EscalaAve));
	for (int32 i = 0; i < P_Num; ++i)
	{
		Piezas[i]->SetRelativeLocationAndRotation(CvV(Pos[i]) * UnidadCm, CvQ(Rot[i]));
		Piezas[i]->SetRelativeScale3D(CvS(Esc[i]));
		Piezas[i]->SetVisibility(bVis[i]);
	}
}

void AQuibarLoica::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bActiva)
	{
		return;
	}
	Tiempo += DeltaTime;
	Dt = DeltaTime;
	PoseNeutra();
	if (Escena == EQuibarEscenaLoica::Volar)
	{
		AnimVuelo(FMath::Fmod(Tiempo * 0.55f, 1.f), 0.f);
	}
	else
	{
		constexpr float DuracionVuelo = 1.35f;
		if (bConVuelo && Tiempo < DuracionVuelo)
		{
			AnimVuelo(Tiempo / DuracionVuelo, AterrizajeZ);
		}
		else
		{
			const float T = bConVuelo ? Tiempo - DuracionVuelo : Tiempo;
			switch (Escena)
			{
			case EQuibarEscenaLoica::Llorar: AnimLlorar(T); break;
			case EQuibarEscenaLoica::Pulgar: AnimPulgar(T); break;
			default: AnimBailar(T); break;
			}
		}
	}
	Aplicar();
	ActualizarParticulas(DeltaTime);
}

// ---------------------------------------------------------------------------------------------------------------------
// Partículas
// ---------------------------------------------------------------------------------------------------------------------
void AQuibarLoica::CrearPool()
{
	if (PoolComps.Num() > 0)
	{
		return;
	}
	UStaticMesh* Esfera = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Quibar/Final/M_LoicaParticula.M_LoicaParticula"));
	constexpr int32 Max = 110;
	for (int32 i = 0; i < Max; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Esfera);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(GetRootComponent());
		C->RegisterComponent();
		C->SetVisibility(false);
		UMaterialInstanceDynamic* MID = nullptr;
		if (Mat)
		{
			MID = UMaterialInstanceDynamic::Create(Mat, this);
			C->SetMaterial(0, MID);
		}
		PoolComps.Add(C);
		PoolMats.Add(MID);
	}
	Particulas.SetNum(Max);
}

void AQuibarLoica::LimpiarParticulas()
{
	for (int32 i = 0; i < Particulas.Num(); ++i)
	{
		Particulas[i].Vida = 0.f;
		PoolComps[i]->SetVisibility(false);
	}
}

FVector AQuibarLoica::ANido(int32 Pieza, const FVector& Local) const
{
	FVector V = Local;
	for (int32 p = Pieza; p >= 0; p = IdxPadre[p])
	{
		V = Pos[p] + Rot[p].RotateVector(Esc[p] * V);
	}
	FVector RP = RaizPos;
	RP.Y *= EscalaAve;
	return RP + RaizRot.RotateVector(V * EscalaAve);
}

void AQuibarLoica::Emitir(bool bLagrima, const FVector& Origen, const FVector* VelOverride)
{
	int32 Libre = INDEX_NONE;
	for (int32 i = 0; i < Particulas.Num(); ++i)
	{
		if (Particulas[i].Vida <= 0.f)
		{
			Libre = i;
			break;
		}
	}
	if (Libre == INDEX_NONE)
	{
		return;
	}
	FParticula& P = Particulas[Libre];
	P.bLagrima = bLagrima;
	P.Pos = Origen;
	P.Vida = 1.3f;
	FLinearColor Col;
	if (bLagrima)
	{
		Col = FMath::FRand() < 0.5f ? FLinearColor::FromSRGBColor(FColor(0x38, 0xbd, 0xf8)) : FLinearColor::FromSRGBColor(FColor(0x7d, 0xd3, 0xfc));
		if (VelOverride)
		{
			P.Vel = *VelOverride;
		}
		else
		{
			const float Ang = FMath::FRand() * TWO_PI;
			const float Horiz = 1.2f + FMath::FRand() * 1.9f;
			P.Vel = FVector(FMath::Cos(Ang) * Horiz, 1.4f + FMath::FRand() * 1.3f, FMath::Sin(Ang) * Horiz);
		}
	}
	else
	{
		static const FColor Cols[4] = { FColor(0xfa, 0xcc, 0x15), FColor(0x4a, 0xde, 0x80), FColor(0xf4, 0x72, 0xb6), FColor(0x38, 0xbd, 0xf8) };
		Col = FLinearColor::FromSRGBColor(Cols[FMath::RandRange(0, 3)]);
		const float Ang = FMath::FRand() * TWO_PI;
		const float Rapidez = 0.9f + FMath::FRand() * 1.5f;
		P.Vel = VelOverride ? *VelOverride : FVector(FMath::Cos(Ang) * Rapidez, 1.8f + FMath::FRand() * 1.4f, FMath::Sin(Ang) * Rapidez);
	}
	if (PoolMats[Libre])
	{
		PoolMats[Libre]->SetVectorParameterValue(TEXT("Color"), Col * 1.6f);
	}
	// Radios en metros del generador: lágrima (0.036, 0.062, 0.036), chispa (0.045, 0.020, 0.065); la esfera base mide 100 cm de diámetro (50 cm/m)
	PoolComps[Libre]->SetRelativeScale3D(bLagrima ? FVector(0.036f, 0.036f, 0.062f) : FVector(0.045f, 0.065f, 0.020f));
	PoolComps[Libre]->SetVisibility(true);
}

void AQuibarLoica::ActualizarParticulas(float DeltaTime)
{
	for (int32 i = 0; i < Particulas.Num(); ++i)
	{
		FParticula& P = Particulas[i];
		if (P.Vida <= 0.f)
		{
			continue;
		}
		P.Vida -= DeltaTime;
		if (P.Vida <= 0.f)
		{
			PoolComps[i]->SetVisibility(false);
			continue;
		}
		P.Vel.Y -= 7.8f * DeltaTime;
		P.Pos += P.Vel * DeltaTime;
		if (P.Pos.Y < 0.05f)
		{
			P.Pos.Y = 0.05f;
			P.Vel.Y *= -0.45f;
			P.Vel.X *= 0.8f;
			P.Vel.Z *= 0.8f;
		}
		if (P.bLagrima)
		{
			FQuat Q = FQuat::Identity;
			const float V = P.Vel.Size();
			if (V > 0.001f)
			{
				// la gota se estira en su dirección de vuelo (en ejes de Unreal)
				Q = FQuat::FindBetweenNormals(FVector(0, 0, 1), FVector(P.Vel.X, -P.Vel.Z, P.Vel.Y) / V);
			}
			PoolComps[i]->SetRelativeLocationAndRotation(CvV(P.Pos) * UnidadCm, Q);
		}
		else
		{
			PoolComps[i]->SetRelativeLocation(CvV(P.Pos) * UnidadCm);
			PoolComps[i]->AddLocalRotation(FRotator(0.f, 400.f * DeltaTime, 300.f * DeltaTime));
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Apoyos: cabeza -> cuerpo y apuntado de alas (portado de computeWingAim del generador)
// ---------------------------------------------------------------------------------------------------------------------
FVector AQuibarLoica::CabezaACuerpo(const FVector& P) const
{
	return Pos[P_Cabeza] + Rot[P_Cabeza].RotateVector(P);
}

void AQuibarLoica::ApuntarAla(float Signo, const FVector& PuntaLocal, const FVector& HombroBase, const FVector& Objetivo, const FVector& CaraN, FVector& OutPos, FQuat& OutRot) const
{
	const FVector A = (Objetivo - HombroBase).GetSafeNormal();
	const float Alcance = PuntaLocal.Size();
	OutPos = Objetivo - A * Alcance;
	const FVector a = PuntaLocal.GetSafeNormal();
	FVector b(Signo, 0.f, 0.f);
	b = (b - a * FVector::DotProduct(b, a)).GetSafeNormal();
	const FVector c = FVector::CrossProduct(a, b);
	const FVector B = (CaraN - A * FVector::DotProduct(CaraN, A)).GetSafeNormal();
	const FVector C = FVector::CrossProduct(A, B);
	// R = MW * ML^T : R v = A (a.v) + B (b.v) + C (c.v)
	const FVector RX = A * a.X + B * b.X + C * c.X;
	const FVector RY = A * a.Y + B * b.Y + C * c.Y;
	const FVector RZ = A * a.Z + B * b.Z + C * c.Z;
	OutRot = FQuat(FMatrix(RX, RY, RZ, FVector::ZeroVector)).GetNormalized();
}

// ---------------------------------------------------------------------------------------------------------------------
// Animaciones (espacio glTF, metros)
// ---------------------------------------------------------------------------------------------------------------------
void AQuibarLoica::AnimVuelo(float T01, float ZAterrizaje)
{
	const float T = FMath::Clamp(T01, 0.f, 1.f);
	const float Ease = 1.f - FMath::Pow(1.f - T, 2.4f);
	const FVector Ini(-2.6f, 2.5f, -2.0f);
	const FVector Fin(0.f, 0.48f, ZAterrizaje);
	RaizPos = FMath::Lerp(Ini, Fin, Ease);
	RaizPos.Y += FMath::Sin(Ease * PI_F) * 0.45f;

	const float Flare = T > 0.75f ? -0.35f * ((T - 0.75f) / 0.25f) : 0.32f;
	Rot[P_Cuerpo] = Euler(Flare, 0.f, 0.f);
	RaizRot = Euler(0.f, (1.f - Ease) * 0.65f, 0.f);

	const float Aleteo = FMath::Sin(T * 34.f) * 1.05f;
	Rot[P_AlaI] = Euler(0.f, 0.f, PI_F * 0.42f + Aleteo);
	Rot[P_AlaD] = Euler(0.f, 0.f, -PI_F * 0.42f - Aleteo);

	const float Recoge = (1.f - Ease) * 0.85f;
	Rot[P_PataI] = Euler(-Recoge, 0.f, 0.f);
	Rot[P_PataD] = Euler(-Recoge, 0.f, 0.f);
}

void AQuibarLoica::AnimLlorar(float T)
{
	RaizPos = FVector(0.f, 0.44f, 0.12f);
	const float Ciclo = FMath::Fmod(T, 2.8f);
	const float W = Ciclo < 1.9f ? 0.f : Ciclo < 2.15f ? Suave((Ciclo - 1.9f) / 0.25f) : Ciclo < 2.55f ? 1.f : 1.f - Suave((Ciclo - 2.55f) / 0.25f);
	const float Sollozo = FMath::Abs(FMath::Sin(T * 9.5f));
	const float Temblor = FMath::Sin(T * 24.f) * 0.05f;

	Pos[P_Cuerpo].Y = Sollozo * 0.05f * (1.f - W) + W * 0.04f;
	Rot[P_Cuerpo] = Euler(0.22f + Sollozo * 0.10f - W * 0.18f, 0.f, 0.f);
	Rot[P_Cabeza] = Euler((0.30f + Sollozo * 0.12f) * (1.f - W) + W * -0.30f, 0.f, Temblor * (1.f - W * 0.5f));
	Rot[P_PicoInf] = Euler(0.22f + Sollozo * 0.2f + W * 0.5f, 0.f, 0.f);
	Rot[P_Cola] = Euler(0.25f + Sollozo * 0.15f, 0.f, 0.f);
	Rot[P_PataI] = Euler(0.f, 0.f, FMath::Sin(T * 30.f) * 0.03f);
	Rot[P_PataD] = Euler(0.f, 0.f, -FMath::Sin(T * 30.f) * 0.03f);

	// Ojos entrecerrados y chorros de lágrimas en las mejillas
	Esc[P_OjoI] = Esc[P_OjoD] = FVector(1.25f, 0.22f, 1.0f);
	bVis[P_LagrimaI] = bVis[P_LagrimaD] = true;
	const float Chorro = 0.8f + Sollozo * 0.35f + W * 0.6f;
	Esc[P_LagrimaI] = Esc[P_LagrimaD] = FVector(1.f, Chorro, 1.f);

	// Las alas suben a los ojos y los frotan
	const float K = Suave(T / 0.4f);
	const FVector CentroB = CabezaACuerpo(FVector(0.f, 0.10f, 0.f));
	struct FLado { float Signo; int32 Ala; int32 Ojo; FVector Base; float Fase; };
	const FLado Lados[2] = {
		{ 1.f, P_AlaI, P_OjoI, FVector(0.25f, 0.08f, 0.04f), 0.f },
		{ -1.f, P_AlaD, P_OjoD, FVector(-0.25f, 0.08f, 0.04f), PI_F }
	};
	for (const FLado& L : Lados)
	{
		const FVector OjoB = CabezaACuerpo(Pos[L.Ojo]);
		const FVector N = (OjoB - CentroB).GetSafeNormal();
		const FVector Arriba = (FVector(0, 1, 0) - N * N.Y).GetSafeNormal();
		const FVector Lado = FVector::CrossProduct(N, Arriba);
		const float RubA = T * 11.f + L.Fase;
		const FVector Frote = (Arriba * (0.022f * FMath::Sin(RubA)) + Lado * (0.028f * FMath::Cos(RubA))) * (1.f - W);
		const FVector Objetivo = OjoB + N * (0.075f + W * 0.10f) + Arriba * (-0.05f * W) + Frote;
		FVector P;
		FQuat Q;
		ApuntarAla(L.Signo, FVector(L.Signo * 0.08f, -0.34f, 0.04f), L.Base, Objetivo, N, P, Q);
		Pos[L.Ala] = FMath::Lerp(L.Base, P, K);
		Rot[L.Ala] = FQuat::Slerp(FQuat::Identity, Q, K);
	}

	// Lágrimas: salen de los ojos (bajo la punta del ala) en arco hacia los lados; chorro grande durante el "BUAAA"
	const FVector CentroN = ANido(P_Cabeza, FVector(0.f, 0.10f, 0.f));
	const float Tasa = K * (12.f + 55.f * W);
	for (const FLado& L : Lados)
	{
		const FVector OjoN = ANido(P_Cabeza, Pos[L.Ojo]);
		const FVector NW = (OjoN - CentroN).GetSafeNormal();
		if (FMath::FRand() < Dt * Tasa)
		{
			const float Rapidez = 0.9f + FMath::FRand() * 0.9f + W * 1.3f;
			FVector Vel = NW * Rapidez;
			Vel.Y += 0.7f + FMath::FRand() * 0.8f + W * 0.9f;
			Vel.X += (FMath::FRand() - 0.5f) * 0.35f;
			Vel.Z += (FMath::FRand() - 0.5f) * 0.35f;
			Emitir(true, OjoN + NW * 0.10f + FVector(0.f, -0.035f, 0.f), &Vel);
		}
		if (FMath::FRand() < Dt * 5.f * K)
		{
			const FVector Gota = NW * 0.25f + FVector(0.f, -0.2f, 0.f);
			Emitir(true, OjoN + NW * 0.06f + FVector(0.f, -0.09f, 0.f), &Gota);
		}
	}
}

void AQuibarLoica::AnimPulgar(float T)
{
	RaizPos = FVector(0.f, 0.34f, 0.02f);
	const float Resp = FMath::Sin(T * 4.5f);
	Pos[P_Cuerpo].Y = Resp * 0.025f;
	Rot[P_Cuerpo] = Euler(-0.08f, 0.f, -0.07f);
	Rot[P_Cabeza] = Euler(0.f, 0.12f, 0.10f + FMath::Sin(T * 2.5f) * 0.07f);

	// Patas recogidas hacia delante, sentada en el cuenco del nido
	Pos[P_PataI] = FVector(0.12f, -0.14f, 0.16f);
	Rot[P_PataI] = Euler(-1.25f, 0.f, 0.f);
	Pos[P_PataD] = FVector(-0.12f, -0.14f, 0.16f);
	Rot[P_PataD] = Euler(-1.25f, 0.f, 0.f);

	Esc[P_OjoI] = Esc[P_OjoD] = FVector(1.15f, 0.38f, 1.0f);	// ojos felices en arco
	Rot[P_PicoInf] = Euler(0.12f, 0.f, 0.f);
	Rot[P_AlaI] = Euler(0.15f, 0.f, 0.22f);	// ala izquierda relajada sobre el borde

	// Ala derecha levantada a un costado, a la altura de la cabeza, con la pluma-pulgar hacia arriba
	const float K = Suave(T / 0.45f);
	const float Bombeo = T > 0.7f ? FMath::Abs(FMath::Sin((T - 0.7f) * 5.f)) * 0.035f : 0.f;
	const FVector Base(-0.25f, 0.08f, 0.04f);
	const FVector Objetivo(-0.38f, 0.26f + Bombeo, 0.27f);
	FVector P;
	FQuat Q;
	ApuntarAla(-1.f, FVector(-0.065f, -0.30f, 0.01f), Base, Objetivo, FVector(-1.f, 0.f, 0.3f).GetSafeNormal(), P, Q);
	Pos[P_AlaD] = FMath::Lerp(Base, P, K);
	Rot[P_AlaD] = FQuat::Slerp(FQuat::Identity, Q, K);

	// El pulgar queda vertical respecto al AVE (no a la cámara) y crece al "aprobar"
	const float PulgarArriba = T < 0.7f ? 0.f : EaseOutBack((T - 0.7f) / 0.4f);
	const float Meneo = FMath::Sin(T * 5.f) * 0.07f * FMath::Min(1.f, PulgarArriba);
	const FQuat Deseada = Euler(0.f, -0.35f, Meneo);
	const FQuat Neutro = Euler(PI_F * 0.42f, 0.f, 0.f);
	const FQuat Subido = Rot[P_AlaD].Inverse() * Deseada;
	Rot[P_PulgarD] = FQuat::Slerp(Neutro, Subido, FMath::Clamp(PulgarArriba, 0.f, 1.f));
	Esc[P_PulgarD] = FVector(FMath::Lerp(0.6f, 1.7f, FMath::Clamp(PulgarArriba, 0.f, 1.2f)));

	// Ráfaga de chispas cuando sube el pulgar y brillo suave después
	const float TasaChispa = T > 0.85f && T < 1.05f ? 90.f : (T > 1.05f ? 4.f : 0.f);
	if (FMath::FRand() < Dt * TasaChispa)
	{
		Emitir(false, ANido(P_PulgarD, FVector(0.f, 0.18f, 0.f)));
	}
}

void AQuibarLoica::AnimBailar(float T)
{
	const float EscenarioZ = 0.42f;
	const float Ciclo = FMath::Fmod(T, 4.8f);
	if (Ciclo < 1.2f)
	{
		// Fase 1: toprock
		const float Beat = FMath::Sin(Ciclo * PI_F * 6.f);
		RaizPos = FVector(FMath::Sin(Ciclo * PI_F * 3.f) * 0.22f, 0.46f + FMath::Abs(Beat) * 0.10f, EscenarioZ);
		Rot[P_Cuerpo] = Euler(0.f, FMath::Sin(Ciclo * PI_F * 3.f) * 0.45f, Beat * 0.22f);
		Rot[P_Cabeza] = Euler(0.f, 0.f, -Beat * 0.28f);
		Rot[P_AlaI] = Euler(-0.8f, 0.3f, 0.6f + Beat * 0.4f);
		Rot[P_AlaD] = Euler(-0.8f, -0.3f, -0.6f - Beat * 0.4f);
		Rot[P_PataI] = Euler(Beat * 0.5f, 0.f, 0.f);
		Rot[P_PataD] = Euler(-Beat * 0.5f, 0.f, 0.f);
	}
	else if (Ciclo < 3.6f)
	{
		// Fase 2: headspin / windmill
		const float S = Ciclo - 1.2f;
		RaizPos = FVector(0.f, 0.56f, EscenarioZ);
		RaizRot = Euler(0.f, S * 14.5f, 0.f);
		Rot[P_Cuerpo] = Euler(PI_F * 0.82f, 0.f, FMath::Sin(S * 10.f) * 0.22f);
		Rot[P_AlaI] = Euler(0.f, 0.f, PI_F * 0.55f);
		Rot[P_AlaD] = Euler(0.f, 0.f, -PI_F * 0.55f);
		const float Patada = FMath::Sin(S * 18.f) * 0.65f;
		Rot[P_PataI] = Euler(Patada, 0.f, 0.45f);
		Rot[P_PataD] = Euler(-Patada, 0.f, -0.45f);
		if (FMath::FRand() < Dt * 18.f)
		{
			Emitir(false, FVector(0.f, 0.25f, EscenarioZ));
		}
	}
	else
	{
		// Fase 3: freeze sobre un ala, con el pulgar arriba
		RaizPos = FVector(0.f, 0.48f, EscenarioZ);
		RaizRot = Euler(0.f, 0.25f, 0.f);
		Rot[P_Cuerpo] = Euler(0.15f, 0.f, -1.18f);
		Rot[P_Cabeza] = Euler(0.f, 0.f, 0.85f);
		Rot[P_AlaI] = Euler(0.f, 0.f, 1.35f);
		Rot[P_AlaD] = Euler(-0.9f, 0.f, -0.85f);
		Rot[P_PulgarD] = Euler(-0.7f, 0.f, -0.3f);
		Esc[P_PulgarD] = FVector(1.6f, 1.8f, 1.6f);
		Rot[P_PataI] = Euler(-0.55f, 0.f, 0.35f);
		Rot[P_PataD] = Euler(0.55f, 0.f, -0.25f);
	}
}
