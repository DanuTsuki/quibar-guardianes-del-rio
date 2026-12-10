#include "QuibarRedRescate.h"
#include "QuibarAudioSubsystem.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "QuibarCriatura.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarCortarRedWidget.h"
#include "QuibarNadador.h"
#include "QuibarPezEsqueletico.h"

AQuibarRedRescate::AQuibarRedRescate()
{
	Especie = TEXT("red_pesca_biobio");

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	Zona->SetupAttachment(GetRootComponent());
	Zona->SetBoxExtent(FVector(230.f, 120.f, 170.f));
	Zona->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Zona->SetGenerateOverlapEvents(true);

	auto CrearLuz = [this](const TCHAR* Nombre) -> UPointLightComponent*
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(Nombre);
		L->SetupAttachment(GetRootComponent());
		L->SetAbsolute(false, false, true); // el radio no debe depender de la escala de la red
		L->SetLightColor(FLinearColor(1.f, 0.82f, 0.35f));
		L->SetCastShadows(false);
		L->SetIntensityUnits(ELightUnits::Candelas); // por defecto es Unitless (8 veces más tenue)
		return L;
	};
	LuzFrente = CrearLuz(TEXT("LuzFrente"));
	LuzCielo = CrearLuz(TEXT("LuzCielo"));
	LuzFrente->SetAttenuationRadius(1200.f);
	LuzCielo->SetAttenuationRadius(1500.f);

	TeclasAccion = { EKeys::E, EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom };
}

void AQuibarRedRescate::PosicionarLuces()
{
	// Posiciones en cm de mundo respecto a la red; la ubicación relativa se escala con el actor, así que se compensa.
	const float K = 1.f / FMath::Max(GetActorScale3D().X, 0.01f);
	LuzFrente->SetRelativeLocation(FVector(-100.f, -600.f, 200.f) * K);
	LuzCielo->SetRelativeLocation(FVector(0.f, 0.f, 1200.f) * K);
}

void AQuibarRedRescate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	PosicionarLuces();
	LuzFrente->SetIntensity(IntensidadFrente);
	LuzCielo->SetIntensity(IntensidadCielo);

	// Vista previa del pez en el editor (en juego lo crea CrearNodoPez, colgado del nodo Libre).
	if (PezPrevista)
	{
		PezPrevista->DestroyComponent();
		PezPrevista = nullptr;
	}
	const UWorld* Mundo = GetWorld();
	if (MallaPez && Mundo && !Mundo->IsGameWorld())
	{
		PezPrevista = NewObject<USkeletalMeshComponent>(this, NAME_None, RF_Transient);
		PezPrevista->SetSkeletalMesh(MallaPez);
		PezPrevista->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PezPrevista->SetCastShadow(false);
		PezPrevista->SetupAttachment(GetRootComponent());
		PezPrevista->SetRelativeRotation(FRotator(0.f, YawMallaPez, 0.f));
		PezPrevista->SetRelativeScale3D(FVector(EscalaPez));
		PezPrevista->RegisterComponent();
		if (AnimacionPez)
		{
			PezPrevista->PlayAnimation(AnimacionPez, true);
		}
	}
}

void AQuibarRedRescate::BeginPlay()
{
	Super::BeginPlay();
	PosicionarLuces();
	if (const UWorld* Mundo = GetWorld(); Mundo && Mundo->IsGameWorld())
	{
		CrearNodoPez();
	}
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarRedRescate::AlSolapar);
	Zona->OnComponentEndOverlap.AddDynamic(this, &AQuibarRedRescate::AlSalir);
}

void AQuibarRedRescate::AlSolapar(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (!Cast<APawn>(Otro) || bLiberado)
	{
		return;
	}
	bPawnDentro = true;
	if (bMinijuego)
	{
		IniciarMinijuego();
	}
	else if (!bRequiereAccion)
	{
		Cortar();
	}
}

void AQuibarRedRescate::IniciarMinijuego()
{
	if (bCortando || bLiberado)
	{
		return;
	}
	bCortando = true;
	Progreso = 0.f;
	Sacudida = 0.f;
	// Quíbar se queda junto a la red mientras la corta.
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Nadador->SetControlActivo(false);
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		Barra = CreateWidget<UQuibarCortarRedWidget>(PC, UQuibarCortarRedWidget::StaticClass());
		if (Barra)
		{
			Barra->AddToViewport(120);
		}
	}
}

void AQuibarRedRescate::QuitarBarra()
{
	if (Barra)
	{
		Barra->RemoveFromParent();
		Barra = nullptr;
	}
}

void AQuibarRedRescate::ActualizarMinijuego(float Dt, APlayerController* PC)
{
	bool bPulso = false;
	auto Pulsada = [PC](const FKey& Tecla) { return PC->WasInputKeyJustPressed(Tecla); };
	for (const FKey& Tecla : TeclasAccion)
	{
		bPulso |= Pulsada(Tecla);
	}
	bPulso |= Pulsada(EKeys::LeftMouseButton); // el toque se emula como clic izquierdo

	if (bPulso)
	{
		Progreso += 1.f / FMath::Max(PulsacionesParaCortar, 1);
		Sacudida = 1.f;
		if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
		{
			Audio->ReproducirSFX(EQuibarSonido::Corte);
		}
		if (Barra)
		{
			Barra->Pulsar();
		}
	}
	Progreso = FMath::Max(Progreso - DecaimientoProgreso * Dt, 0.f);
	Sacudida = FMath::FInterpConstantTo(Sacudida, 0.f, Dt, 6.f);
	if (Barra)
	{
		Barra->SetProgreso(Progreso);
	}

	// La red tiembla con cada pulsación (la posición base de la red es el origen del actor).
	if (Componentes.Num() > 0 && Componentes[0])
	{
		const float K = 1.f / FMath::Max(GetActorScale3D().X, 0.01f);
		const float Ahora = GetWorld()->GetTimeSeconds();
		Componentes[0]->SetRelativeLocation(FVector(0.f, SacudidaRed * Sacudida * FMath::Sin(Ahora * 70.f) * K,
			0.5f * SacudidaRed * Sacudida * FMath::Cos(Ahora * 63.f) * K));
	}

	if (Progreso >= 1.f)
	{
		if (Componentes.Num() > 0 && Componentes[0])
		{
			Componentes[0]->SetRelativeLocation(FVector::ZeroVector);
		}
		Cortar();
	}
}

void AQuibarRedRescate::AlSalir(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, int32)
{
	if (Cast<APawn>(Otro))
	{
		bPawnDentro = false;
	}
}

void AQuibarRedRescate::CrearNodoPez()
{
	if (Libre)
	{
		return;
	}
	// El pez cuelga de un nodo propio para poder moverlo sin tocar su animación.
	Libre = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
	Libre->SetupAttachment(GetRootComponent());
	Libre->RegisterComponent();
	if (MallaPez)
	{
		// Pez nuevo con esqueleto: cuelga del nodo Libre; las piezas rigidas antiguas se ocultan y no se usan.
		for (UStaticMeshComponent* C : Componentes)
		{
			if (C && C != Componentes[0])
			{
				C->SetVisibility(false);
			}
		}
		USkeletalMeshComponent* Pez = NewObject<USkeletalMeshComponent>(this, NAME_None, RF_Transient);
		Pez->SetSkeletalMesh(MallaPez);
		Pez->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pez->SetCastShadow(false);
		Pez->SetupAttachment(Libre);
		Pez->SetRelativeRotation(FRotator(0.f, YawMallaPez, 0.f));
		Pez->SetRelativeScale3D(FVector(EscalaPez));
		Pez->RegisterComponent();
		if (AnimacionPez)
		{
			Pez->PlayAnimation(AnimacionPez, true);
		}
		return;
	}
	if (Def)
	{
		for (int32 i = 0; i < Def->Partes.Num(); ++i)
		{
			if (Def->Partes[i].Padre < 0 && FString(Def->Partes[i].Nombre).EndsWith(TEXT("Pez_Atrapado")) && Componentes.IsValidIndex(i + 1))
			{
				Componentes[i + 1]->AttachToComponent(Libre, FAttachmentTransformRules::KeepRelativeTransform);
			}
		}
	}
}

void AQuibarRedRescate::AplicarForcejeo(float Ahora)
{
	if (!Libre)
	{
		return;
	}
	// Temblor leve continuo + ráfagas periódicas de sacudidas fuertes; solo gira, no cambia de tamaño.
	const float Fase = FMath::Frac(Ahora / PeriodoForcejeo);
	const float Rafaga = FMath::Square(FMath::Clamp(FMath::Sin(Fase * PI * 2.f) * 1.4f, 0.f, 1.f)); // activa ~la mitad del ciclo
	// Mientras la cortan el pez se agita más, según el avance de la barra.
	const float Amp = AmplitudForcejeo * (0.15f + 0.85f * Rafaga) * (1.f + 1.5f * Progreso);
	const float Rapido = Ahora * 22.f;
	Libre->SetRelativeRotation(FRotator(
		Amp * 0.5f * FMath::Sin(Rapido * 0.9f),
		Amp * 0.8f * FMath::Sin(Rapido),
		Amp * FMath::Sin(Rapido * 1.3f + 1.f)));
}

void AQuibarRedRescate::Cortar()
{
	if (bLiberado)
	{
		return;
	}
	bLiberado = true;
	bCortando = false;
	if (UQuibarAudioSubsystem* Audio = UQuibarAudioSubsystem::Obtener(this))
	{
		Audio->ReproducirSFX(EQuibarSonido::Destello);
	}
	QuitarBarra();
	TLiberado = 0.f;
	Zona->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LuzFrente->SetVisibility(false); // la luz de la meta ya cumplió: se apaga al agarrar al pez
	LuzCielo->SetVisibility(false);
	CrearNodoPez();
	if (Libre)
	{
		Libre->SetRelativeRotation(FRotator::ZeroRotator); // termina el forcejeo
	}
	// El nadador corta la red con su animación y celebra; sin control hasta que se defina la pantalla de fin.
	if (AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Nadador->SecuenciaRescate(bCelebrarAlLiberar);
	}
	UE_LOG(LogTemp, Log, TEXT("QuibarRedRescate: red cortada, pez liberado."));
	OnPezLiberado.Broadcast();
}

void AQuibarRedRescate::SoltarPez()
{
	if (!bLiberado || bSoltado || !Libre)
	{
		return;
	}
	bSoltado = true;
	TSoltado = 0.f;
	PosSoltado = Libre->GetComponentLocation();
	DirSoltado = 1;
	if (const AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		DirSoltado = Nadador->DireccionMirada();
	}
	// Destino: el centro de la familia (criaturas con la etiqueta FamiliaPez); si no hay, un poco más adelante.
	FVector Suma = FVector::ZeroVector;
	int32 N = 0;
	for (TActorIterator<AQuibarCriatura> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("FamiliaPez")))
		{
			Suma += It->GetActorLocation();
			++N;
		}
	}
	for (TActorIterator<AQuibarPezEsqueletico> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("FamiliaPez")))
		{
			Suma += It->GetActorLocation();
			++N;
		}
	}
	DestinoSoltado = N > 0 ? Suma / N : PosSoltado + FVector(DirSoltado * 450.f, 0.f, 0.f);
}

void AQuibarRedRescate::AplicarLiberacion(float Dt)
{
	TLiberado += Dt;
	const float T = TLiberado;
	const float K = 1.f / FMath::Max(GetActorScale3D().X, 0.01f); // cm de mundo -> espacio local del actor

	// La red cae girando y desaparece.
	if (Componentes.Num() > 0 && Componentes[0])
	{
		Componentes[0]->SetRelativeLocation(FVector(0.f, 0.f, -280.f * T * T * K));
		Componentes[0]->SetRelativeRotation(FRotator(0.f, 0.f, 22.f * T));
		if (T > 3.5f)
		{
			Componentes[0]->SetVisibility(false);
		}
	}

	// El pez salta hacia arriba, se da la vuelta y huye río abajo (-X), o se queda con el nadador (bSeguirAlNadador).
	if (Libre)
	{
		constexpr float TSalto = 0.8f;
		const float A = FMath::Clamp(T / TSalto, 0.f, 1.f);
		const float Suave = FMath::InterpEaseOut(0.f, 1.f, A, 2.f);

		if (bSoltado)
		{
			// Final: salta hasta su familia y se queda bailando con ella (ya no se escapa).
			TSoltado += Dt;
			constexpr float TViaje = 1.4f;
			const float B = FMath::Clamp(TSoltado / TViaje, 0.f, 1.f);
			const FVector Base = FMath::Lerp(PosSoltado, DestinoSoltado, FMath::InterpEaseInOut(0.f, 1.f, B, 2.f));
			const float Arco = 260.f * FMath::Sin(B * PI);
			const float Baile = TSoltado > TViaje ? 70.f * FMath::Abs(FMath::Sin((TSoltado - TViaje) * 5.f)) : 0.f;
			Libre->SetWorldLocation(Base + FVector(0.f, 0.f, Arco + Baile));
			const float Yaw = TSoltado > TViaje ? (TSoltado - TViaje) * 220.f : (DestinoSoltado.X >= PosSoltado.X ? 0.f : 180.f);
			Libre->SetWorldRotation(FRotator(0.f, Yaw, 0.f));
			Libre->SetVisibility(true, true);
			return;
		}
		if (bSeguirAlNadador)
		{
			if (T < TSalto)
			{
				// Salto de alegría al liberarse; luego se coloca junto a Quíbar.
				Libre->SetRelativeLocation(FVector(0.f, 0.f, 350.f * Suave * K));
				Libre->SetRelativeScale3D(FVector(1.f + 0.25f * FMath::Sin(A * PI)));
			}
			else if (const AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				const int32 Dir = Nadador->DireccionMirada();
				const float Vaiven = 45.f * FMath::Sin(T * 3.f);
				const FVector Objetivo = Nadador->GetActorLocation()
					+ FVector(-Dir * OffsetSeguimiento.X, OffsetSeguimiento.Y, OffsetSeguimiento.Z + Vaiven);
				const FVector Actual = Libre->GetComponentLocation();
				// Tras un salto de zona (tubo) se coloca de golpe junto a Quíbar en vez de cruzar todo el mapa.
				Libre->SetWorldLocation(FVector::Dist(Actual, Objetivo) > 3500.f ? Objetivo : FMath::VInterpTo(Actual, Objetivo, Dt, VelocidadSeguimiento));
				const float YawPez = Dir > 0 ? 0.f : 180.f;
				Libre->SetWorldRotation(FRotator(0.f, FMath::FixedTurn(Libre->GetComponentRotation().Yaw, YawPez, 540.f * Dt), 0.f));
				Libre->SetVisibility(!Nadador->EstaEnTierra(), true); // en la sala a pie va "en brazos": no se ve
			}
			return;
		}

		const float Nado = FMath::Max(T - TSalto, 0.f);
		const float Dist = FMath::Min(VelocidadHuida * Nado, DistanciaHuida);
		const float Z = 350.f * Suave + 90.f * FMath::Sin(Nado * 2.f) * Suave;
		Libre->SetRelativeLocation(FVector(-Dist * K, 0.f, Z * K));
		Libre->SetRelativeRotation(FRotator(0.f, 180.f * Suave, 0.f));
		Libre->SetRelativeScale3D(FVector(1.f + 0.25f * FMath::Sin(A * PI)));
		if (Dist >= DistanciaHuida)
		{
			Libre->SetVisibility(false, true);
		}
	}
}

void AQuibarRedRescate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Latido de las luces: llama la atención sobre la meta.
	const UWorld* Mundo = GetWorld();
	const float Ahora = Mundo ? Mundo->GetTimeSeconds() : 0.f;
	const float Latido = 1.f + 0.45f * FMath::Sin(Ahora * 5.f);
	// El color oscila entre ámbar y rojo de alerta. Al liberar al pez las luces se apagan (ver Cortar).
	if (!bLiberado)
	{
		const float Alerta = 0.5f + 0.5f * FMath::Sin(Ahora * 5.f);
		const FLinearColor Color = FMath::Lerp(FLinearColor(1.f, 0.82f, 0.35f), ColorAlerta, Alerta);
		LuzFrente->SetLightColor(Color);
		LuzCielo->SetLightColor(Color);
		LuzFrente->SetIntensity(IntensidadFrente * Latido);
		LuzCielo->SetIntensity(IntensidadCielo * Latido);
	}

	if (!Mundo || !Mundo->IsGameWorld())
	{
		return;
	}
	if (bLiberado)
	{
		AplicarLiberacion(DeltaTime);
		return;
	}

	if (bForcejear)
	{
		AplicarForcejeo(Ahora);
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	if (bTeclaPrueba && PC->WasInputKeyJustPressed(TeclaPrueba))
	{
		Cortar();
		return;
	}
	if (bCortando)
	{
		ActualizarMinijuego(DeltaTime, PC);
		return;
	}
	if (!bMinijuego && bRequiereAccion && bPawnDentro)
	{
		for (const FKey& Tecla : TeclasAccion)
		{
			if (PC->WasInputKeyJustPressed(Tecla))
			{
				Cortar();
				return;
			}
		}
	}
}
