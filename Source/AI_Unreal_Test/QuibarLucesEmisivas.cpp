#include "QuibarLucesEmisivas.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/ConstructorHelpers.h"

AQuibarLucesEmisivas::AQuibarLucesEmisivas()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f / 20.f;	// el brillo no necesita cada cuadro
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));

	static ConstructorHelpers::FObjectFinder<UMaterialParameterCollection> MPC(TEXT("/Game/Nivel3_Angostura/MPC_N3_Ciclo.MPC_N3_Ciclo"));
	if (MPC.Succeeded())
	{
		Coleccion = MPC.Object;
	}
}

void AQuibarLucesEmisivas::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (Puntos.Num() == 0)
	{
		CalcularPuntos();
	}
}

void AQuibarLucesEmisivas::CalcularPuntos()
{
#if WITH_EDITORONLY_DATA
	if (!Fuente || !Fuente->GetStaticMeshComponent())
	{
		return;
	}
	UStaticMesh* Malla = Fuente->GetStaticMeshComponent()->GetStaticMesh();
	const FMeshDescription* MD = Malla ? Malla->GetMeshDescription(0) : nullptr;
	if (!MD)
	{
		return;
	}
	const FTransform T = Fuente->GetStaticMeshComponent()->GetComponentTransform();
	FStaticMeshConstAttributes Attr(*MD);
	const TVertexAttributesConstRef<FVector3f> Pos = Attr.GetVertexPositions();

	// 1) Rejilla: cada vértice cae en una celda de TamanoGrupo; se guarda la caja de cada celda.
	TMap<FIntVector, FBox> Celdas;
	for (const FVertexID V : MD->Vertices().GetElementIDs())
	{
		const FVector P = T.TransformPosition(FVector(Pos[V]));
		const FIntVector K(FMath::FloorToInt(P.X / TamanoGrupo), FMath::FloorToInt(P.Y / TamanoGrupo), FMath::FloorToInt(P.Z / TamanoGrupo));
		FBox& B = Celdas.FindOrAdd(K, FBox(ForceInit));
		B += P;
	}
	// 2) Las cajas que se tocan o quedan muy cerca se funden (una pieza partida entre dos celdas = una sola luz).
	TArray<FBox> Grupos;
	for (const TPair<FIntVector, FBox>& C : Celdas) { Grupos.Add(C.Value); }
	bool bFundio = true;
	while (bFundio)
	{
		bFundio = false;
		for (int32 i = 0; i < Grupos.Num() && !bFundio; ++i)
		{
			for (int32 j = i + 1; j < Grupos.Num(); ++j)
			{
				if (Grupos[i].ExpandBy(TamanoGrupo * 0.25f).Intersect(Grupos[j].ExpandBy(TamanoGrupo * 0.25f)))
				{
					Grupos[i] += Grupos[j];
					Grupos.RemoveAtSwap(j);
					bFundio = true;
					break;
				}
			}
		}
	}
	// 3) Orden por Y (a lo largo del camino) para que el tope de luces se reparta parejo.
	Grupos.Sort([](const FBox& A, const FBox& B) { return A.GetCenter().Y > B.GetCenter().Y; });
	Puntos.Reset();
	const int32 N = Grupos.Num();
	const int32 Usar = MaxLuces > 0 ? FMath::Min(N, MaxLuces) : 0;
	for (int32 k = 0; k < Usar; ++k)
	{
		const int32 i = Usar == N ? k : FMath::RoundToInt(static_cast<float>(k) * (N - 1) / FMath::Max(1, Usar - 1));
		Puntos.Add(Grupos[i].GetCenter() + FVector(0.f, 0.f, AlturaExtra));
	}
	UE_LOG(LogTemp, Display, TEXT("QuibarLucesEmisivas %s: %d grupos, %d luces"), *GetName(), N, Puntos.Num());
#endif
}

void AQuibarLucesEmisivas::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Puntos.Num(); ++i)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(GetRootComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->SetCastShadows(false);
		L->bUseInverseSquaredFalloff = !bCaidaSuave;
		L->LightFalloffExponent = ExponenteCaida;
		L->SetIntensityUnits(bCaidaSuave ? ELightUnits::Unitless : ELightUnits::Candelas);
		L->SetSpecularScale(Especular);
		L->SetIntensity(Intensidad);
		L->SetLightColor(Color);
		L->SetAttenuationRadius(Radio);
		L->SetSourceRadius(20.f);
		L->RegisterComponent();
		L->SetWorldLocation(Puntos[i]);
		Luces.Add(L);
		Desfases.Add(FMath::FRandRange(0.f, 2.f * PI));
	}
}

void AQuibarLucesEmisivas::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Reloj += DeltaTime;
	const float Noche = Coleccion ? FMath::Clamp(UKismetMaterialLibrary::GetScalarParameterValue(this, Coleccion, TEXT("LuzNoche")), 0.f, 1.f) : 1.f;
	if (Parpadeo <= 0.f && FMath::IsNearlyEqual(Noche, UltimaNoche, 0.002f) && Intensidad == UltimaIntensidad)
	{
		return;	// luces fijas y nada cambió
	}
	UltimaNoche = Noche;
	UltimaIntensidad = Intensidad;
	for (int32 i = 0; i < Luces.Num(); ++i)
	{
		UPointLightComponent* L = Luces[i];
		if (!L) { continue; }
		const float Respira = Parpadeo > 0.f
			? 1.f - Parpadeo * (0.5f + 0.5f * FMath::Sin(Reloj * VelocidadParpadeo * 2.f * PI + Desfases[i]))
			: 1.f;
		const float I = Intensidad * Noche * Respira;
		L->SetIntensity(I);
		L->SetVisibility(I > 0.01f);
	}
}
