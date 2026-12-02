#include "QuibarNadoGameMode.h"
#include "QuibarPuntaje.h"

#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarCansadoWidget.h"
#include "QuibarFinalWidget.h"
#include "QuibarFlechaGuia.h"
#include "QuibarFinNivel2Widget.h"
#include "QuibarSaveGame.h"
#include "QuibarTuboPortal.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "QuibarGIAcceso.h"
#include "QuibarNadador.h"
#include "QuibarPlayerController.h"
#include "QuibarSelectorController.h"
#include "TimerManager.h"

AQuibarNadoGameMode::AQuibarNadoGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AQuibarNadador::StaticClass();
	PlayerControllerClass = AQuibarPlayerController::StaticClass();

	ClasePanelCansado = UQuibarCansadoWidget::StaticClass();	// respaldo simple si falta el Widget Blueprint bonito
	static ConstructorHelpers::FClassFinder<UUserWidget> PanelCansado(TEXT("/Game/Quibar/UI/Caida/WBP_QuibarCansado"));
	if (PanelCansado.Succeeded())
	{
		ClasePanelCansado = PanelCansado.Class;
	}
	ClasePanelFinal = UQuibarFinNivel2Widget::StaticClass();	// antes UQuibarFinalWidget (mensaje simple)
	// Si existe el Widget Blueprint editable WBP_FinNivel2 (hijo de UQuibarFinNivel2Widget), se usa ese diseño.
	static ConstructorHelpers::FClassFinder<UQuibarFinNivelWidget> PanelFin(TEXT("/Game/Quibar/UI/WBP_FinNivel2"));
	if (PanelFin.Succeeded())
	{
		ClasePanelFinal = PanelFin.Class;
	}

	static ConstructorHelpers::FClassFinder<UUserWidget> Panel(TEXT("/Game/Quibar/UI/Caida/WBP_QuibarCaida"));
	if (Panel.Succeeded())
	{
		ClasePanelPerdido = Panel.Class;
	}
}

void AQuibarNadoGameMode::BeginPlay()
{
	Super::BeginPlay();
	TiempoLimite *= AQuibarSelectorController::FactorTiempo(); // dificultad elegida en el selector
	// El Game Instance sobrevive al cambio de nivel: la partida del nivel 2 empieza limpia.
	if (UObject* GI = UGameplayStatics::GetGameInstance(this))
	{
		QuibarGI::EscribirInt(GI, TEXT("VidasMax"), Vidas);
		QuibarGI::EscribirInt(GI, TEXT("Vidas"), Vidas);
		QuibarGI::EscribirFloat(GI, TEXT("TiempoLimite"), TiempoLimite);
		QuibarGI::EscribirFloat(GI, TEXT("TiempoRestante"), TiempoLimite);
		QuibarGI::EscribirInt(GI, TEXT("Elementos"), 0);
		QuibarGI::EscribirInt(GI, TEXT("Basura"), 0);
		QuibarGI::EscribirBool(GI, TEXT("Meta"), false);
		QuibarGI::EscribirBool(GI, TEXT("Agotado"), false);
	}
	Restante = TiempoLimite;
	bAgotado = false;
	bTerminado = false;

	// Flecha sobre Quíbar que apunta al pez atrapado (el pez es chico y de lejos no se entiende el objetivo).
	if (bFlechaGuia)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AQuibarFlechaGuia>(AQuibarFlechaGuia::StaticClass(), FTransform::Identity, Params);
	}
}

AActor* AQuibarNadoGameMode::ObtenerMeta()
{
	if (!bBuscoMeta)
	{
		bBuscoMeta = true;
		TArray<AActor*> Marcados;
		UGameplayStatics::GetAllActorsWithTag(this, EtiquetaMeta, Marcados);
		Meta = Marcados.IsEmpty() ? nullptr : Marcados[0];
	}
	return Meta;
}

void AQuibarNadoGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
#if !UE_BUILD_SHIPPING
	// DEBUG (temporal, quitar antes de entregar): la tecla P lleva al nadador a la tercera zona.
	if (const APlayerController* PCDebug = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PCDebug->WasInputKeyJustPressed(EKeys::P))
		{
			IrATerceraZona();
		}
	}
#endif
	if (bAgotado || bTerminado)
	{
		return;
	}
	const AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Nadador || Nadador->EstaAtrapado())
	{
		return;
	}
	Restante = FMath::Max(0.f, Restante - DeltaTime);
	QuibarGI::EscribirFloat(UGameplayStatics::GetGameInstance(this), TEXT("TiempoRestante"), Restante);
	if (Restante <= 0.f)
	{
		Agotarse(true);
	}
}

void AQuibarNadoGameMode::IrATerceraZona()
{
	AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Nadador || bAgotado || bTerminado)
	{
		return;
	}
	// Destino: el de un tubo cuyo destino está en el agua y más allá de la sala (x > 0), o el punto conocido de lvl2.
	FVector Destino(5200.f, 0.f, -300.f);
	for (TActorIterator<AQuibarTuboPortal> It(GetWorld()); It; ++It)
	{
		if (It->Destino && !It->bDestinoEnTierra && It->Destino->GetActorLocation().X > 0.f)
		{
			Destino = It->Destino->GetActorLocation();
			break;
		}
	}
	Nadador->TeletransportarA(Destino, false);
}

void AQuibarNadoGameMode::TerminarNivel()
{
	if (bAgotado || bTerminado)
	{
		return;
	}
	bTerminado = true;
	QuibarGI::EscribirBool(UGameplayStatics::GetGameInstance(this), TEXT("Meta"), true);
}

void AQuibarNadoGameMode::MostrarPanelFinal()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !ClasePanelFinal)
	{
		return;
	}
	UUserWidget* Panel = CreateWidget<UUserWidget>(PC, ClasePanelFinal);
	if (!Panel)
	{
		return;
	}
	Panel->AddToViewport(100);
	if (UQuibarFinNivelWidget* Fin = Cast<UQuibarFinNivelWidget>(Panel))
	{
		// Mismo resumen que el nivel 1: puntos por objetos recogidos y por el tiempo que sobró, y puesto en la tabla.
		UObject* GI = UGameplayStatics::GetGameInstance(this);
		FQuibarResumenFin R;
		R.Latas = QuibarGI::LeerInt(GI, TEXT("Basura"));
		R.PuntosLatas = R.Latas * PuntosPorVaso;
		R.TiempoSegundos = FMath::Max(0.f, TiempoLimite - Restante);
		QuibarPuntaje::Completar(R, TiempoReferencia, PuntosPorSegundoSobrante);

		FRecordData Dato;
		Dato.TiempoSegundos = R.TiempoSegundos;
		Dato.Basura = R.Latas;
		Dato.Puntos = R.Total;
		if (!AQuibarSelectorController::NombreJugador.IsEmpty()) { Dato.Nombre = AQuibarSelectorController::NombreJugador; }
		Dato.Dificultad = R.Dificultad;
		Dato.Nivel = UGameplayStatics::GetCurrentLevelName(this, true);
		Dato.Fecha = FDateTime::Now();
		R.Posicion = UQuibarSaveGame::GuardarRecord(Dato);
		Fin->MostrarResumen(R);
		PC->bShowMouseCursor = false;
		return;
	}
	FInputModeUIOnly Modo;
	Modo.SetWidgetToFocus(Panel->TakeWidget());
	PC->SetInputMode(Modo);
	PC->bShowMouseCursor = false;
}

void AQuibarNadoGameMode::QuitarVida()
{
	if (bAgotado || bTerminado)
	{
		return;
	}
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	const int32 Quedan = FMath::Max(0, QuibarGI::LeerInt(GI, TEXT("Vidas"), Vidas) - 1);
	QuibarGI::EscribirInt(GI, TEXT("Vidas"), Quedan);
	if (Quedan == 0)
	{
		Agotarse();
	}
}

void AQuibarNadoGameMode::Agotarse(bool bPorTiempo)
{
	if (bAgotado)
	{
		return;
	}
	bAgotado = true;
	bAgotadoPorTiempo = bPorTiempo;
	QuibarGI::EscribirBool(UGameplayStatics::GetGameInstance(this), TEXT("Agotado"), true);
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Nadador->SetControlActivo(false);
	}
	GetWorldTimerManager().SetTimer(TemporizadorPanel, this, &AQuibarNadoGameMode::MostrarPanel, RetardoPanel, false);
}

void AQuibarNadoGameMode::MostrarPanel()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const TSubclassOf<UUserWidget> Clase = (bAgotadoPorTiempo && ClasePanelCansado) ? ClasePanelCansado : ClasePanelPerdido;
	if (!PC || !Clase)
	{
		return;
	}
	if (UUserWidget* Panel = CreateWidget<UUserWidget>(PC, Clase))
	{
		Panel->AddToViewport(100);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Panel->TakeWidget());
		PC->SetInputMode(Modo);
		PC->bShowMouseCursor = true;
	}
}
