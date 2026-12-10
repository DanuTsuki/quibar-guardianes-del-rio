#include "QuibarZonaLiberacion.h"
#include "QuibarAudioSubsystem.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarCriatura.h"
#include "QuibarPezEsqueletico.h"
#include "QuibarNadador.h"
#include "QuibarNadoGameMode.h"
#include "QuibarRedRescate.h"
#include "TimerManager.h"

AQuibarZonaLiberacion::AQuibarZonaLiberacion()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("MetaNivel"));

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zona->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zona->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Zona->SetBoxExtent(Extension);

	Brillo = CreateDefaultSubobject<UPointLightComponent>(TEXT("Brillo"));
	Brillo->SetupAttachment(Zona);
	Brillo->SetCastShadows(false);
	Brillo->SetAttenuationRadius(1800.f);
	Brillo->SetIntensity(IntensidadBrillo);
	Brillo->SetLightColor(ColorBrillo);
}

void AQuibarZonaLiberacion::BeginPlay()
{
	Super::BeginPlay();
	if (!Red)
	{
		for (TActorIterator<AQuibarRedRescate> It(GetWorld()); It; ++It)
		{
			Red = *It;
			break;
		}
	}
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarZonaLiberacion::AlEntrarZona);
	Zona->OnComponentEndOverlap.AddDynamic(this, &AQuibarZonaLiberacion::AlSalirZona);
}

void AQuibarZonaLiberacion::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Zona->SetBoxExtent(Extension);
	Brillo->SetLightColor(ColorBrillo);
	Brillo->SetIntensity(IntensidadBrillo);
}

void AQuibarZonaLiberacion::AlEntrarZona(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bCompleta)
	{
		return;
	}
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(OtherActor))
	{
		NadadorEnZona = Nadador;
		IntentarCompletar(Nadador);
	}
}

void AQuibarZonaLiberacion::AlSalirZona(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (NadadorEnZona.Get() == OtherActor)
	{
		NadadorEnZona.Reset();
	}
}

void AQuibarZonaLiberacion::IntentarCompletar(AQuibarNadador* Nadador)
{
	if (bCompleta || !Nadador || Nadador->EstaAtrapado())
	{
		return;
	}
	if (!Red || !Red->EstaLiberado())
	{
		return;
	}
	AQuibarNadoGameMode* Partida = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>();
	if (Partida && (Partida->EstaAgotado() || Partida->EstaTerminado()))
	{
		return;
	}

	bCompleta = true;
	NadadorEnZona.Reset();
	SetActorTickEnabled(false);

	if (Partida)
	{
		Partida->TerminarNivel();
	}
	Red->SoltarPez();
	// La familia del pez rescatado lo recibe bailando.
	for (TActorIterator<AQuibarCriatura> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(EtiquetaFamilia))
		{
			It->Bailar();
		}
	}
	for (TActorIterator<AQuibarPezEsqueletico> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(EtiquetaFamilia))
		{
			It->Bailar();
		}
	}
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->DetenerMusica(0.6f);
		Audio->ReproducirSFX(EQuibarSonido::JingleVictoria);
		Audio->ReproducirSFX(EQuibarSonido::Aplausos);
	}
	Nadador->Celebrar();
	Brillo->SetIntensity(IntensidadBrillo * 2.5f);
	GetWorldTimerManager().SetTimer(TemporizadorPanel, this, &AQuibarZonaLiberacion::MostrarPanel, RetardoPanel, false);
}

void AQuibarZonaLiberacion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Mundo = GetWorld();
	if (!Mundo || !Mundo->IsGameWorld())
	{
		return;
	}
	if (bCompleta)
	{
		SetActorTickEnabled(false);
		return;
	}
	// Latido suave del agua: invita a llegar, sin parecer una línea de meta.
	Brillo->SetIntensity(IntensidadBrillo * (1.f + 0.3f * FMath::Sin(Mundo->GetTimeSeconds() * 2.2f)));

	if (AQuibarNadador* Nadador = NadadorEnZona.Get())
	{
		IntentarCompletar(Nadador);
	}
}

void AQuibarZonaLiberacion::MostrarPanel()
{
	if (AQuibarNadoGameMode* Partida = GetWorld()->GetAuthGameMode<AQuibarNadoGameMode>())
	{
		Partida->MostrarPanelFinal();
	}
}
