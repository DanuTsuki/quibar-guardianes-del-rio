#include "QuibarFinalNido.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarGIAcceso.h"
#include "QuibarLoica.h"
#include "QuibarPlayerController.h"
#include "QuibarPersonajeLibre.h"
#include "UObject/ConstructorHelpers.h"

AQuibarFinalNido::AQuibarFinalNido()
{
	PrimaryActorTick.bCanEverTick = true;

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetBoxExtent(FVector(1200.f, 80.f, 500.f));
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);

	PuntoNido = CreateDefaultSubobject<USceneComponent>(TEXT("PuntoNido"));
	PuntoNido->SetupAttachment(Zona);
	PuntoNido->SetRelativeLocation(PuntoNidoRelativo);

	Camara = CreateDefaultSubobject<UCameraComponent>(TEXT("Camara"));
	Camara->SetupAttachment(Zona);
	Camara->SetFieldOfView(60.f);

	Nido = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Nido"));
	Nido->SetupAttachment(PuntoNido);
	Nido->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Nido->SetCastShadow(false);
	Nido->SetVisibility(false);

	for (int32 i = 0; i < 3; ++i)
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/Final/SM_Nido%d.SM_Nido%d"), i + 1, i + 1);
		ConstructorHelpers::FObjectFinder<UStaticMesh> F(*Ruta);
		if (F.Succeeded())
		{
			MallaNido[i] = F.Object;
		}
	}
	ConstructorHelpers::FObjectFinder<UStaticMesh> FR(TEXT("/Game/Quibar/Meshes/SM_Ramita.SM_Ramita"));
	if (FR.Succeeded())
	{
		MallaRamita = FR.Object;
	}
}

void AQuibarFinalNido::BeginPlay()
{
	Super::BeginPlay();
	PuntoNido->SetRelativeLocationAndRotation(PuntoNidoRelativo, FRotator(0.f, GiroNido, 0.f));
	PuntoNido->SetRelativeScale3D(FVector(EscalaNido));
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarFinalNido::AlSolapar);

	// El ave espera escondida en el punto del nido (misma escala y giro que el nido).
	FActorSpawnParameters P;
	P.Owner = this;
	Loica = GetWorld()->SpawnActor<AQuibarLoica>(AQuibarLoica::StaticClass(), PuntoNido->GetComponentTransform(), P);
	if (Loica)
	{
		Loica->AttachToComponent(PuntoNido, FAttachmentTransformRules::KeepWorldTransform);
		Loica->Ocultar();
	}
	if (ForzarNido >= 1 && ForzarNido <= 3)
	{
		NidoElegido = ForzarNido;
		Fase = EFase::Nido;
		MostrarNido();
	}
}

void AQuibarFinalNido::AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
	int32 Indice, bool bBarrido, const FHitResult& Hit)
{
	const APawn* Peon = Cast<APawn>(Otro);
	if (Fase == EFase::Espera && Peon && Peon->IsPlayerControlled())
	{
		UObject* GI = UGameplayStatics::GetGameInstance(this);
		Empezar(QuibarGI::LeerInt(GI, TEXT("Elementos")));
	}
}

void AQuibarFinalNido::Empezar(int32 Ramitas)
{
	NidoElegido = Ramitas < UmbralNido2 ? 1 : (Ramitas > UmbralNido3 ? 3 : 2);
	Fase = EFase::Ramitas;
	Reloj = 0.f;

	// El jugador se detiene y la barra de progreso se completa.
	if (AQuibarPersonajeLibre* Jugador = Cast<AQuibarPersonajeLibre>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Origen = Jugador->GetActorLocation() + FVector(0.f, 0.f, 40.f);
		Jugador->BloquearControl(true);
	}
	else
	{
		Origen = GetActorLocation();
	}
	QuibarGI::EscribirBool(UGameplayStatics::GetGameInstance(this), TEXT("Meta"), true);

	// Las ramitas recogidas salen volando hacia el nido (se dibujan como mucho MaxRamitasVolando).
	const int32 N = FMath::Min(Ramitas, MaxRamitasVolando);
	for (int32 i = 0; i < N; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(MallaRamita);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(GetRootComponent());
		C->RegisterComponent();
		C->SetWorldLocation(Origen);
		C->SetWorldScale3D(FVector(1.2f));
		Volando.Add(C);
		Retardos.Add(FMath::FRandRange(0.f, DuracionRamitas * 0.45f));
	}
	if (N == 0)
	{
		MostrarNido();
	}
}

void AQuibarFinalNido::MostrarNido()
{
	Fase = EFase::Nido;
	Reloj = 0.f;
	bAveLlego = false;
	for (UStaticMeshComponent* C : Volando)
	{
		if (C) { C->DestroyComponent(); }
	}
	Volando.Reset();
	// Cámara cinemática: parte ya mirando al nido y el jugador la ve por una mezcla suave.
	{
		const FVector V(VistaCamaraM.X, -VistaCamaraM.Z, VistaCamaraM.Y);	// glTF -> Unreal
		const FVector Pos = PuntoNido->GetComponentTransform().TransformPosition(V * 50.f);
		const FVector Centro = PuntoNido->GetComponentLocation() + FVector(0.f, 0.f, 50.f * EscalaNido * 0.5f);
		Camara->SetWorldLocationAndRotation(Pos, (Centro - Pos).Rotation());
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetViewTargetWithBlend(this, MezclaCamara, VTBlend_EaseInOut, 2.f);
		}
	}
	Nido->SetStaticMesh(MallaNido[NidoElegido - 1]);
	Nido->SetRelativeScale3D(FVector::ZeroVector);
	Nido->SetVisibility(true);
	if (Loica)
	{
		Loica->AterrizajeZ = NidoElegido == 3 ? 0.42f : 0.04f;
		// El ave espera escondida a que el nido termine de aparecer; llega 0,5 s después (ver Tick).
		Loica->Ocultar();
	}
}

void AQuibarFinalNido::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Fase == EFase::Espera)
	{
		return;
	}
	Reloj += DeltaTime;

	if (Fase == EFase::Ramitas)
	{
		const FVector Destino = PuntoNido->GetComponentLocation() + FVector(0.f, 0.f, 60.f * EscalaNido);
		bool bTodasListas = true;
		for (int32 i = 0; i < Volando.Num(); ++i)
		{
			const float A = FMath::Clamp((Reloj - Retardos[i]) / (DuracionRamitas * 0.55f), 0.f, 1.f);
			if (A < 1.f) { bTodasListas = false; }
			FVector P = FMath::Lerp(Origen, Destino, A);
			P.Z += FMath::Sin(A * PI) * 350.f;	// arco
			Volando[i]->SetWorldLocation(P);
			Volando[i]->AddLocalRotation(FRotator(0.f, 540.f * DeltaTime, 360.f * DeltaTime));
			Volando[i]->SetVisibility(Reloj >= Retardos[i]);
		}
		if (bTodasListas)
		{
			MostrarNido();
		}
		return;
	}

	// Fase Nido: la cámara sigue al ave (mezcla entre el centro del nido y el ave para que no se salga de cuadro).
	if (Loica && Camara)
	{
		const FVector Centro = PuntoNido->GetComponentLocation() + FVector(0.f, 0.f, 50.f * EscalaNido * 0.5f);
		const FVector Objetivo = bAveLlego ? FMath::Lerp(Centro, Loica->PosicionAve(), 0.75f) : Centro;
		const FRotator Deseada = (Objetivo - Camara->GetComponentLocation()).Rotation();
		Camara->SetWorldRotation(FMath::RInterpTo(Camara->GetComponentRotation(), Deseada, DeltaTime, 6.f));
	}

	// Como en los demás niveles del kiosco: tras la escena final se vuelve al selector de niveles.
	if (SegundosAntesDeVolver > 0.f && !bVolvio && Reloj >= SegundosAntesDeVolver && ForzarNido == 0)
	{
		bVolvio = true;
		if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			QPC->VolverAlSelector(true);
		}
	}

	// Crece con un pequeño rebote y, medio segundo después, llega el ave.
	const float A = FMath::Clamp(Reloj / 0.5f, 0.f, 1.f);
	const float Rebote = 1.f + 0.15f * FMath::Sin(A * PI);
	Nido->SetRelativeScale3D(FVector(A * Rebote));
	if (Loica && Reloj >= 0.5f && !bAveLlego)
	{
		bAveLlego = true;
		Loica->Reproducir(NidoElegido == 1 ? EQuibarEscenaLoica::Llorar : NidoElegido == 2 ? EQuibarEscenaLoica::Pulgar : EQuibarEscenaLoica::Bailar, true);
	}
}
