#include "QuibarAnimadorTierra.h"
#include "QuibarCansadoWidget.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

namespace
{
	const FProperty* BuscarPropiedad(const UClass* Clase, const TCHAR* Nombre)
	{
		for (TFieldIterator<FProperty> It(Clase); It; ++It)
		{
			if (It->GetName().Equals(Nombre, ESearchCase::IgnoreCase))
			{
				return *It;
			}
		}
		return nullptr;
	}
}

UQuibarAnimadorTierra::UQuibarAnimadorTierra()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork; // después de la lógica del Blueprint del corredor

	auto Clip = [](const TCHAR* Nombre) -> UAnimSequence*
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/Personaje/SKM_Quibar_Anim_%s.SKM_Quibar_Anim_%s"), Nombre, Nombre);
		return ConstructorHelpers::FObjectFinder<UAnimSequence>(*Ruta).Object;
	};
	AnimIdle = Clip(TEXT("Idle_Land"));
	AnimCorrer = Clip(TEXT("Run"));
	AnimSaltoInicio = Clip(TEXT("Jump_Start"));
	AnimSaltoAire = Clip(TEXT("Jump_Loop"));
	AnimAterrizar = Clip(TEXT("Jump_Land"));
	AnimTropiezo = Clip(TEXT("Stumble"));
	AnimLanzar = Clip(TEXT("Throw"));
	AnimCelebrar = Clip(TEXT("Celebrate_Land"));
	AnimDesplome = Clip(TEXT("Stumble"));
	ClasePanelCansado = UQuibarCansadoWidget::StaticClass();	// respaldo simple si falta el Widget Blueprint bonito
	static ConstructorHelpers::FClassFinder<UUserWidget> PanelCansado(TEXT("/Game/Quibar/UI/Caida/WBP_QuibarCansado"));
	if (PanelCansado.Succeeded())
	{
		ClasePanelCansado = PanelCansado.Class;
	}
	static ConstructorHelpers::FClassFinder<UUserWidget> PanelCaida(TEXT("/Game/Quibar/UI/Caida/WBP_QuibarCaida"));
	if (PanelCaida.Succeeded())
	{
		ClasePanelCaida = PanelCaida.Class;
	}
}

void UQuibarAnimadorTierra::BeginPlay()
{
	Super::BeginPlay();
	if (ACharacter* Dueno = Cast<ACharacter>(GetOwner()))
	{
		Malla = Dueno->GetMesh();
		Mov = Dueno->GetCharacterMovement();
		PropTropezando = BuscarPropiedad(Dueno->GetClass(), TEXT("Tropezando"));
		PropVelCaida = BuscarPropiedad(Dueno->GetClass(), TEXT("VelCaida"));
	}
	CambiarEstado(EEstado::Suelo, AnimIdle, true);
}

bool UQuibarAnimadorTierra::LeerBool(const FProperty* P, const UObject* Objeto) const
{
	if (const FBoolProperty* B = CastField<FBoolProperty>(P))
	{
		return B->GetPropertyValue_InContainer(Objeto ? Objeto : GetOwner());
	}
	return false;
}

int32 UQuibarAnimadorTierra::LeerEntero(const FProperty* P, const UObject* Objeto) const
{
	if (const FIntProperty* I = CastField<FIntProperty>(P))
	{
		return I->GetPropertyValue_InContainer(Objeto);
	}
	return 0;
}

float UQuibarAnimadorTierra::LeerFloat(const FProperty* P) const
{
	if (const FDoubleProperty* D = CastField<FDoubleProperty>(P))
	{
		return float(D->GetPropertyValue_InContainer(GetOwner()));
	}
	if (const FFloatProperty* F = CastField<FFloatProperty>(P))
	{
		return F->GetPropertyValue_InContainer(GetOwner());
	}
	return 0.f;
}

void UQuibarAnimadorTierra::Reproducir(UAnimSequence* Clip, bool bBucle, float Ritmo)
{
	USkeletalMeshComponent* M = Malla.Get();
	if (!M || !Clip)
	{
		return;
	}
	// El Blueprint puede haber vuelto al modo Animation Blueprint o puesto otro clip: se reimpone el nuestro.
	// SetAnimInstanceClass (FinTropiezo/Reaparecer) puede destruir la instancia de un solo clip sin cambiar el modo.
	// No comparar con AnimationData.AnimToPlay: el motor solo lo actualiza sin instancia y reiniciaría el clip cada cuadro.
	UAnimSingleNodeInstance* Nodo = M->GetSingleNodeInstance();
	if (M->GetAnimationMode() != EAnimationMode::AnimationSingleNode || !Nodo || Nodo->GetCurrentAsset() != Clip || ClipActual != Clip)
	{
		M->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		M->PlayAnimation(Clip, bBucle);
		ClipActual = Clip;
	}
	M->SetPlayRate(Ritmo);
}

void UQuibarAnimadorTierra::CambiarEstado(EEstado Nuevo, UAnimSequence* Clip, bool bBucle, float Ritmo, float InicioFraccion)
{
	Estado = Nuevo;
	TiempoEstado = 0.f;
	ClipActual = nullptr; // fuerza a reproducir el clip desde el principio
	Reproducir(Clip, bBucle, Ritmo);
	if (InicioFraccion > 0.f && Clip)
	{
		if (USkeletalMeshComponent* M = Malla.Get())
		{
			M->SetPosition(Clip->GetPlayLength() * InicioFraccion, false);
		}
	}
}

void UQuibarAnimadorTierra::Aterrizar(float Rapidez)
{
	// Corriendo, el clip de aterrizaje termina cuando el personaje ya está metros más adelante: se pasa directo a correr.
	if (bOmitirAterrizajeCorriendo && Rapidez > VelocidadMinCarrera)
	{
		CambiarEstado(EEstado::Suelo, AnimCorrer, true, FMath::Clamp(Rapidez / VelocidadReferencia, 0.5f, 2.f));
	}
	else
	{
		CambiarEstado(EEstado::Aterrizando, AnimAterrizar, false, RitmoAterrizaje);
	}
}

void UQuibarAnimadorTierra::MostrarPanelCaida()
{
	MostrarPanelDe(ClasePanelCaida);
}

void UQuibarAnimadorTierra::MostrarPanelCansado()
{
	MostrarPanelDe(ClasePanelCansado);
}

void UQuibarAnimadorTierra::MostrarPanelDe(TSubclassOf<UUserWidget> Clase)
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !Clase)
	{
		return;
	}
	if (UUserWidget* Panel = CreateWidget<UUserWidget>(PC, Clase))
	{
		Panel->AddToViewport(100);
		// Solo UI: el panel recibe Espacio / mando para reiniciar (el corredor ya está desactivado).
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Panel->TakeWidget());
		PC->SetInputMode(Modo);
		PC->bShowMouseCursor = true;
	}
}

void UQuibarAnimadorTierra::Lanzar()
{
	if (Estado == EEstado::Celebrando)
	{
		return;
	}
	if (Estado != EEstado::Lanzando || TiempoEstado > 0.35f)
	{
		CambiarEstado(EEstado::Lanzando, AnimLanzar, false);
	}
}

void UQuibarAnimadorTierra::Celebrar()
{
	if (Estado != EEstado::Celebrando)
	{
		CambiarEstado(EEstado::Celebrando, AnimCelebrar, true);
	}
}

void UQuibarAnimadorTierra::Liberar()
{
	CambiarEstado(EEstado::Suelo, AnimIdle, true);
}

void UQuibarAnimadorTierra::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	UCharacterMovementComponent* M = Mov.Get();
	if (!Malla.IsValid() || !M)
	{
		return;
	}
	TiempoEstado += Dt;

	// Sin vidas: caída final, se congela en el suelo (manda sobre todo lo demás; el BP corta los timers en Agotarse).
	if (Estado == EEstado::Desplomado)
	{
		Reproducir(AnimDesplome, false, RitmoDesplome);
		return;
	}
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (!PropAgotado)
		{
			PropAgotado = BuscarPropiedad(GI->GetClass(), TEXT("Agotado"));
			PropVidas = BuscarPropiedad(GI->GetClass(), TEXT("Vidas"));
		}
		if (LeerBool(PropAgotado, GI))
		{
			if (LeerEntero(PropVidas, GI) <= 0)
			{
				CambiarEstado(EEstado::Desplomado, AnimDesplome, false, RitmoDesplome);
				GetWorld()->GetTimerManager().SetTimer(TimerPanelCaida, this, &UQuibarAnimadorTierra::MostrarPanelCaida, RetardoPanelCaida, false);
			}
			else
			{
				Reproducir(AnimIdle, true); // se acabó el tiempo: Quíbar queda quieto y cansado (el BP desactiva el movimiento)
				if (!bPanelCansadoPedido)
				{
					bPanelCansadoPedido = true;
					GetWorld()->GetTimerManager().SetTimer(TimerPanelCaida, this, &UQuibarAnimadorTierra::MostrarPanelCansado, RetardoPanelCansado, false);
				}
			}
			return;
		}
	}

	const bool bTropezando = LeerBool(PropTropezando);

	// Caer (zanja/abismo) apaga el movimiento (MOVE_None) hasta Reaparecer; VelCaida no se reinicia, no sirve de señal.
	const bool bEnZanja = M->MovementMode == MOVE_None;
	const bool bEnAire = M->IsFalling();
	const float Rapidez = M->Velocity.Size2D();

	// Estados finales y "de una vez": mandan sobre el resto.
	if (Estado == EEstado::Celebrando)
	{
		Reproducir(AnimCelebrar, true);
		return;
	}
	if (Estado == EEstado::Lanzando)
	{
		const float Duracion = AnimLanzar ? AnimLanzar->GetPlayLength() : 0.6f;
		if (TiempoEstado < Duracion)
		{
			Reproducir(AnimLanzar, false);
			return;
		}
		CambiarEstado(EEstado::Suelo, AnimIdle, true);
	}

	// La caída a la zanja manda sobre el tropiezo (el BP también marca Tropezando mientras cae).
	if (bEnZanja)
	{
		Reproducir(AnimSaltoAire, true);
		Estado = EEstado::Aire;
		bEnAireAntes = true;
		bEnZanjaAntes = true;
		bTropezandoAntes = false;
		return;
	}
	if (bEnZanjaAntes)
	{
		// Reaparece: se vuelve al suelo desde cero, sin arrastrar el estado de caída.
		bEnZanjaAntes = false;
		bEnAireAntes = bEnAire;
		CambiarEstado(EEstado::Suelo, AnimIdle, true);
	}

	if (bTropezando)
	{
		if (!bTropezandoAntes)
		{
			CambiarEstado(EEstado::Tropiezo, AnimTropiezo, false);
		}
		bTropezandoAntes = true;
		Reproducir(AnimTropiezo, false);
		bEnAireAntes = bEnAire;
		return;
	}
	if (bTropezandoAntes)
	{
		bTropezandoAntes = false;
		CambiarEstado(EEstado::Suelo, AnimIdle, true);
	}

	if (bEnAire && !bEnAireAntes)
	{
		// Despega: con impulso hacia arriba arranca el salto; si se cae de un borde va directo al clip de aire.
		if (M->Velocity.Z > 100.f && AnimSaltoInicio)
		{
			CambiarEstado(EEstado::Despegue, AnimSaltoInicio, false, RitmoSaltoInicio, InicioSaltoFraccion);
		}
		else
		{
			CambiarEstado(EEstado::Aire, AnimSaltoAire, true);
		}
	}
	else if (!bEnAire && bEnAireAntes)
	{
		Aterrizar(Rapidez);
	}
	bEnAireAntes = bEnAire;

	switch (Estado)
	{
	case EEstado::Despegue:
	{
		const float Duracion = AnimSaltoInicio ? AnimSaltoInicio->GetPlayLength() * (1.f - InicioSaltoFraccion) / RitmoSaltoInicio : 0.2f;
		if (!bEnAire)
		{
			Aterrizar(Rapidez);
		}
		else if (TiempoEstado >= Duracion)
		{
			CambiarEstado(EEstado::Aire, AnimSaltoAire, true);
		}
		else
		{
			Reproducir(AnimSaltoInicio, false, RitmoSaltoInicio);
		}
		break;
	}
	case EEstado::Aire:
		Reproducir(AnimSaltoAire, true);
		break;
	case EEstado::Aterrizando:
	{
		const float Duracion = AnimAterrizar ? AnimAterrizar->GetPlayLength() / RitmoAterrizaje : 0.2f;
		if (bEnAire)
		{
			CambiarEstado(EEstado::Aire, AnimSaltoAire, true);
		}
		else if (TiempoEstado >= Duracion)
		{
			CambiarEstado(EEstado::Suelo, AnimIdle, true);
		}
		else
		{
			Reproducir(AnimAterrizar, false, RitmoAterrizaje);
		}
		break;
	}
	default: // Suelo
		if (Rapidez > VelocidadMinCarrera)
		{
			Reproducir(AnimCorrer, true, FMath::Clamp(Rapidez / VelocidadReferencia, 0.5f, 2.f));
		}
		else
		{
			Reproducir(AnimIdle, true);
		}
		break;
	}
}
