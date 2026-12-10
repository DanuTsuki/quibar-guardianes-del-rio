#include "QuibarPersecucionTronco.h"
#include "QuibarAudioSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Misc/ScopeExit.h"
#include "TimerManager.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarParedesCorredor.h"
#include "QuibarPersonajeLibre.h"
#include "UObject/ConstructorHelpers.h"

AQuibarPersecucionTronco::AQuibarPersecucionTronco()
{
	PrimaryActorTick.bCanEverTick = true;

	ZonaInicio = CreateDefaultSubobject<UBoxComponent>(TEXT("ZonaInicio"));
	SetRootComponent(ZonaInicio);
	ZonaInicio->SetBoxExtent(ExtensionZona);
	ZonaInicio->SetCollisionProfileName(TEXT("NoCollision"));
	ZonaInicio->ShapeColor = FColor(255, 160, 40);
	ZonaInicio->bDrawOnlyIfSelected = true;

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	Malla->SetupAttachment(ZonaInicio);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetUsingAbsoluteLocation(true);
	Malla->SetUsingAbsoluteRotation(true);
	Malla->SetCollisionProfileName(TEXT("NoCollision"));
	Malla->SetCastShadow(true);
	Malla->SetVisibility(false);
	ConstructorHelpers::FObjectFinder<UStaticMesh> F(TEXT("/Game/Nivel3_v4/SM_N4_tronco.SM_N4_tronco"));
	if (F.Succeeded())
	{
		Malla->SetStaticMesh(F.Object);
	}

	CamaraCine = CreateDefaultSubobject<UCameraComponent>(TEXT("CamaraCine"));
	CamaraCine->SetupAttachment(ZonaInicio);
	CamaraCine->SetUsingAbsoluteLocation(true);
	CamaraCine->SetUsingAbsoluteRotation(true);
	CamaraCine->SetFieldOfView(65.f);
}

AQuibarPersonajeLibre* AQuibarPersecucionTronco::Jugador() const
{
	return Cast<AQuibarPersonajeLibre>(UGameplayStatics::GetPlayerPawn(this, 0));
}

void AQuibarPersecucionTronco::ConstruirRuta()
{
	Ruta.Reset();
	Acum.Reset();
	const AQuibarParedesCorredor* C = Cast<AQuibarParedesCorredor>(UGameplayStatics::GetActorOfClass(this, AQuibarParedesCorredor::StaticClass()));
	if (!C || C->PuntosIzquierda.Num() < 2 || C->PuntosIzquierda.Num() != C->PuntosDerecha.Num())
	{
		return;
	}
	for (int32 i = 0; i < C->PuntosIzquierda.Num(); ++i)
	{
		Ruta.Add((C->PuntosIzquierda[i] + C->PuntosDerecha[i]) * 0.5f);
	}
	Acum.Add(0.f);
	for (int32 i = 1; i < Ruta.Num(); ++i)
	{
		Acum.Add(Acum.Last() + FVector::Dist2D(Ruta[i], Ruta[i - 1]));
	}
}

void AQuibarPersecucionTronco::PuntoEn(float S, FVector& OutPos, FVector& OutTan) const
{
	const int32 N = Ruta.Num();
	if (N < 2)
	{
		OutPos = GetActorLocation();
		OutTan = FVector(0.f, -1.f, 0.f);
		return;
	}
	S = FMath::Clamp(S, 0.f, Acum.Last());
	int32 i = 0;
	while (i + 2 < N && Acum[i + 1] < S)
	{
		++i;
	}
	const float L = FMath::Max(Acum[i + 1] - Acum[i], KINDA_SMALL_NUMBER);
	const float T = FMath::Clamp((S - Acum[i]) / L, 0.f, 1.f);
	OutPos = FMath::Lerp(Ruta[i], Ruta[i + 1], T);
	OutTan = FVector(Ruta[i + 1].X - Ruta[i].X, Ruta[i + 1].Y - Ruta[i].Y, 0.f).GetSafeNormal();
	if (OutTan.IsNearlyZero())
	{
		OutTan = FVector(0.f, -1.f, 0.f);
	}
}

float AQuibarPersecucionTronco::ProyectarS(const FVector& P) const
{
	float Mejor = TNumericLimits<float>::Max();
	float SMejor = 0.f;
	for (int32 i = 0; i + 1 < Ruta.Num(); ++i)
	{
		const FVector2D A(Ruta[i].X, Ruta[i].Y), B(Ruta[i + 1].X, Ruta[i + 1].Y), Q(P.X, P.Y);
		const FVector2D AB = B - A;
		const float L2 = AB.SizeSquared();
		const float T = L2 > KINDA_SMALL_NUMBER ? FMath::Clamp(FVector2D::DotProduct(Q - A, AB) / L2, 0.f, 1.f) : 0.f;
		const float D2 = FVector2D::DistSquared(A + AB * T, Q);
		if (D2 < Mejor)
		{
			Mejor = D2;
			SMejor = Acum[i] + T * FMath::Sqrt(L2);
		}
	}
	return SMejor;
}

void AQuibarPersecucionTronco::BeginPlay()
{
	Super::BeginPlay();
	ZonaInicio->SetBoxExtent(ExtensionZona);
	ConstruirRuta();
	if (Ruta.Num() < 2)
	{
		SetActorTickEnabled(false);
		return;
	}
	Malla->SetRelativeScale3D(EscalaMalla);
	if (const UStaticMesh* M = Malla->GetStaticMesh())
	{
		const FBoxSphereBounds B = M->GetBounds();
		Radio = FMath::Max(B.BoxExtent.X * EscalaMalla.X, B.BoxExtent.Z * EscalaMalla.Z);
	}
	// signo con el que un ángulo positivo sobre el eje Y hace avanzar la parte alta hacia +X (convención de UE)
	const FQuat Q(FVector::RightVector, 0.2f);
	SignoRodar = Q.RotateVector(FVector(0.f, 0.f, 100.f)).X > 0.f ? 1.f : -1.f;

	STrigger = ProyectarS(GetActorLocation());
	SOrigen = FMath::Max(0.f, STrigger - DistanciaOrigen);
	// primer hueco (tramo largo de la ruta) por delante de la zona
	bHayHueco = false;
	for (int32 i = 0; i + 1 < Ruta.Num(); ++i)
	{
		if (Acum[i] > STrigger && Acum[i + 1] - Acum[i] > 1000.f)
		{
			SBorde = Acum[i] + 60.f;	// la tabla mide ~1,2 m de fondo desde su centro
			SSalto = Acum[i] + 20.f;
			SCine = FMath::Max(STrigger + 300.f, Acum[i] - DistanciaCine);
			bHayHueco = true;
			break;
		}
	}
	if (DestinoAplastado.IsNearlyZero())
	{
		FVector P, T;
		PuntoEn(STrigger - 800.f, P, T);
		DestinoAplastado = P + FVector(0.f, 0.f, 120.f);
	}
	if (DestinoSalto.IsNearlyZero() && bHayHueco)
	{
		FVector P, T;
		PuntoEn(SBorde + 380.f, P, T);
		DestinoSalto = P + FVector(0.f, 0.f, 100.f);
	}
	Reiniciar();
}

void AQuibarPersecucionTronco::Reiniciar()
{
	Fase = EFase::Espera;
	bCineActiva = false;
	bSaltado = false;
	Reloj = 0.f;
	Malla->SetVisibility(false);
	Malla->SetRelativeScale3D(EscalaMalla);
}

void AQuibarPersecucionTronco::PonerTronco(float S, float ZExtra)
{
	FVector P, T;
	PuntoEn(S, P, T);
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X));
	// eje del tronco (Y local) siempre atravesado al camino: el yaw es el del avance y el giro de rodar va sobre el eje Y de la malla
	const FQuat QYaw = FQuat(FRotator(0.f, Yaw, 0.f));
	const FQuat QRodar(FVector::RightVector, FMath::DegreesToRadians(AnguloRodar));
	Malla->SetWorldLocationAndRotation(P + FVector(0.f, 0.f, Radio + ZExtra), QYaw * QRodar);
}

void AQuibarPersecucionTronco::ActualizarCamaraCine()
{
	FVector P, T;
	PuntoEn(SBorde, P, T);
	const FVector Der(-T.Y, T.X, 0.f);
	const FVector Pos = P + Der * DesfaseLateralCine - T * 250.f + FVector(0.f, 0.f, AlturaCine);
	const FVector Mira = P + T * 380.f + FVector(0.f, 0.f, 80.f);
	CamaraCine->SetWorldLocationAndRotation(Pos, (Mira - Pos).Rotation());
}

void AQuibarPersecucionTronco::TerminarCine(AQuibarPersonajeLibre* J)
{
	if (!J)
	{
		return;
	}
	J->PonerCamaraAtras(false);
	if (APlayerController* PC = Cast<APlayerController>(J->GetController()))
	{
		PC->SetViewTargetWithBlend(J, 0.9f, VTBlend_EaseInOut, 2.f);
	}
	J->BloquearControl(false);
	bCineActiva = false;
}

void AQuibarPersecucionTronco::SonarCambioFase(EFase Antes)
{
	if (Antes == Fase)
	{
		return;
	}
	UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this);
	if (!Audio)
	{
		return;
	}
	if (Fase == EFase::Cayendo)
	{
		Audio->CambiarMusica(EQuibarMusica::Nivel3Persecucion);
	}
	else if (Antes == EFase::Cayendo && Fase == EFase::Persiguiendo)
	{
		Audio->ReproducirSFX(EQuibarSonido::TroncoCae);
		Audio->ReproducirSFX(EQuibarSonido::TroncoRueda);
	}
	else if (Fase == EFase::Despenando)
	{
		// El tronco llega al borde y cae al agua un momento después.
		FTimerHandle Aviso;
		GetWorldTimerManager().SetTimer(Aviso, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (UQuibarAudioSubsystem* A = UQuibarAudioSubsystem::Obtener(this))
			{
				A->ReproducirSFX(EQuibarSonido::ChapuzonGrande);
			}
		}), RetardoChapuzonTronco, false);
	}
	if ((Fase == EFase::Terminado || Fase == EFase::Espera) && Audio->ObtenerMusicaActual() == EQuibarMusica::Nivel3Persecucion)
	{
		Audio->CambiarMusica(EQuibarMusica::Nivel3);
	}
}

void AQuibarPersecucionTronco::Cancelar(AQuibarPersonajeLibre* J)
{
	if (J)
	{
		J->PonerCamaraAtras(false);
		if (bCineActiva)
		{
			if (APlayerController* PC = Cast<APlayerController>(J->GetController()))
			{
				PC->SetViewTargetWithBlend(J, 0.4f, VTBlend_EaseInOut, 2.f);
			}
			J->BloquearControl(false);
		}
	}
	bCineActiva = false;
	Malla->SetVisibility(false);
	const EFase FaseAntes = Fase;
	Fase = EFase::Terminado;
	SonarCambioFase(FaseAntes);
	Reloj = 0.f;
}

void AQuibarPersecucionTronco::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || !GetWorld()->IsGameWorld() || Ruta.Num() < 2)
	{
		return;
	}
	DeltaTime = FMath::Min(DeltaTime, 0.05f);
	Reloj += DeltaTime;
	AQuibarPersonajeLibre* J = Jugador();

	// Sonido y música según el cambio de fase de este cuadro (se evalúa al salir, pase lo que pase).
	const EFase FaseAntes = Fase;
	ON_SCOPE_EXIT
	{
		SonarCambioFase(FaseAntes);
	};

	// Si el jugador cae al vacío (otra caída) a mitad de persecución, se cancela y vuelve a su sitio.
	if (J && J->EstaCayendo() && Fase != EFase::Espera && Fase != EFase::Terminado && Fase != EFase::Despenando && Fase != EFase::Arrollando)
	{
		Cancelar(J);
		return;
	}

	switch (Fase)
	{
	case EFase::Espera:
	{
		bool bDentro = false;
		if (J)
		{
			const FVector L = ZonaInicio->GetComponentTransform().InverseTransformPositionNoScale(J->GetActorLocation());
			const FVector E = ZonaInicio->GetUnscaledBoxExtent();
			bDentro = FMath::Abs(L.X) <= E.X && FMath::Abs(L.Y) <= E.Y && FMath::Abs(L.Z) <= E.Z;
		}
		if (bDentro && !bJugadorDentroAntes && J)
		{
			SLog = SOrigen;
			Velocidad = VelocidadInicial;
			VelocidadCine = 0.f;
			AnguloRodar = 0.f;
			ZVertical = 0.f;
			AlturaSobreSuelo = AlturaCaida;
			PonerTronco(SLog, AlturaSobreSuelo);
			Malla->SetVisibility(true);
			J->PonerCamaraAtras(true);	// la cámara pasa por delante y mira hacia atrás: se ve caer el tronco
			Fase = EFase::Cayendo;
			Reloj = 0.f;
		}
		bJugadorDentroAntes = bDentro;
		break;
	}
	case EFase::Cayendo:
	{
		ZVertical -= Gravedad * DeltaTime;
		AlturaSobreSuelo += ZVertical * DeltaTime;
		AnguloRodar += SignoRodar * 90.f * DeltaTime;	// gira un poco al caer
		if (AlturaSobreSuelo <= 0.f)
		{
			AlturaSobreSuelo = 0.f;
			Fase = EFase::Persiguiendo;
			Reloj = 0.f;
		}
		PonerTronco(SLog, AlturaSobreSuelo);
		break;
	}
	case EFase::Persiguiendo:
	case EFase::CineCorrer:
	case EFase::CineSalto:
	{
		Velocidad = FMath::Min(Velocidad + Aceleracion * DeltaTime, VelocidadMaxima);
		const bool bCine = Fase != EFase::Persiguiendo;
		const float V = (bCine && VelocidadCine > 0.f) ? VelocidadCine : Velocidad;
		SLog += V * DeltaTime;
		AnguloRodar += SignoRodar * FMath::RadiansToDegrees(V * DeltaTime / Radio);
		PonerTronco(SLog, 0.f);

		const float SJ = J ? ProyectarS(J->GetActorLocation()) : 0.f;

		if (Fase == EFase::Persiguiendo)
		{
			// aplasta al jugador si lo alcanza
			if (J && SJ - SLog < Radio + 40.f && SJ - SLog > -Radio)
			{
				// Lo aplasta: Quíbar queda achatado y el tronco le pasa por encima antes de irse (antes desaparecía en el acto).
				J->Aplastar(DestinoAplastado, -90.f);
				Fase = EFase::Arrollando;
				Reloj = 0.f;
				break;
			}
			// empieza la cinemática del salto
			if (bHayHueco && J && SJ >= SCine)
			{
				bCineActiva = true;
				RelojCine = 0.f;
				bSaltado = false;
				J->BloquearControl(true);
				const float TCorrer = FMath::Max(SSalto - SJ, 0.f) / 700.f;
				const float TLlegar = TCorrer + TiempoSalto * 0.5f + 0.7f;
				VelocidadCine = FMath::Clamp((SBorde - SLog) / TLlegar, 450.f, 1400.f);
				if (APlayerController* PC = Cast<APlayerController>(J->GetController()))
				{
					ActualizarCamaraCine();
					PC->SetViewTargetWithBlend(this, 0.7f, VTBlend_EaseInOut, 2.f);
				}
				Fase = EFase::CineCorrer;
			}
			else if (!bHayHueco && SLog > Acum.Last())
			{
				Malla->SetVisibility(false);
				if (J)
				{
					J->PonerCamaraAtras(false);
				}
				Fase = EFase::Terminado;
				Reloj = 0.f;
			}
			break;
		}

		// --- cinemática ---
		RelojCine += DeltaTime;
		ActualizarCamaraCine();
		if (Fase == EFase::CineCorrer && J)
		{
			FVector P, T;
			PuntoEn(SJ, P, T);
			if (SJ < SSalto)
			{
				J->AddMovementInput(T, 1.f);
			}
			if (SJ >= SSalto || RelojCine > 4.f)
			{
				J->SaltarHacia(DestinoSalto, TiempoSalto);
				bSaltado = true;
				RelojCine = 0.f;
				Fase = EFase::CineSalto;
			}
		}
		// el tronco llega al borde y se despeña
		if (SLog >= SBorde)
		{
			FVector P, T;
			PuntoEn(SBorde, P, T);
			PosDespenar = Malla->GetComponentLocation();
			ZInicioDespenar = PosDespenar.Z;
			VelDespenar = T * FMath::Max(V, 450.f);
			ZVertical = 0.f;
			Fase = EFase::Despenando;
			Reloj = 0.f;
		}
		break;
	}
	case EFase::Despenando:
	{
		ZVertical -= Gravedad * DeltaTime;
		PosDespenar += FVector(VelDespenar.X, VelDespenar.Y, ZVertical) * DeltaTime;
		AnguloRodar += SignoRodar * FMath::RadiansToDegrees(VelDespenar.Size2D() * DeltaTime / Radio);
		FVector P, T;
		PuntoEn(SBorde, P, T);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X));
		Malla->SetWorldLocationAndRotation(PosDespenar, FQuat(FRotator(0.f, Yaw, 0.f)) * FQuat(FVector::RightVector, FMath::DegreesToRadians(AnguloRodar)));
		if (bCineActiva)
		{
			RelojCine += DeltaTime;
			ActualizarCamaraCine();
			if (J && !bSaltado)
			{
				// el tronco llegó antes de que saltara: que salte ya
				J->SaltarHacia(DestinoSalto, TiempoSalto);
				bSaltado = true;
				RelojCine = 0.f;
			}
			const bool bAterrizo = J && bSaltado && RelojCine > TiempoSalto && !J->GetCharacterMovement()->IsFalling();
			if ((bAterrizo && RelojCine > 1.6f) || RelojCine > 5.f)
			{
				TerminarCine(J);
			}
		}
		if (PosDespenar.Z < ZInicioDespenar - ProfundidadCaida || Reloj > 4.f)
		{
			Malla->SetVisibility(false);
			if (!bCineActiva)
			{
				if (J)
				{
					J->PonerCamaraAtras(false);	// venía de aplastar al jugador
				}
				Fase = EFase::Terminado;
				Reloj = 0.f;
			}
		}
		break;
	}
	case EFase::Arrollando:
	{
		// Sigue rodando, frenando poco a poco, y al final se encoge hasta desaparecer.
		Velocidad = FMath::Max(Velocidad - 500.f * DeltaTime, 350.f);
		SLog += Velocidad * DeltaTime;
		AnguloRodar += SignoRodar * FMath::RadiansToDegrees(Velocidad * DeltaTime / Radio);
		if (bHayHueco && SLog >= SBorde)
		{
			// llegó al hueco: se despeña como en la cinemática
			FVector P, T;
			PuntoEn(SBorde, P, T);
			PosDespenar = Malla->GetComponentLocation();
			ZInicioDespenar = PosDespenar.Z;
			VelDespenar = T * Velocidad;
			ZVertical = 0.f;
			Fase = EFase::Despenando;
			Reloj = 0.f;
			break;
		}
		PonerTronco(SLog, 0.f);
		const float Encoger = FMath::Clamp((Reloj - TiempoArrollar) / TiempoEncoger, 0.f, 1.f);
		Malla->SetRelativeScale3D(EscalaMalla * FMath::Max(1.f - FMath::InterpEaseIn(0.f, 1.f, Encoger, 2.f), 0.01f));
		if (Encoger >= 1.f)
		{
			Malla->SetVisibility(false);
			Malla->SetRelativeScale3D(EscalaMalla);
			if (J)
			{
				J->PonerCamaraAtras(false);
			}
			Fase = EFase::Terminado;
			Reloj = 0.f;
		}
		break;
	}
	case EFase::Terminado:
		if (Reloj >= TiempoReinicio)
		{
			Reiniciar();
		}
		break;
	}
}
