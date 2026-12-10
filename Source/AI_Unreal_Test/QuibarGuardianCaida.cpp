#include "QuibarGuardianCaida.h"

#include "QuibarAudioSubsystem.h"
#include "QuibarGIAcceso.h"
#include "QuibarParedesCorredor.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Escribe un FVector en una variable del Blueprint por nombre (si existe). */
	void EscribirVector(UObject* Objeto, const TCHAR* Nombre, const FVector& Valor)
	{
		if (const FStructProperty* P = CastField<FStructProperty>(QuibarGI::Buscar(Objeto, Nombre)))
		{
			if (P->Struct == TBaseStructure<FVector>::Get())
			{
				*P->ContainerPtrToValuePtr<FVector>(Objeto) = Valor;
			}
		}
	}

	float MediaAltura(const ACharacter* Pj)
	{
		const UCapsuleComponent* Capsula = Pj ? Pj->GetCapsuleComponent() : nullptr;
		return Capsula ? Capsula->GetScaledCapsuleHalfHeight() : 90.f;
	}
}

AQuibarGuardianCaida::AQuibarGuardianCaida()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
}

void AQuibarGuardianCaida::BeginPlay()
{
	Super::BeginPlay();
	Historial.Reserve(MaxHistorial + 1);
	CargarCamino();
}

void AQuibarGuardianCaida::CargarCamino()
{
	Camino.Reset();
	const AQuibarParedesCorredor* Paredes =
		Cast<AQuibarParedesCorredor>(UGameplayStatics::GetActorOfClass(this, AQuibarParedesCorredor::StaticClass()));
	if (!Paredes || Paredes->PuntosIzquierda.Num() < 2 || Paredes->PuntosIzquierda.Num() != Paredes->PuntosDerecha.Num())
	{
		return;
	}
	for (int32 i = 0; i < Paredes->PuntosIzquierda.Num(); ++i)
	{
		Camino.Add((Paredes->PuntosIzquierda[i] + Paredes->PuntosDerecha[i]) * 0.5f);
	}
	SemiAncho = FVector::Dist2D(Paredes->PuntosIzquierda[0], Paredes->PuntosDerecha[0]) * 0.5f;
}

bool AQuibarGuardianCaida::EstaFueraDelCamino(const ACharacter* Pj) const
{
	if (Camino.Num() < 2)
	{
		return false;
	}
	const FVector L = Pj->GetActorLocation();
	const FVector2D P(L.X, L.Y);
	double MejorDist2 = TNumericLimits<double>::Max();
	double ZCamino = 0.0;
	for (int32 i = 0; i + 1 < Camino.Num(); ++i)
	{
		const FVector2D A(Camino[i].X, Camino[i].Y);
		const FVector2D AB = FVector2D(Camino[i + 1].X, Camino[i + 1].Y) - A;
		const double T = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / FMath::Max(AB.SizeSquared(), 1.0), 0.0, 1.0);
		const double Dist2 = FVector2D::DistSquared(P, A + AB * T);
		if (Dist2 < MejorDist2)
		{
			MejorDist2 = Dist2;
			ZCamino = FMath::Lerp(Camino[i].Z, Camino[i + 1].Z, T);
		}
	}
	const double Pies = L.Z - MediaAltura(Pj);
	return Pies < ZCamino - UmbralBajoCamino || MejorDist2 > FMath::Square(static_cast<double>(SemiAncho + MargenLateral));
}

bool AQuibarGuardianCaida::HaySueloBajo(const FVector& P, float Alcance) const
{
	const UWorld* Mundo = GetWorld();
	if (!Mundo)
	{
		return false;
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(QuibarGuardianCaida), true, Personaje.Get());
	// Empieza algo por encima: en cuestas el suelo de al lado queda más alto que el centro de la cápsula.
	const FVector Ini = P + FVector(0.f, 0.f, 120.f);
	const FVector Fin = P - FVector(0.f, 0.f, Alcance);
	return Mundo->LineTraceTestByChannel(Ini, Fin, ECC_Visibility, Q) || Mundo->LineTraceTestByChannel(Ini, Fin, ECC_WorldStatic, Q);
}

bool AQuibarGuardianCaida::EsPuntoFirme(const FVector& P, float Alcance, float Radio) const
{
	if (!HaySueloBajo(P, Alcance))
	{
		return false;
	}
	static const FVector2D Dirs[4] = {FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f)};
	for (const FVector2D& D : Dirs)
	{
		if (!HaySueloBajo(P + FVector(D.X * Radio, D.Y * Radio, 0.f), Alcance))
		{
			return false;
		}
	}
	return true;
}

void AQuibarGuardianCaida::RegistrarSuelo(ACharacter* Pj)
{
	const FVector L = Pj->GetActorLocation();
	UltimoSueloZ = L.Z;
	bTengoSuelo = true;

	if (Historial.Num() == 0 || FVector::Dist(L, Historial.Last()) >= PasoHistorial)
	{
		if (EsPuntoFirme(L, MediaAltura(Pj) + 120.f, 80.f))
		{
			Historial.Add(L);
			if (Historial.Num() > MaxHistorial)
			{
				Historial.RemoveAt(0);
			}
		}
	}
}

FVector AQuibarGuardianCaida::ElegirPuntoReaparicion(ACharacter* Pj, int32 Retroceso)
{
	const float Mitad = MediaAltura(Pj);
	if (Historial.Num() > 0)
	{
		int32 Idx = FMath::Clamp(Historial.Num() - 1 - FMath::Max(0, Retroceso), 0, Historial.Num() - 1);
		for (int32 i = Idx; i >= 0; --i)
		{
			if (EsPuntoFirme(Historial[i], Mitad + 250.f, 80.f))
			{
				const FVector Punto = Historial[i] + FVector(0.f, 0.f, 15.f);
				// Los puntos más nuevos que el elegido son los de la zona problemática: se descartan.
				Historial.SetNum(i + 1);
				return Punto;
			}
		}
	}
	// Sin historial válido: al inicio del nivel.
	if (const AActor* Inicio = UGameplayStatics::GetActorOfClass(this, APlayerStart::StaticClass()))
	{
		Historial.Reset();
		return Inicio->GetActorLocation() + FVector(0.f, 0.f, 15.f);
	}
	return Pj->GetActorLocation();
}

void AQuibarGuardianCaida::DarCaida(ACharacter* Pj)
{
	++CaidasTotales;
	Reincidencias = (TiempoReloj - UltimaCaida <= VentanaReincidencia) ? Reincidencias + 1 : 1;
	UltimaCaida = TiempoReloj;

	const int32 Retroceso = RetrocesoBase + (Reincidencias - 1) * RetrocesoPorReincidencia;
	PuntoReaparicion = ElegirPuntoReaparicion(Pj, Retroceso);

	UE_LOG(LogTemp, Log, TEXT("[GuardianCaida] caida %d (reincidencia %d, retroceso %d) -> (%.0f, %.0f, %.0f)"), CaidasTotales,
		Reincidencias, Retroceso, PuntoReaparicion.X, PuntoReaparicion.Y, PuntoReaparicion.Z);

	// El Blueprint reaparece en `PosSegura`; mientras dura `Tropezando` ya no la sobrescribe.
	EscribirVector(Pj, TEXT("PosSegura"), PuntoReaparicion);

	if (UGameInstance* GI = GetGameInstance())
	{
		for (int32 i = 0; i < VidasPorCaida; ++i)
		{
			QuibarGI::Llamar(GI, TEXT("QuitarVida"));
		}
	}

	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->AnunciarCaida();
	}

	Estado = EEstado::Reapareciendo;
	InicioReaparicion = TiempoReloj;
	if (!QuibarGI::Llamar(Pj, TEXT("Caer")))
	{
		// Sin la animación del Blueprint: reaparece directamente.
		TerminarReaparicion(Pj);
	}
}

void AQuibarGuardianCaida::TerminarReaparicion(ACharacter* Pj)
{
	Estado = EEstado::Normal;

	// Tiempo agotado y el Blueprint sigue en la caída: que reaparezca él (restaura cápsula, cámara y movimiento).
	if (QuibarGI::LeerBool(Pj, TEXT("Tropezando")))
	{
		QuibarGI::Llamar(Pj, TEXT("Reaparecer"));
	}

	const FVector Loc = Pj->GetActorLocation();
	const bool bMalColocado = !HaySueloBajo(Loc, MediaAltura(Pj) + 300.f) || FVector::Dist2D(Loc, PuntoReaparicion) > 200.f ||
	                          Loc.Z < PuntoReaparicion.Z - 250.f;
	if (bMalColocado)
	{
		Pj->SetActorLocation(PuntoReaparicion, false, nullptr, ETeleportType::TeleportPhysics);
		if (UCharacterMovementComponent* Mov = Pj->GetCharacterMovement())
		{
			Mov->StopMovementImmediately();
		}
	}

	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Reaparecer);
	}

	FinInmunidad = TiempoReloj + InmunidadTrasReaparecer;
	UltimoSueloZ = PuntoReaparicion.Z;
	TiempoEnAire = 0.f;
}

void AQuibarGuardianCaida::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TiempoReloj += DeltaSeconds;

	ACharacter* Pj = Personaje.Get();
	if (!Pj)
	{
		Pj = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (!Pj)
		{
			return;
		}
		Personaje = Pj;
		Historial.Reset();
		bTengoSuelo = false;
		Estado = EEstado::Normal;
	}
	UCharacterMovementComponent* Mov = Pj->GetCharacterMovement();
	if (!Mov)
	{
		return;
	}

	const bool bTropezando = QuibarGI::LeerBool(Pj, TEXT("Tropezando"));

	if (Estado == EEstado::Reapareciendo)
	{
		const float Espera = TiempoReloj - InicioReaparicion;
		if ((!bTropezando && Espera > 0.1f) || Espera > TiempoMaximoReaparicion)
		{
			TerminarReaparicion(Pj);
		}
		return;
	}

	if (bTropezando)
	{
		// Choque con obstáculo (rebote ~1 s): no se evalúa nada.
		return;
	}

	// Bajo el camino o fuera de él no hay "suelo firme": ni se registra ni se da por bueno lo que se esté pisando.
	const bool bFueraCamino = EstaFueraDelCamino(Pj);

	if (!bFueraCamino && Mov->IsMovingOnGround() && Mov->CurrentFloor.IsWalkableFloor())
	{
		RegistrarSuelo(Pj);
		TiempoEnAire = 0.f;
	}
	else
	{
		TiempoEnAire += DeltaSeconds;
	}

	if (bDepurar)
	{
		for (const FVector& P : Historial)
		{
			DrawDebugSphere(GetWorld(), P, 25.f, 6, FColor::Green, false, 0.f);
		}
	}

	if (TiempoReloj < FinInmunidad)
	{
		return;
	}
	if (bFueraCamino)
	{
		DarCaida(Pj);
		return;
	}
	if (!bTengoSuelo)
	{
		return;
	}

	const float Z = Pj->GetActorLocation().Z;
	const bool bCayendo = TiempoEnAire >= TiempoMinimoAire && Z < UltimoSueloZ - UmbralCaida && Mov->Velocity.Z < 0.f;
	// Red de seguridad: muy por debajo del último suelo aunque el modo de movimiento sea raro (deslizando por una pared).
	const bool bVacio = Z < UltimoSueloZ - UmbralCaida * 3.f;
	if (bCayendo || bVacio)
	{
		DarCaida(Pj);
	}
}
