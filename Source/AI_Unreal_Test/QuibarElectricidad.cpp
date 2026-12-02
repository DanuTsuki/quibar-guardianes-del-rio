#include "QuibarElectricidad.h"

#include "QuibarNadador.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace QuibarElectricidad
{
	void Descargar(AQuibarNadador* Nadador, const FVector& Destino)
	{
		Nadador->Electrocutar(Destino);
	}

	void AnimarChispas(const TArray<TObjectPtr<UStaticMeshComponent>>& Chispas, float Tiempo, const FVector& Centro, const FVector& Extension, int32 Num, float Alcance)
	{
		for (int32 i = 0; i < Chispas.Num(); ++i)
		{
			UStaticMeshComponent* C = Chispas[i];
			if (i >= Num)
			{
				C->SetVisibility(false);
				continue;
			}
			const float Periodo = 0.28f + 0.22f * FMath::Frac(i * 0.618034f);
			const float Q = (Tiempo + i * 0.137f) / Periodo;
			const int32 Ciclo = FMath::FloorToInt(Q);
			const float Edad = Q - Ciclo;
			FRandomStream R(i * 7919 + Ciclo * 104729);
			const FVector Origen = Centro + FVector(R.FRandRange(-Extension.X, Extension.X), R.FRandRange(-Extension.Y, Extension.Y), R.FRandRange(-Extension.Z, Extension.Z));
			const FVector Dir = FVector(R.FRandRange(-1.f, 1.f), 0.f, R.FRandRange(0.2f, 1.f)).GetSafeNormal();
			const FVector P = Origen + Dir * Alcance * Edad + FVector(0.f, 0.f, -140.f) * Edad * Edad;
			const float Vida = FMath::Sin(Edad * PI);
			C->SetVisibility(true);
			C->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Dir).Rotator(), P, FVector(0.07f, 0.07f, 0.05f + 0.6f * Vida)));
		}
	}

	static void CrearChispas(AActor* Dueno, USceneComponent* Padre, TArray<TObjectPtr<UStaticMeshComponent>>& Salida, int32 Maximo)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
		for (int32 i = 0; i < Maximo; ++i)
		{
			UStaticMeshComponent* C = Dueno->CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Chispa%d"), i));
			C->SetupAttachment(Padre);
			C->SetCollisionProfileName(TEXT("NoCollision"));
			C->SetCastShadow(false);
			C->SetVisibility(false);
			if (Cubo.Succeeded())
			{
				C->SetStaticMesh(Cubo.Object);
			}
			Salida.Add(C);
		}
	}

	static UPointLightComponent* CrearLuz(AActor* Dueno, USceneComponent* Padre, const TCHAR* Nombre, float Radio)
	{
		UPointLightComponent* L = Dueno->CreateDefaultSubobject<UPointLightComponent>(Nombre);
		L->SetupAttachment(Padre);
		L->SetLightColor(FLinearColor(0.25f, 0.8f, 1.f));
		L->SetAttenuationRadius(Radio);
		L->SetUseInverseSquaredFalloff(false);
		L->SetLightFalloffExponent(1.f);
		L->SetCastShadows(false);
		L->SetIntensity(8.f);
		L->SetVisibility(false);
		return L;
	}

	static AQuibarNadador* Jugador(const UObject* Contexto)
	{
		return Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(Contexto, 0));
	}
}

// ------------------------------------------------------------------ Plataforma con pulsos

AQuibarPlataformaElectrica::AQuibarPlataformaElectrica()
{
	PrimaryActorTick.bCanEverTick = true;
	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	SetRootComponent(Malla);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaDef(TEXT("/Game/Nivel2_Biobio/Plataformas/SM_Plat13_PasarelaElectrica.SM_Plat13_PasarelaElectrica"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatEst(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Piso_Amarillo_Seguridad.MI_Piso_Amarillo_Seguridad"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatOn(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Energia_Activa.MI_Energia_Activa"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatAv(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Energia_Aviso.MI_Energia_Aviso"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatOff(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Energia_Apagada.MI_Energia_Apagada"));
	if (MallaDef.Succeeded()) { Malla->SetStaticMesh(MallaDef.Object); }
	if (MatEst.Succeeded()) { MatEstructura = MatEst.Object; }
	if (MatOn.Succeeded()) { MatActivo = MatOn.Object; }
	if (MatAv.Succeeded()) { MatAviso = MatAv.Object; }
	if (MatOff.Succeeded()) { MatApagado = MatOff.Object; }

	ZonaDescarga = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaDescarga"));
	ZonaDescarga->SetupAttachment(Malla);
	ZonaDescarga->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	ZonaDescarga->SetGenerateOverlapEvents(true);
	ZonaDescarga->SetHiddenInGame(true);
	ZonaDescarga->ShapeColor = FColor(60, 200, 255);

	QuibarElectricidad::CrearChispas(this, Malla, Chispas, 16);
	Luz = QuibarElectricidad::CrearLuz(this, Malla, TEXT("Luz"), 520.f);
	Luz->SetRelativeLocation(FVector(0.f, 0.f, 130.f));
}

void AQuibarPlataformaElectrica::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* C : Chispas)
	{
		if (MatActivo)
		{
			C->SetMaterial(0, MatActivo);
		}
	}
}

void AQuibarPlataformaElectrica::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ZonaDescarga->SetBoxExtent(FVector(FMath::Max(MediaLongitud - MargenSeguro, 20.f), 200.f, 65.f));
	ZonaDescarga->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
	if (MatEstructura)
	{
		Malla->SetMaterial(0, MatEstructura);
	}
	EstadoVisual = -1;
	Aplicar(0);
}

void AQuibarPlataformaElectrica::Aplicar(int32 Estado)
{
	if (Estado == EstadoVisual)
	{
		return;
	}
	EstadoVisual = Estado;
	UMaterialInterface* M = Estado == 2 ? MatActivo.Get() : (Estado == 1 ? MatAviso.Get() : MatApagado.Get());
	if (M)
	{
		Malla->SetMaterial(IndiceMaterialEnergia, M);
	}
}

void AQuibarPlataformaElectrica::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	if (!Mundo || !Mundo->IsGameWorld())
	{
		return;
	}
	Reloj += DeltaTime;
	Enfriamiento = FMath::Max(0.f, Enfriamiento - DeltaTime);

	const float Ciclo = TiempoActivo + TiempoApagado;
	const float T = FMath::Fmod(Reloj + Fase + 100.f * Ciclo, Ciclo);
	bActiva = T < TiempoActivo;
	const bool bAviso = !bActiva && (Ciclo - T) < TiempoAviso && FMath::Fmod(T, 0.2f) < 0.1f; // parpadeo
	// Activa: los cables parpadean entre brillo pleno y medio (crepitan) y salen chispas con luz cian.
	const bool bCrepita = bActiva && FMath::Frac(Reloj * 13.f) < 0.3f;
	Aplicar(bActiva ? (bCrepita ? 1 : 2) : (bAviso ? 1 : 0));
	Luz->SetVisibility(bActiva || bAviso);
	if (bActiva)
	{
		QuibarElectricidad::AnimarChispas(Chispas, Reloj, FVector(0.f, 0.f, 40.f), FVector(MediaLongitud - MargenSeguro, 150.f, 40.f), NumChispas, 110.f);
		Luz->SetIntensity(bCrepita ? 3.f : 12.f);
	}
	else
	{
		QuibarElectricidad::AnimarChispas(Chispas, Reloj, FVector::ZeroVector, FVector::ZeroVector, 0, 0.f); // las oculta
		if (bAviso)
		{
			Luz->SetIntensity(3.f);
		}
	}

	if (bActiva && Enfriamiento <= 0.f)
	{
		AQuibarNadador* N = QuibarElectricidad::Jugador(this);
		if (N && N->EstaEnTierra() && ZonaDescarga->IsOverlappingActor(N))
		{
			const float Lado = N->GetActorLocation().X < GetActorLocation().X ? -1.f : 1.f;
			QuibarElectricidad::Descargar(N, GetActorTransform().TransformPosition(FVector(Lado * (MediaLongitud - 60.f), 0.f, 110.f)));
			Enfriamiento = 2.5f; // cubre la animación de electrocución
		}
	}
}

// ------------------------------------------------------------------ Barrido eléctrico

AQuibarBarridoElectrico::AQuibarBarridoElectrico()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Base->SetMobility(EComponentMobility::Movable);
	Base->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaBase(TEXT("/Game/Nivel2_Biobio/Plataformas/SM_Plat15_BarridoBase.SM_Plat15_BarridoBase"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaBarra(TEXT("/Game/Nivel2_Biobio/Plataformas/SM_Plat15_BarridoArco.SM_Plat15_BarridoArco"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatEst(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Piso_Amarillo_Seguridad.MI_Piso_Amarillo_Seguridad"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatOn(TEXT("/Game/Nivel2_Biobio/Plataformas/MI_Energia_Activa.MI_Energia_Activa"));
	if (MallaBase.Succeeded()) { Base->SetStaticMesh(MallaBase.Object); }
	if (MatEst.Succeeded()) { MatEstructura = MatEst.Object; }
	if (MatOn.Succeeded()) { MatBarra = MatOn.Object; }

	Barra = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Barra"));
	Barra->SetupAttachment(Base);
	Barra->SetMobility(EComponentMobility::Movable);
	Barra->SetCollisionProfileName(TEXT("NoCollision"));
	Barra->SetCastShadow(false);
	if (MallaBarra.Succeeded()) { Barra->SetStaticMesh(MallaBarra.Object); }

	ZonaBarra = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaBarra"));
	ZonaBarra->SetupAttachment(Barra);
	ZonaBarra->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	ZonaBarra->SetGenerateOverlapEvents(true);
	ZonaBarra->SetHiddenInGame(true);
	ZonaBarra->ShapeColor = FColor(60, 200, 255);
	ZonaBarra->SetRelativeLocation(FVector(0.f, 0.f, 41.f));

	QuibarElectricidad::CrearChispas(this, Barra, Chispas, 16);
	Luz = QuibarElectricidad::CrearLuz(this, Barra, TEXT("Luz"), 420.f);
	Luz->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
}

void AQuibarBarridoElectrico::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* C : Chispas)
	{
		if (MatBarra)
		{
			C->SetMaterial(0, MatBarra);
		}
	}
	Luz->SetVisibility(true);
}

void AQuibarBarridoElectrico::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ZonaBarra->SetBoxExtent(FVector(MediaBarra + 14.f, 200.f, 40.f));
	if (MatEstructura)
	{
		Base->SetMaterial(0, MatEstructura);
	}
	if (MatBarra)
	{
		Barra->SetMaterial(0, MatBarra);
	}
	Barra->SetRelativeLocation(FVector((MediaLongitud - MediaBarra - 8.f) * FMath::Cos(2.f * PI * Fase), 0.f, 0.f));
}

void AQuibarBarridoElectrico::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	if (!Mundo || !Mundo->IsGameWorld())
	{
		return;
	}
	Reloj += DeltaTime;
	Enfriamiento = FMath::Max(0.f, Enfriamiento - DeltaTime);
	const float Amplitud = MediaLongitud - MediaBarra - 8.f;
	const float X = Amplitud * FMath::Cos(2.f * PI * (Reloj / FMath::Max(Periodo, 0.5f) + Fase));
	Barra->SetRelativeLocation(FVector(X, 0.f, 0.f));
	QuibarElectricidad::AnimarChispas(Chispas, Reloj, FVector(0.f, 0.f, 41.f), FVector(26.f, 150.f, 36.f), NumChispas, 90.f);
	Luz->SetIntensity(FMath::Frac(Reloj * 11.f) < 0.3f ? 4.f : 12.f);

	if (Enfriamiento <= 0.f)
	{
		AQuibarNadador* N = QuibarElectricidad::Jugador(this);
		if (N && N->EstaEnTierra() && ZonaBarra->IsOverlappingActor(N))
		{
			const float Lado = X >= 0.f ? -1.f : 1.f; // al extremo contrario a la barra
			QuibarElectricidad::Descargar(N, GetActorTransform().TransformPosition(FVector(Lado * (MediaLongitud - 70.f), 0.f, 110.f)));
			Enfriamiento = 2.5f; // cubre la animación de electrocución
		}
	}
}
