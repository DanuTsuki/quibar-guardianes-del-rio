#include "QuibarFinalNido.h"
#include "QuibarAudioSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarFinNivel3Widget.h"
#include "QuibarGIAcceso.h"
#include "QuibarHudWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "QuibarLoica.h"
#include "QuibarPlayerController.h"
#include "QuibarPersonajeLibre.h"
#include "QuibarPuntaje.h"
#include "QuibarSaveGame.h"
#include "Blueprint/UserWidget.h"
#include "CollisionQueryParams.h"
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

	PuntoBaile = CreateDefaultSubobject<USceneComponent>(TEXT("PuntoBaile"));
	PuntoBaile->SetupAttachment(Zona);
	PuntoBaile->SetRelativeLocation(PuntoBaileRelativo);

	ClasePanelFinal = UQuibarFinNivel3Widget::StaticClass();
	// Si existe el Widget Blueprint editable WBP_FinNivel3 (hijo de UQuibarFinNivel3Widget), se usa ese diseño.
	static ConstructorHelpers::FClassFinder<UQuibarFinNivelWidget> PanelFin(TEXT("/Game/Quibar/UI/WBP_FinNivel3"));
	if (PanelFin.Succeeded())
	{
		ClasePanelFinal = PanelFin.Class;
	}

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
	PuntoBaile->SetRelativeLocationAndRotation(PuntoBaileRelativo, FRotator(0.f, GiroNido, 0.f));
	PuntoBaile->SetRelativeScale3D(FVector(EscalaNido));
	if (bApoyarEnSuelo)
	{
		ApoyarEnSuelo(PuntoNido);
		ApoyarEnSuelo(PuntoBaile);
	}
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
	RamitasSonadas = 0;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->DetenerMusica(1.f);
	}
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
	GuardarRecord(Ramitas);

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

void AQuibarFinalNido::GuardarRecord(int32 Ramitas)
{
	// Igual que los niveles 1 (AQuibarMetaFinal) y 2 (AQuibarNadoGameMode): el apodo de 3 letras de la sesión queda en la tabla.
	UObject* GI = UGameplayStatics::GetGameInstance(this);
	FQuibarResumenFin& R = Resumen;
	R = FQuibarResumenFin();
	R.TiempoSegundos = FMath::Max(0.f, QuibarGI::LeerFloat(GI, TEXT("TiempoLimite")) - QuibarGI::LeerFloat(GI, TEXT("TiempoRestante")));
	// Las ramitas van en la fila de objetos que sí muestra el resumen del nivel 3 (Latas; la de piñas está oculta, UsaFilaPinas = false).
	R.Latas = Ramitas;
	R.PuntosLatas = Ramitas * PuntosPorRamita;
	QuibarPuntaje::Completar(R, TiempoReferencia, PuntosPorSegundoSobrante);

	FRecordData Dato;
	Dato.TiempoSegundos = R.TiempoSegundos;
	Dato.Pinas = Ramitas;
	Dato.Puntos = R.Total;
	if (!AQuibarSelectorController::NombreJugador.IsEmpty()) { Dato.Nombre = AQuibarSelectorController::NombreJugador; }
	Dato.Dificultad = R.Dificultad;
	Dato.Nivel = UGameplayStatics::GetCurrentLevelName(this, true);
	Dato.Fecha = FDateTime::Now();
	if (ForzarNido == 0)	// la prueba de la escena final no ensucia la tabla
	{
		R.Posicion = UQuibarSaveGame::GuardarRecord(Dato);
	}
}

void AQuibarFinalNido::ApoyarEnSuelo(USceneComponent* Punto)
{
	if (!Punto || !GetWorld())
	{
		return;
	}
	const FVector P = Punto->GetComponentLocation();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(QuibarNidoSuelo), true, this);
	if (Loica) { Q.AddIgnoredActor(Loica); }
	if (APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0)) { Q.AddIgnoredActor(Jugador); }
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0.f, 0.f, 300.f), P - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Q))
	{
		Punto->SetWorldLocation(Hit.ImpactPoint);
	}
}

FVector AQuibarFinalNido::CentroEscena() const
{
	const FVector Base = BailaFuera()
		? (PuntoNido->GetComponentLocation() + PuntoBaile->GetComponentLocation()) * 0.5f
		: PuntoNido->GetComponentLocation();
	return Base + FVector(0.f, 0.f, 50.f * EscalaNido * 0.5f);
}

void AQuibarFinalNido::EmpezarPanorama()
{
	bPanorama = true;
	RelojPanorama = 0.f;
	PanoInicioPos = Camara->GetComponentLocation();
	PanoInicioRot = Camara->GetComponentRotation();
	PanoInicioFOV = Camara->FieldOfView;
	// Foco fijo (no sigue el baile, para que la toma no tiemble): entre Quíbar y la Loica.
	PanoFoco = GetActorLocation();
	const APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Jugador && Loica) { PanoFoco = (Jugador->GetActorLocation() + Loica->PosicionAve()) * 0.5f; }
	else if (Loica) { PanoFoco = Loica->PosicionAve(); }
	// Sin HUD durante la toma (el resumen también lo esconde).
	TArray<UUserWidget*> Huds;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Huds, UQuibarHudWidget::StaticClass(), true);
	for (UUserWidget* W : Huds)
	{
		if (UQuibarHudWidget* Hud = Cast<UQuibarHudWidget>(W)) { Hud->SetOculto(true); }
	}
}

void AQuibarFinalNido::MostrarPanelFinal()
{
	bPanelMostrado = true;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !ClasePanelFinal)
	{
		return;
	}
	UQuibarFinNivelWidget* W = CreateWidget<UQuibarFinNivelWidget>(PC, ClasePanelFinal);
	if (!W)
	{
		return;
	}
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(PC))
	{
		QPC->SetInactividadActiva(false);	// el resumen tiene su propia espera antes de volver al selector
	}
	bVolvio = true;	// ya no vuelve solo tras SegundosAntesDeVolver: lo hace el resumen
	W->AddToViewport(150);
	W->MostrarResumen(Resumen);
	PC->bShowMouseCursor = false;
}

void AQuibarFinalNido::MostrarNido()
{
	Fase = EFase::Nido;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::NidoArmar);
	}
	Reloj = 0.f;
	bAveLlego = false;
	for (UStaticMeshComponent* C : Volando)
	{
		if (C) { C->DestroyComponent(); }
	}
	Volando.Reset();
	// Durante la escena (baile + cinemática) el jugador no toca nada: que la inactividad no lo mande al selector a mitad.
	// Si no llega a aparecer el resumen, el respaldo `SegundosAntesDeVolver` vuelve igual.
	if (AQuibarPlayerController* QPC = Cast<AQuibarPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		QPC->SetInactividadActiva(false);
	}
	// Cámara cinemática: parte ya mirando al nido y el jugador la ve por una mezcla suave.
	{
		const FVector V(VistaCamaraM.X, -VistaCamaraM.Z, VistaCamaraM.Y);	// glTF -> Unreal
		// Relativa al centro de la escena (el nido, o entre el nido y el pedestal del baile) y girada como el nido.
		const FVector Centro = CentroEscena();
		const FVector Pos = Centro + PuntoNido->GetComponentTransform().TransformVector(V * 50.f * (BailaFuera() ? AlejarCamaraBaile : 1.f));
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
		// La Loica anida en el suelo: llora o da el pulgar dentro del nido, pero el breakdance va al punto de baile (a un lado,
		// a la vista). El baile se hace 0,42 m por delante de su raíz: se retrasa lo mismo para quedar centrado en el pedestal.
		USceneComponent* Donde = BailaFuera() ? PuntoBaile.Get() : PuntoNido.Get();
		Loica->AttachToComponent(Donde, FAttachmentTransformRules::SnapToTargetIncludingScale);
		Loica->SetActorRelativeLocation(BailaFuera() ? FVector(0.f, 0.42f * Loica->UnidadCm, 0.f) : FVector::ZeroVector);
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
		// Un "whoosh" cada vez que aparece otra ramita volando (la concurrencia limita a 3 a la vez).
		int32 Visibles = 0;
		for (const float R : Retardos) { Visibles += Reloj >= R ? 1 : 0; }
		if (Visibles > RamitasSonadas)
		{
			RamitasSonadas = Visibles;
			if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
			{
				Audio->ReproducirSFX(EQuibarSonido::RamitaVuela);
			}
		}
		if (bTodasListas)
		{
			MostrarNido();
		}
		return;
	}

	// Cinemática final: la cámara se aleja, sube y gira hacia la represa del fondo; después, el resumen.
	if (bPanorama)
	{
		RelojPanorama += DeltaTime;
		const float A = FMath::Clamp(RelojPanorama / FMath::Max(DuracionPanorama, 0.01f), 0.f, 1.f);
		const float S = A * A * (3.f - 2.f * A);	// entrada y salida suaves
		// Toma final: alta y detrás de Quíbar y la Loica, con los dos abajo y la represa al fondo.
		FVector Atras = PanoFoco - PuntoRepresa;
		Atras.Z = 0.f;
		const FVector Fin = PanoFoco + Atras.GetSafeNormal() * AlejamientoPanorama + FVector(0.f, 0.f, SubidaPanorama);
		const FVector Pos = FMath::Lerp(PanoInicioPos, Fin, S);
		const FVector Mira = FMath::Lerp(PanoFoco, PuntoRepresa, MezclaMiradaRepresa);
		const FQuat RotFin = (Mira - Fin).Rotation().Quaternion();
		Camara->SetFieldOfView(FMath::Lerp(PanoInicioFOV, FOVPanorama, S));
		Camara->SetWorldLocationAndRotation(Pos, FQuat::Slerp(PanoInicioRot.Quaternion(), RotFin, S));
		if (!bPanelMostrado && RelojPanorama >= DuracionPanorama + PausaPanorama)
		{
			MostrarPanelFinal();
		}
		return;
	}

	// Fase Nido: la cámara sigue al ave (mezcla entre el centro del nido y el ave para que no se salga de cuadro).
	if (Loica && Camara)
	{
		const FVector Centro = CentroEscena();
		const FVector Objetivo = bAveLlego ? FMath::Lerp(Centro, Loica->PosicionAve(), BailaFuera() ? 0.3f : 0.75f) : Centro;
		const FRotator Deseada = (Objetivo - Camara->GetComponentLocation()).Rotation();
		Camara->SetWorldRotation(FMath::RInterpTo(Camara->GetComponentRotation(), Deseada, DeltaTime, 6.f));
	}

	// Resumen de puntaje cuando el ave termina un ciclo completo de su reacción (no de inmediato).
	if (Loica && bAveLlego && !bPanelMostrado && !bPanorama && Loica->TiempoEscena() >= Loica->DuracionCiclo() + PausaTrasCiclo)
	{
		if (DuracionPanorama > 0.f) { EmpezarPanorama(); }
		else { MostrarPanelFinal(); }
	}

	// Respaldo (sin pantalla de resumen): como en los demás niveles del kiosco, se vuelve al selector de niveles.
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
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::CantoLoica);
			Audio->ReproducirSFX(NidoElegido == 1 ? EQuibarSonido::JingleTriste : NidoElegido == 2 ? EQuibarSonido::JinglePulgar : EQuibarSonido::JingleFiesta);
			if (NidoElegido == 3) { Audio->ReproducirSFX(EQuibarSonido::Aplausos); }
		}
		Loica->Reproducir(NidoElegido == 1 ? EQuibarEscenaLoica::Llorar : NidoElegido == 2 ? EQuibarEscenaLoica::Pulgar : EQuibarEscenaLoica::Bailar, true);
	}
}
