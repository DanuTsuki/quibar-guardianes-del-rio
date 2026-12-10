#include "QuibarMetaFinal.h"
#include "QuibarPuntaje.h"
#include "QuibarAudioSubsystem.h"
#include "QuibarAnimadorTierra.h"
#include "QuibarFinNivelWidget.h"
#include "QuibarGIAcceso.h"
#include "QuibarPlayerController.h"
#include "QuibarSaveGame.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AQuibarMetaFinal::AQuibarMetaFinal()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);

	// Misma zona que tenía BP_TarroBasura (relativa al tarro).
	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	Zona->SetupAttachment(Raiz);
	Zona->SetBoxExtent(FVector(350.f, 80.f, 350.f));
	Zona->SetRelativeLocation(FVector(-350.f, 300.f, 190.f));
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Lata(TEXT("/Game/Quibar/Meshes/SM_LataBebida.SM_LataBebida"));
	if (Lata.Succeeded())
	{
		MallaLata = Lata.Object;
	}
	ClaseWidget = UQuibarFinNivelWidget::StaticClass();
}

FVector AQuibarMetaFinal::UbicacionZona() const
{
	return Zona ? Zona->GetComponentLocation() : GetActorLocation();
}

void AQuibarMetaFinal::BeginPlay()
{
	Super::BeginPlay();
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarMetaFinal::AlSolapar);
	if (TarroVisual)
	{
		EscalaBaseTarro = TarroVisual->GetActorScale3D();
	}
}

void AQuibarMetaFinal::AlSolapar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
	int32 Indice, bool bBarrido, const FHitResult& Hit)
{
	APawn* Pawn = Cast<APawn>(Otro);
	if (!bIniciada && Pawn && Pawn->IsPlayerControlled())
	{
		Iniciar(Pawn);
	}
}

void AQuibarMetaFinal::Iniciar(APawn* InCorredor)
{
	bIniciada = true;
	Corredor = InCorredor;

	// Detiene al corredor y marca la meta (lo hace el Blueprint existente).
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	QuibarGI::Llamar(InCorredor, TEXT("LlegarMeta"));
	QuibarGI::EscribirBool(GI, TEXT("Meta"), true);

	Latas = QuibarGI::LeerInt(GI, TEXT("Basura"));
	Pinas = QuibarGI::LeerInt(GI, TEXT("Elementos"));
	TiempoLimite = QuibarGI::LeerFloat(GI, TEXT("TiempoLimite"));
	TiempoRestante = QuibarGI::LeerFloat(GI, TEXT("TiempoRestante"));

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(PC))
	{
		QPC->SetInactividadActiva(false);	// el resumen tiene su propia espera
	}

	if (PC)
	{
		TSubclassOf<UQuibarFinNivelWidget> Clase = ClaseWidget ? ClaseWidget : TSubclassOf<UQuibarFinNivelWidget>(UQuibarFinNivelWidget::StaticClass());
		UQuibarFinNivelWidget* W = CreateWidget<UQuibarFinNivelWidget>(PC, Clase);
		if (W)
		{
			W->NivelSiguiente = NivelSiguiente;
			W->NivelInicio = NivelInicio;
			W->AddToViewport(150);
			W->Configurar(Latas, PuntosPorLata);
			Widget = W;
		}
	}

	PorLanzar = Latas;
	Intervalo = Latas > 0 ? FMath::Clamp(DuracionMaxLanzamiento / Latas, 0.12f, 0.5f) : 0.f;
	Reloj = 0.f;
	ProximoLanzamiento = 0.8f;
	EsperaFinal = 0.f;
}

void AQuibarMetaFinal::Lanzar()
{
	APawn* Runner = Corredor.Get();
	if (!Runner)
	{
		return;
	}

	if (UQuibarAnimadorTierra* Animador = Runner->FindComponentByClass<UQuibarAnimadorTierra>())
	{
		Animador->Lanzar();
	}
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::TiroBasura);
	}

	FVuelo V;
	V.Inicio = Runner->GetActorLocation() + FVector(FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-20.f, 20.f), 70.f);
	V.Fin = GetActorTransform().TransformPosition(OffsetBoca) + FVector(FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-14.f, 14.f), 0.f);
	V.Giro = FRotator(FMath::FRandRange(360.f, 900.f), FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f));

	if (MallaLata)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(MallaLata);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->RegisterComponent();
		C->SetWorldScale3D(FVector(EscalaLata));
		C->SetWorldLocation(V.Inicio);
		V.Lata = C;
	}
	Vuelos.Add(V);
}

void AQuibarMetaFinal::Aterrizar(const FVuelo& Vuelo)
{
	if (UStaticMeshComponent* C = Vuelo.Lata.Get())
	{
		C->DestroyComponent();
	}
	++Aterrizadas;
	Pulso = 1.f;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::BasuraEnTarro);
	}
	if (UQuibarFinNivelWidget* W = Widget.Get())
	{
		W->SumarLata();
	}
}

void AQuibarMetaFinal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bIniciada)
	{
#if !UE_BUILD_SHIPPING
		if (bTeclaPrueba)
		{
			const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
			if (PC && PC->WasInputKeyJustPressed(TeclaPrueba))
			{
				SaltarAlFinal();
			}
		}
#endif
		return;
	}

	Reloj += DeltaTime;
	while (PorLanzar > 0 && Reloj >= ProximoLanzamiento)
	{
		Lanzar();
		--PorLanzar;
		ProximoLanzamiento += Intervalo;
	}

	// Vuelo en arco: recta de inicio a fin más una parábola de altura AlturaArco.
	for (int32 i = Vuelos.Num() - 1; i >= 0; --i)
	{
		FVuelo& V = Vuelos[i];
		V.Edad += DeltaTime;
		const float A = FMath::Clamp(V.Edad / DuracionVuelo, 0.f, 1.f);
		if (UStaticMeshComponent* C = V.Lata.Get())
		{
			const FVector Pos = FMath::Lerp(V.Inicio, V.Fin, A) + FVector(0.f, 0.f, AlturaArco * 4.f * A * (1.f - A));
			C->SetWorldLocation(Pos);
			C->AddWorldRotation(V.Giro * DeltaTime);
		}
		if (A >= 1.f)
		{
			Aterrizar(V);
			Vuelos.RemoveAtSwap(i);
		}
	}

	// El tarro da un salto al recibir cada lata.
	if (TarroVisual)
	{
		Pulso = FMath::Max(0.f, Pulso - DeltaTime * 5.f);
		TarroVisual->SetActorScale3D(EscalaBaseTarro * (1.f + 0.12f * Pulso));
	}

	if (!bResumenMostrado && PorLanzar == 0 && Vuelos.Num() == 0)
	{
		EsperaFinal += DeltaTime;
		if (EsperaFinal >= 0.9f)
		{
			MostrarResumen();
		}
	}
}

void AQuibarMetaFinal::SaltarAlFinal()
{
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn)
	{
		return;
	}
	if (bDatosDePrueba)
	{
		UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
		if (QuibarGI::LeerInt(GI, TEXT("Basura")) == 0) { QuibarGI::EscribirInt(GI, TEXT("Basura"), 8); }
		if (QuibarGI::LeerInt(GI, TEXT("Elementos")) == 0) { QuibarGI::EscribirInt(GI, TEXT("Elementos"), 12); }
	}
	// Zona de la meta, desplazada hacia atrás en el camino (el camino va en -Y, así que atrás es +Y).
	FVector Destino = Zona->GetComponentLocation() + FVector(0.f, DistanciaPrueba, 0.f);
	Destino.Z -= 90.f;
	Pawn->TeleportTo(Destino, FRotator(0.f, -90.f, 0.f));
}

void AQuibarMetaFinal::MostrarResumen()
{
	bResumenMostrado = true;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->DetenerMusica(0.4f);
		Audio->ReproducirSFX(EQuibarSonido::JingleVictoria);
		Audio->ReproducirSFX(EQuibarSonido::Aplausos);
	}

	if (APawn* Runner = Corredor.Get())
	{
		if (UQuibarAnimadorTierra* Animador = Runner->FindComponentByClass<UQuibarAnimadorTierra>())
		{
			Animador->Celebrar();
		}
	}

	FQuibarResumenFin R;
	R.TiempoSegundos = FMath::Max(0.f, TiempoLimite - TiempoRestante);
	R.Pinas = Pinas;
	R.Latas = Latas;
	R.PuntosPinas = Pinas * PuntosPorPina;
	R.PuntosLatas = Latas * PuntosPorLata;
	QuibarPuntaje::Completar(R, TiempoReferencia, PuntosPorSegundoSobrante);

	FRecordData Dato;
	Dato.TiempoSegundos = R.TiempoSegundos;
	Dato.Pinas = Pinas;
	Dato.Basura = Latas;
	Dato.Puntos = R.Total;
	if (!AQuibarSelectorController::NombreJugador.IsEmpty()) { Dato.Nombre = AQuibarSelectorController::NombreJugador; }
	Dato.Dificultad = R.Dificultad;
	Dato.Nivel = UGameplayStatics::GetCurrentLevelName(this, true);
	Dato.Fecha = FDateTime::Now();
	R.Posicion = UQuibarSaveGame::GuardarRecord(Dato);

	if (UQuibarFinNivelWidget* W = Widget.Get())
	{
		W->MostrarResumen(R);
	}
}
