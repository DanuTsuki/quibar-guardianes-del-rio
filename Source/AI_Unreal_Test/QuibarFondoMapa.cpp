#include "QuibarFondoMapa.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

AQuibarFondoMapa::AQuibarFondoMapa()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

void AQuibarFondoMapa::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Construir();
}

void AQuibarFondoMapa::BeginPlay()
{
	Super::BeginPlay();
	// En juego el actor viene duplicado del editor y los planos (transitorios) no: se arman de nuevo
	if (Planos.Num() == 0 || !Planos[0])
	{
		Construir();
	}
	if (bOcultarMapaAntiguo)
	{
		for (AActor* A : MapaAntiguoOculto)
		{
			if (!A)
			{
				continue;
			}
			TArray<UPrimitiveComponent*> Comps;
			A->GetComponents<UPrimitiveComponent>(Comps);
			for (UPrimitiveComponent* C : Comps)
			{
				C->SetHiddenInGame(true);	// la colisión sigue activa
			}
		}
	}
}

void AQuibarFondoMapa::Construir()
{
	for (UStaticMeshComponent* P : Planos)
	{
		if (P)
		{
			P->DestroyComponent();
		}
	}
	Planos.Reset();

	UStaticMesh* Plano = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!Plano)
	{
		return;
	}
	for (const FQuibarCapaMapa& C : Capas)
	{
		UMaterialInterface* Padre = C.Modo == EQuibarModoCapaFondo::Opaco ? MaterialOpaco.Get()
			: C.Modo == EQuibarModoCapaFondo::Mascara ? MaterialMascara.Get() : MaterialTranslucido.Get();
		if (!C.Textura || !Padre)
		{
			continue;
		}
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		M->SetStaticMesh(C.Malla ? C.Malla.Get() : Plano);
		M->SetMobility(EComponentMobility::Movable);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->bAffectDynamicIndirectLighting = false;
		M->bReceivesDecals = false;
		M->SetupAttachment(GetRootComponent());
		M->RegisterComponent();

		// estudio (metros) -> mundo (cm): X igual, y -> Z con la superficie del agua en ZAgua, profundidad d -> -Y
		const float Ancho = (C.X1 - C.X0) * 100.f;
		const float Alto = (C.Y1 - C.Y0) * 100.f;
		const float XC = (C.X0 + C.X1) * 0.5f * 100.f;
		const float ZC = ZAgua + ((C.Y0 + C.Y1) * 0.5f - YAguaEstudio) * 100.f;
		const FVector Pivote(0.f, YJuego, ZAgua);
		const float S = EscalaMapa;
		if (C.Malla)
		{
			// malla propia: ya está en coordenadas del mundo; se escala alrededor del pivote
			M->SetWorldLocation(Pivote * (1.f - S));
			M->SetWorldRotation(FRotator::ZeroRotator);
			M->SetWorldScale3D(FVector(S));
		}
		else
		{
			const FVector Pos(XC, YJuego - C.D * 100.f, ZC);
			M->SetWorldLocation(Pivote + (Pos - Pivote) * S);
			// el plano del motor mide 100x100 y mira a +Z: de canto con roll -90 mira a +Y (hacia la cámara)
			M->SetWorldRotation(FRotator(0.f, 0.f, -90.f));
			M->SetWorldScale3D(FVector(Ancho * S / 100.f, Alto * S / 100.f, 1.f));
		}
		M->SetTranslucentSortPriority(C.Orden);

		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Padre, this);
		Mat->SetTextureParameterValue(TEXT("Textura"), C.Textura);
		// UVParam = (escala U, escala V, desplazamiento U, desplazamiento V); V invertida: el plano del motor tiene V hacia abajo
		if (C.Malla)
		{
			Mat->SetVectorParameterValue(TEXT("UVParam"), FLinearColor(1.f, 1.f, 0.f, 0.f));	// la malla ya trae su UV
		}
		else
		{
			Mat->SetVectorParameterValue(TEXT("UVParam"), FLinearColor(1.f, -1.f, 0.f, 1.f));
		}
		Mat->SetScalarParameterValue(TEXT("Brillo"), Brillo);
		M->SetMaterial(0, Mat);
		Planos.Add(M);
	}
}
