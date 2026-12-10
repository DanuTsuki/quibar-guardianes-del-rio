#include "QuibarTuboPortal.h"
#include "QuibarAudioSubsystem.h"

#include "QuibarFundidoWidget.h"
#include "QuibarNadador.h"
#include "QuibarRedRescate.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

AQuibarTuboPortal::AQuibarTuboPortal()
{
	PrimaryActorTick.bCanEverTick = false;
	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);
	Zona->SetHiddenInGame(true);
	Zona->ShapeColor = FColor(255, 160, 40);
	Zona->SetBoxExtent(ExtensionZona);

	Bloqueo = CreateDefaultSubobject<UBoxComponent>(TEXT("Bloqueo"));
	Bloqueo->SetupAttachment(Zona);
	Bloqueo->SetHiddenInGame(true);
	Bloqueo->ShapeColor = FColor(230, 60, 60);
	Bloqueo->SetCollisionProfileName(TEXT("NoCollision"));
}

void AQuibarTuboPortal::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Zona->SetBoxExtent(ExtensionZona);
	Bloqueo->SetRelativeLocation(PosicionBloqueo);
	Bloqueo->SetBoxExtent(ExtensionBloqueo);
	Zona->OnComponentBeginOverlap.RemoveDynamic(this, &AQuibarTuboPortal::AlEntrar);
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarTuboPortal::AlEntrar);
}

void AQuibarTuboPortal::BeginPlay()
{
	Super::BeginPlay();
	bAbierto = true;
	Bloqueo->SetCollisionProfileName(TEXT("NoCollision"));
	if (RedRequerida && !RedRequerida->EstaLiberado())
	{
		// Tapado hasta que el pez quede libre.
		bAbierto = false;
		Bloqueo->SetCollisionProfileName(TEXT("BlockAll"));
		RedRequerida->OnPezLiberado.AddDynamic(this, &AQuibarTuboPortal::AlLiberarse);
	}
}

void AQuibarTuboPortal::AlLiberarse()
{
	// La red se corta con la animación del nadador (SecuenciaRescate): se espera a que termine la celebración.
	GetWorldTimerManager().SetTimer(Temporizador, this, &AQuibarTuboPortal::Abrir, FMath::Max(EsperaTrasRescate, 0.01f), false);
}

void AQuibarTuboPortal::Abrir()
{
	bAbierto = true;
	Bloqueo->SetCollisionProfileName(TEXT("NoCollision"));
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr))
	{
		Nadador->ReanudarTrasRescate();
	}
}

void AQuibarTuboPortal::AlEntrar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp, int32 Indice, bool bBarrido, const FHitResult& Resultado)
{
	AQuibarNadador* Nadador = Cast<AQuibarNadador>(Otro);
	if (!Nadador || !bAbierto || bEnCurso || !Destino || !Nadador->bControlActivo || Nadador->PortalEnEnfriamiento())
	{
		return;
	}
	APlayerController* PC = Cast<APlayerController>(Nadador->GetController());
	if (!PC)
	{
		return;
	}
	bEnCurso = true;
	Viajero = Nadador;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Succion);
	}
	Nadador->SetControlActivo(false);
	Nadador->GetMovementComponent()->StopMovementImmediately();

	if (!Fundido)
	{
		Fundido = CreateWidget<UQuibarFundidoWidget>(PC, UQuibarFundidoWidget::StaticClass());
		if (Fundido)
		{
			Fundido->AddToViewport(200);
		}
	}
	if (Fundido)
	{
		Fundido->SetMensaje(bMostrarCargando ? Mensaje : FText::GetEmpty());
		Fundido->SetMostrarCargando(bMostrarCargando);
		if (bMostrarCargando)
		{
			Fundido->NuevoDato(DuracionCarga); // pantalla de carga con dato curioso y foto; la barra dura lo mismo que la carga
		}
	}

	if (PuntoEntrada)
	{
		// Entrada automática: nada solo hasta dentro del tubo y el fundido llega al negro justo al terminar.
		const FVector Meta = PuntoEntrada->GetActorLocation();
		const float Duracion = FMath::Max(FVector::Dist(Nadador->GetActorLocation(), Meta) / FMath::Max(VelocidadGuia, 1.f), DuracionFundido + 0.05f);
		Nadador->GuiarHacia(Meta, Duracion);
		GetWorldTimerManager().SetTimer(Temporizador, this, &AQuibarTuboPortal::PasoFundido, FMath::Max(Duracion - DuracionFundido, 0.01f), false);
	}
	else
	{
		PasoFundido();
	}
}

void AQuibarTuboPortal::PasoFundido()
{
	if (Fundido)
	{
		Fundido->IrANegro(DuracionFundido);
	}
	GetWorldTimerManager().SetTimer(Temporizador, this, &AQuibarTuboPortal::CambiarZona, DuracionFundido + (PuntoEntrada ? 0.f : 0.1f), false);
}

void AQuibarTuboPortal::CambiarZona()
{
	if (Viajero && Destino)
	{
		Viajero->TeletransportarA(Destino->GetActorLocation(), bDestinoEnTierra);
	}
	if (Fundido && DuracionCarga > 0.f)
	{
		// Se queda en negro mostrando "Cargando..." y luego se abre.
		GetWorldTimerManager().SetTimer(Temporizador, this, &AQuibarTuboPortal::TerminarCambio, DuracionCarga, false);
	}
	else
	{
		TerminarCambio();
	}
}

void AQuibarTuboPortal::TerminarCambio()
{
	if (Fundido)
	{
		Fundido->IrATransparente(DuracionFundido);
	}
	if (Viajero)
	{
		Viajero->SetControlActivo(true);
	}
	Viajero = nullptr;
	bEnCurso = false;
}
