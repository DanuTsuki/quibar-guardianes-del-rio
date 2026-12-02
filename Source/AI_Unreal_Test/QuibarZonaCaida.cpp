#include "QuibarZonaCaida.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarPersonajeLibre.h"

AQuibarZonaCaida::AQuibarZonaCaida()
{
	PrimaryActorTick.bCanEverTick = false;

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	SetRootComponent(Zona);
	Zona->SetBoxExtent(FVector(700.f, 650.f, 600.f));
	Zona->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Zona->SetGenerateOverlapEvents(true);
	Zona->bDrawOnlyIfSelected = true;
	Zona->ShapeColor = FColor(255, 60, 200);
}

void AQuibarZonaCaida::BeginPlay()
{
	Super::BeginPlay();
	Zona->OnComponentBeginOverlap.AddDynamic(this, &AQuibarZonaCaida::AlSolapar);
}

void AQuibarZonaCaida::AlSolapar(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	ACharacter* J = Cast<ACharacter>(OtherActor);
	if (!J || J != UGameplayStatics::GetPlayerCharacter(this, 0))
	{
		return;
	}
	// `Destino` está en coordenadas de MUNDO (como dice su comentario). Antes se le aplicaba la transformación del actor y el jugador
	// reaparecía a decenas de metros, sobre el vacío, cayendo hasta `CaidaMortalZ` (quedaba "atrapado").
	if (AQuibarPersonajeLibre* Libre = Cast<AQuibarPersonajeLibre>(J))
	{
		Libre->Caer(true, Destino, GuinadaDestino);	// cae con animación, pierde una vida y reaparece en `Destino`
		return;
	}
	J->GetCharacterMovement()->StopMovementImmediately();
	J->SetActorLocationAndRotation(Destino, FRotator(0.f, GuinadaDestino, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}
