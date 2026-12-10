#include "QuibarPeligroPesca.h"
#include "QuibarAudioSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "QuibarCriatura.h"
#include "QuibarNadador.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AQuibarPeligroPesca::AQuibarPeligroPesca()
{
	PrimaryActorTick.bCanEverTick = true;

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetBoxExtent(FVector(300.f, 300.f, 300.f));
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);
	Zona->SetHiddenInGame(true);

	static ConstructorHelpers::FClassFinder<UUserWidget> Panel(TEXT("/Game/Quibar/UI/Caida/WBP_QuibarAtrapado"));
	if (Panel.Succeeded())
	{
		ClasePanelPerdido = Panel.Class;
	}
}

void AQuibarPeligroPesca::BeginPlay()
{
	Super::BeginPlay();
	if (ObjetoPesca)
	{
		// La zona abarca el aparejo entero más el margen (el aparejo ya está montado cuando empieza el juego).
		FVector Centro, Extension;
		ObjetoPesca->GetActorBounds(false, Centro, Extension);
		Zona->SetWorldLocation(Centro);
		Zona->SetWorldRotation(FRotator::ZeroRotator);
		Zona->SetBoxExtent(Extension + FVector(Margen, Margen + 400.f, Margen));
		if (bZonaHastaSuperficie && Cast<AQuibarCriatura>(ObjetoPesca))
		{
			// Del fondo del anzuelo (más el margen) hasta un poco por encima de la superficie.
			const float ZBajo = Centro.Z - Extension.Z - Margen;
			const float ZAlto = ZSuperficie + 300.f;
			Zona->SetWorldLocation(FVector(Centro.X, Centro.Y, (ZBajo + ZAlto) * 0.5f));
			Zona->SetBoxExtent(FVector(Extension.X + Margen, Extension.Y + Margen + 400.f, (ZAlto - ZBajo) * 0.5f));
		}
	}
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarPeligroPesca::AlSolapar);
	CrearHilo();
}

void AQuibarPeligroPesca::CrearHilo()
{
	const AQuibarCriatura* Anzuelo = Cast<AQuibarCriatura>(ObjetoPesca);
	if (!bHiloAutomatico || !Anzuelo || !Anzuelo->Especie.ToString().Contains(TEXT("solo")))
	{
		return;
	}
	UStaticMesh* Cilindro = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cilindro)
	{
		return;
	}
	FVector Centro, Extension;
	ObjetoPesca->GetActorBounds(false, Centro, Extension);
	const float ZBase = Centro.Z + Extension.Z - 20.f; // solapa un poco con el cabo del modelo
	const float ZTope = ZSuperficie + 600.f;
	const float Largo = FMath::Max(ZTope - ZBase, 50.f);

	UStaticMeshComponent* Hilo = NewObject<UStaticMeshComponent>(this, TEXT("HiloAnzuelo"));
	Hilo->SetStaticMesh(Cilindro);
	Hilo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Hilo->SetCastShadow(false);
	if (Base)
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, this);
		Mid->SetVectorParameterValue(TEXT("Color"), ColorHilo);
		Hilo->SetMaterial(0, Mid);
	}
	Hilo->SetupAttachment(ObjetoPesca->GetRootComponent());
	Hilo->RegisterComponent();
	// El cilindro base mide 100 cm de alto y 100 de diámetro, centrado.
	Hilo->SetWorldScale3D(FVector(GrosorHilo / 100.f, GrosorHilo / 100.f, Largo / 100.f));
	Hilo->SetWorldRotation(FRotator::ZeroRotator);
	Hilo->SetWorldLocation(FVector(Centro.X + DesplazamientoHiloX, Centro.Y, ZBase + Largo * 0.5f));
}

void AQuibarPeligroPesca::AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Hit)
{
	AQuibarNadador* Nadador = Cast<AQuibarNadador>(Otro);
	if (!Nadador || Fase != EFase::Espera || Nadador->EstaAtrapado())
	{
		return;
	}
	Presa = Nadador;
	Fase = EFase::Agarrando;
	Tiempo = 0.f;
	SubidaGancho = 0.f;
	Nadador->Atrapar();
	InicioPresa = Nadador->GetActorLocation();

	// El gancho es el punto más bajo del aparejo, a la altura del plano del nadador.
	FVector Centro = Zona->GetComponentLocation();
	FVector Extension = FVector::ZeroVector;
	if (ObjetoPesca)
	{
		ObjetoPesca->GetActorBounds(false, Centro, Extension);
		InicioObjeto = ObjetoPesca->GetActorLocation();
	}
	PuntoGancho = FVector(Centro.X, InicioPresa.Y, Centro.Z - Extension.Z + 90.f);
	if (bZonaHastaSuperficie)
	{
		// Si toca el hilo, queda enganchado donde lo tocó (no baja hasta el anzuelo).
		// Se queda quieto donde tocó el hilo y el anzuelo sube hasta él (fase Alzando) antes de llevárselo.
		if (InicioPresa.Z > PuntoGancho.Z + 20.f)
		{
			SubidaGancho = InicioPresa.Z - PuntoGancho.Z;
			Fase = EFase::Alzando;
		}
		PuntoGancho.Z = FMath::Max(PuntoGancho.Z, InicioPresa.Z);
	}
	AlAgarrar(Nadador);
}

void AQuibarPeligroPesca::Tick(float Dt)
{
	Super::Tick(Dt);
	AQuibarNadador* N = Presa.Get();
	if (!N || Fase == EFase::Espera || Fase == EFase::Fin)
	{
		return;
	}
	Tiempo += Dt;
	if (Fase == EFase::Alzando)
	{
		// El nadador queda inmóvil y el anzuelo sube por el hilo hasta alcanzarlo.
		const float Duracion = FMath::Max(SubidaGancho / FMath::Max(VelocidadGancho, 1.f), 0.2f);
		const float A = FMath::Clamp(Tiempo / Duracion, 0.f, 1.f);
		N->SetActorLocation(InicioPresa);
		if (ObjetoPesca)
		{
			ObjetoPesca->SetActorLocation(InicioObjeto + FVector(0.f, 0.f, SubidaGancho * FMath::InterpEaseIn(0.f, 1.f, A, 1.5f)));
		}
		if (A >= 1.f)
		{
			InicioObjeto += FVector(0.f, 0.f, SubidaGancho);
			Fase = EFase::Agarrando;
			Tiempo = 0.f;
		}
		return;
	}
	if (Fase == EFase::Agarrando)
	{
		const float A = FMath::Clamp(Tiempo / DuracionAgarre, 0.f, 1.f);
		N->SetActorLocation(FMath::Lerp(InicioPresa, PuntoGancho, FMath::InterpEaseOut(0.f, 1.f, A, 2.f)));
		if (A >= 1.f)
		{
			Fase = EFase::Subiendo;
			Tiempo = 0.f;
		}
		return;
	}
	// Subiendo: aceleración suave; el aparejo y el nadador suben juntos, con un pequeño vaivén.
	const float A = FMath::Clamp(Tiempo / DuracionSubida, 0.f, 1.f);
	const float Subida = AlturaSubida * FMath::InterpEaseIn(0.f, 1.f, A, 2.f);
	const float Vaiven = 40.f * FMath::Sin(Tiempo * 6.f) * (1.f - A * 0.5f);
	const FVector Desplazamiento(Vaiven, 0.f, Subida);
	N->SetActorLocation(PuntoGancho + Desplazamiento);
	if (ObjetoPesca)
	{
		ObjetoPesca->SetActorLocation(InicioObjeto + Desplazamiento);
	}
	if (A >= 1.f)
	{
		Fase = EFase::Fin;
		GetWorldTimerManager().SetTimer(TimerPanel, this, &AQuibarPeligroPesca::MostrarPanel, FMath::Max(RetardoPanel, 0.01f), false);
	}
}

void AQuibarPeligroPesca::MostrarPanel()
{
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->DetenerMusica(0.5f);
		Audio->ReproducirSFX(EQuibarSonido::JingleCansado);
	}
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !ClasePanelPerdido)
	{
		return;
	}
	if (UUserWidget* Panel = CreateWidget<UUserWidget>(PC, ClasePanelPerdido))
	{
		Panel->AddToViewport(100);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Panel->TakeWidget());
		PC->SetInputMode(Modo);
		PC->bShowMouseCursor = true;
	}
}
