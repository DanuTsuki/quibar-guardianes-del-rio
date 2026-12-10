#include "QuibarPlataformaQuebradiza.h"
#include "QuibarAudioSubsystem.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AQuibarPlataformaQuebradiza::AQuibarPlataformaQuebradiza()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	ZonaPie = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaPie"));
	ZonaPie->SetupAttachment(Raiz);
	ZonaPie->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	ZonaPie->SetGenerateOverlapEvents(true);
	ZonaPie->SetBoxExtent(FVector(150.f, 80.f, 60.f));

	Suelo = CreateDefaultSubobject<UBoxComponent>(TEXT("Suelo"));
	Suelo->SetupAttachment(Raiz);
	Suelo->SetCollisionProfileName(TEXT("BlockAll"));
	Suelo->SetBoxExtent(FVector(140.f, 75.f, 12.f));
	Suelo->bDrawOnlyIfSelected = true;

	for (int32 i = 0; i < MaxPiezas; ++i)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Pieza%d"), i));
		C->SetupAttachment(Raiz);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionProfileName(TEXT("NoCollision"));	// visual: la colisión es la caja Suelo
		Componentes.Add(C);
	}
	Estado.SetNum(MaxPiezas);
}

void AQuibarPlataformaQuebradiza::PonerPiezas()
{
	for (int32 i = 0; i < MaxPiezas; ++i)
	{
		UStaticMeshComponent* C = Componentes[i];
		const bool bHay = Piezas.IsValidIndex(i) && Piezas[i].Malla;
		C->SetStaticMesh(bHay ? Piezas[i].Malla.Get() : nullptr);
		C->SetRelativeLocation(bHay ? Piezas[i].Posicion : FVector::ZeroVector);
		C->SetRelativeRotation(FRotator::ZeroRotator);
		C->SetRelativeScale3D(FVector::OneVector);
		C->SetVisibility(bHay);
		C->SetCollisionProfileName(TEXT("NoCollision"));
	}
	Suelo->SetCollisionProfileName(TEXT("BlockAll"));
}

void AQuibarPlataformaQuebradiza::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PonerPiezas();

	// Zona de pisada: cubre el conjunto de piezas y 60 cm por encima de la superficie (el origen es la cara superior).
	FVector Ext = ZonaExtension;
	FVector Centro = FVector::ZeroVector;
	if (Ext.IsNearlyZero())
	{
		FBox Caja(ForceInit);
		for (const FQuibarPiezaQuebradiza& P : Piezas)
		{
			if (P.Malla)
			{
				const FBoxSphereBounds B = P.Malla->GetBounds();
				Caja += B.GetBox().ShiftBy(P.Posicion);
			}
		}
		if (Caja.IsValid)
		{
			Ext = FVector(Caja.GetExtent().X * 0.98f, Caja.GetExtent().Y * 0.95f, 60.f);
			Centro = FVector(Caja.GetCenter().X, Caja.GetCenter().Y, 60.f);
		}
		else
		{
			Ext = FVector(150.f, 80.f, 60.f);
		}
	}
	ZonaPie->SetBoxExtent(Ext);
	ZonaPie->SetRelativeLocation(Centro);

	// Caja de colisión del suelo: el conjunto de piezas (su cara superior es z=0).
	FBox Todo(ForceInit);
	for (const FQuibarPiezaQuebradiza& P : Piezas)
	{
		if (P.Malla)
		{
			Todo += P.Malla->GetBounds().GetBox().ShiftBy(P.Posicion);
		}
	}
	if (Todo.IsValid)
	{
		Suelo->SetBoxExtent(Todo.GetExtent());
		Suelo->SetRelativeLocation(Todo.GetCenter());
	}
}

void AQuibarPlataformaQuebradiza::BeginPlay()
{
	Super::BeginPlay();
	OnConstruction(GetActorTransform()); // la construcción no se repite en PIE para todo
	Fase = EFase::Reposo;
}

void AQuibarPlataformaQuebradiza::IniciarAviso(const FVector& Punto)
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Crujido);
	}
	Fase = EFase::Aviso;
	Reloj = 0.f;
	// Las piezas más cercanas a quien pisó caen primero.
	TArray<TPair<float, int32>> Orden;
	for (int32 i = 0; i < Piezas.Num() && i < MaxPiezas; ++i)
	{
		Orden.Add({ FVector::DistSquared(Componentes[i]->GetComponentLocation(), Punto), i });
	}
	Orden.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	for (int32 r = 0; r < Orden.Num(); ++r)
	{
		FEstadoPieza& E = Estado[Orden[r].Value];
		E = FEstadoPieza();
		E.Retardo = r * RetardoEntrePiezas;
		E.PosicionActual = Piezas[Orden[r].Value].Posicion;
		E.Giro = FVector(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-180.f, 180.f));
	}
}

void AQuibarPlataformaQuebradiza::IniciarCaida()
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Quiebre);
	}
	Fase = EFase::Cayendo;
	Reloj = 0.f;
	Suelo->SetCollisionProfileName(TEXT("NoCollision"));	// deja de sostener
	AlRomperse.Broadcast();
}

void AQuibarPlataformaQuebradiza::Restaurar()
{
	PonerPiezas();
	Fase = EFase::Reposo;
	Aparicion = 0.f;
	for (int32 i = 0; i < MaxPiezas; ++i)
	{
		Estado[i] = FEstadoPieza();
		if (Componentes[i]->GetStaticMesh())
		{
			Componentes[i]->SetRelativeScale3D(FVector(0.01f));
		}
	}
}

void AQuibarPlataformaQuebradiza::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}

	if (Aparicion < 1.f)
	{
		Aparicion = FMath::Min(1.f, Aparicion + DeltaTime / 0.35f);
		const float S = FMath::InterpEaseOut(0.01f, 1.f, Aparicion, 2.f);
		for (UStaticMeshComponent* C : Componentes)
		{
			if (C->GetStaticMesh())
			{
				C->SetRelativeScale3D(FVector(S));
			}
		}
	}

	switch (Fase)
	{
	case EFase::Reposo:
	{
		const ACharacter* J = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (J && ZonaPie->IsOverlappingActor(J) && J->GetCharacterMovement() && !J->GetCharacterMovement()->IsFalling())
		{
			IniciarAviso(J->GetActorLocation());
		}
		break;
	}
	case EFase::Aviso:
	{
		Reloj += DeltaTime;
		const float Fuerza = Sacudida * FMath::Clamp(Reloj / FMath::Max(TiempoAntesDeRomper, 0.01f), 0.2f, 1.f);
		for (int32 i = 0; i < Piezas.Num() && i < MaxPiezas; ++i)
		{
			const float Fase_i = Reloj * 30.f + i * 1.7f;	// temblor casi solo angular: la superficie apenas sube/baja y no molesta al suelo ni al salto
			Componentes[i]->SetRelativeLocation(Piezas[i].Posicion);
				Componentes[i]->SetRelativeRotation(FRotator(FMath::Sin(Fase_i * 1.3f + 1.f) * Fuerza * 0.25f, FMath::Sin(Fase_i * 0.7f) * Fuerza * 0.3f, FMath::Sin(Fase_i) * Fuerza * 0.5f));
		}
		if (Reloj >= TiempoAntesDeRomper)
		{
			IniciarCaida();
		}
		break;
	}
	case EFase::Cayendo:
	{
		Reloj += DeltaTime;
		bool bTodasAbajo = true;
		for (int32 i = 0; i < Piezas.Num() && i < MaxPiezas; ++i)
		{
			FEstadoPieza& E = Estado[i];
			UStaticMeshComponent* C = Componentes[i];
			if (!C->GetStaticMesh() || !C->IsVisible())
			{
				continue;
			}
			if (!E.bCae)
			{
				if (Reloj >= E.Retardo)
				{
					E.bCae = true;
					C->SetCollisionProfileName(TEXT("NoCollision")); // deja de sostener a quien estaba encima
				}
				else
				{
					bTodasAbajo = false;
					continue;
				}
			}
			E.Velocidad.Z -= Gravedad * DeltaTime;
			E.PosicionActual += E.Velocidad * DeltaTime;
			E.RotacionActual += FRotator(E.Giro.X, E.Giro.Y, E.Giro.Z) * DeltaTime;
			C->SetRelativeLocation(E.PosicionActual);
			C->SetRelativeRotation(E.RotacionActual);
			if (E.PosicionActual.Z < -ProfundidadCaida)
			{
				C->SetVisibility(false);
			}
			else
			{
				bTodasAbajo = false;
			}
		}
		if (bTodasAbajo)
		{
			Fase = EFase::Roto;
			ReinicioEn = 0.f;
		}
		break;
	}
	case EFase::Roto:
	{
		ReinicioEn += DeltaTime;
		if (TiempoRegreso > 0.f && ReinicioEn >= TiempoRegreso)
		{
			Restaurar();
		}
		break;
	}
	}
}
