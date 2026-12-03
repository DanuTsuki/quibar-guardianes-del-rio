#include "QuibarCicloAmanecer.h"
#include "QuibarFinalNido.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "QuibarParedesCorredor.h"

namespace
{
	float Suave(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / FMath::Max(B - A, KINDA_SMALL_NUMBER), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	FLinearColor Hex(uint8 R, uint8 G, uint8 B)
	{
		return FLinearColor::FromSRGBColor(FColor(R, G, B));
	}

	/** Color normalizado a su canal máximo (el brillo va aparte, en la intensidad). */
	FLinearColor Normalizado(const FLinearColor& C)
	{
		const float Mx = FMath::Max(FMath::Max3(C.R, C.G, C.B), KINDA_SMALL_NUMBER);
		return FLinearColor(C.R / Mx, C.G / Mx, C.B / Mx);
	}

	/** Las 4 horas del generador (tabla LIGHT y paleta): 0 noche, 1 amanecer, 2 día, 3 atardecer. */
	struct FHora
	{
		FVector HaciaSol;	// dirección hacia el sol en coordenadas del generador (gltf: x, y arriba, z)
		FLinearColor ColorSol, Cielo, Zenit, Horizonte, Bruma;
		float Niebla;
	};

	const FHora& Hora(int32 I)
	{
		static const FHora Horas[4] = {
			{ FVector(-0.30f, 0.72f, -0.42f), FLinearColor(0.36f, 0.46f, 0.78f), FLinearColor(0.18f, 0.24f, 0.42f), Hex(5, 11, 36), Hex(41, 56, 120), Hex(35, 48, 102), 0.0028f },
			{ FVector(-0.55f, 0.48f, -0.50f), FLinearColor(1.00f, 0.74f, 0.62f), FLinearColor(0.52f, 0.46f, 0.64f), Hex(45, 63, 138), Hex(255, 193, 134), Hex(222, 165, 162), 0.0026f },
			{ FVector(0.45f, 0.82f, 0.38f), FLinearColor(0.86f, 0.82f, 0.72f), FLinearColor(0.45f, 0.50f, 0.58f), Hex(43, 137, 238), Hex(216, 242, 255), Hex(189, 224, 244), 0.0022f },
			{ FVector(0.15f, 0.42f, -0.85f), FLinearColor(1.08f, 0.68f, 0.38f), FLinearColor(0.56f, 0.42f, 0.54f), Hex(43, 36, 104), Hex(255, 158, 61), Hex(240, 133, 101), 0.0025f },
		};
		return Horas[FMath::Clamp(I, 0, 3)];
	}

	/** gltf (x, y arriba, z) -> UE (x, z, y). */
	FVector HaciaUE(const FVector& V)
	{
		return FVector(V.X, V.Z, V.Y);
	}
}

AQuibarCicloAmanecer::AQuibarCicloAmanecer()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")));
}

void AQuibarCicloAmanecer::Buscar()
{
	if (bBuscado || !GetWorld())
	{
		return;
	}
	bBuscado = true;
	Sol = Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(this, ADirectionalLight::StaticClass()));
	LuzCielo = Cast<ASkyLight>(UGameplayStatics::GetActorOfClass(this, ASkyLight::StaticClass()));
	Niebla = Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(this, AExponentialHeightFog::StaticClass()));
	if (const AQuibarParedesCorredor* C = Cast<AQuibarParedesCorredor>(UGameplayStatics::GetActorOfClass(this, AQuibarParedesCorredor::StaticClass())))
	{
		if (C->PuntosIzquierda.Num() > 1)
		{
			YInicio = C->PuntosIzquierda[0].Y;
			YFin = C->PuntosIzquierda.Last().Y;
		}
	}

	// anillos 2.5D: etiqueta N4_Anillo + N4_R0..N4_R5 (cielo, nubes, cordillera, cerros, colinas, represa)
	MatAnillos.Reset();
	TArray<AActor*> Anillos;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("N4_Anillo"), Anillos);
	for (AActor* A : Anillos)
	{
		UStaticMeshComponent* C = A ? A->FindComponentByClass<UStaticMeshComponent>() : nullptr;
		if (!C)
		{
			continue;
		}
		for (int32 i = 0; i < 6; ++i)
		{
			if (A->ActorHasTag(*FString::Printf(TEXT("N4_R%d"), i)))
			{
				if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0))
				{
					MatAnillos.Add(i, M);
				}
			}
		}
	}

	TArray<AActor*> Orbes;
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("N3_SolOrbe"), Orbes);
	OrbesSol.Reset();
	for (AActor* A : Orbes)
	{
		OrbesSol.Add(A);
	}
	Orbes.Reset();
	UGameplayStatics::GetAllActorsWithTag(this, TEXT("N3_LunaOrbe"), Orbes);
	OrbesLuna.Reset();
	for (AActor* A : Orbes)
	{
		OrbesLuna.Add(A);
	}
}

float AQuibarCicloAmanecer::ProgresoDelJugador() const
{
	const APawn* J = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!J || FMath::IsNearlyEqual(YInicio, YFin))
	{
		return ProgresoManual;
	}
	// Progreso por el camino (0 = cumbre de noche, 1 = represa): como el generador, bajada recorrida / total.
	const float Avance = FMath::Clamp((YInicio - J->GetActorLocation().Y) / (YInicio - YFin), 0.f, 1.f);
	return FMath::Lerp(ProgresoMinimo, ProgresoFinal, FMath::Pow(Avance, CurvaAvance));
}

void AQuibarCicloAmanecer::AplicarProgresoManual()
{
	bBuscado = false;
	Buscar();
	Progreso = ProgresoManual;
	Aplicar(Progreso);
}

#if WITH_EDITOR
void AQuibarCicloAmanecer::PostEditChangeProperty(FPropertyChangedEvent& Evento)
{
	Super::PostEditChangeProperty(Evento);
	if (GetWorld() && !GetWorld()->IsGameWorld())
	{
		AplicarProgresoManual();
	}
}
#endif

void AQuibarCicloAmanecer::BeginPlay()
{
	Super::BeginPlay();
	Buscar();
	Progreso = bAtadoAlJugador ? ProgresoDelJugador() : ProgresoManual;
	Aplicar(Progreso);

	// En el juego exportado, al llegar desde el selector la captura inicial del SkyLight sale mal (suelo y árboles negros).
	// Se repite cuando el nivel ya está cargado; con ticker porque la pantalla de misión deja el juego en pausa.
	ProgramarRecapturaCielo(0.3f);
	ProgramarRecapturaCielo(1.5f);
}

void AQuibarCicloAmanecer::ProgramarRecapturaCielo(float Retardo)
{
	TWeakObjectPtr<AQuibarCicloAmanecer> Yo(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Yo](float)
	{
		if (Yo.IsValid() && Yo->LuzCielo && Yo->LuzCielo->GetLightComponent())
		{
			Yo->LuzCielo->GetLightComponent()->RecaptureSky();
		}
		return false; // una sola vez
	}), Retardo);
}

void AQuibarCicloAmanecer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	const float Objetivo = bAtadoAlJugador ? ProgresoDelJugador() : ProgresoManual;
	Progreso = FMath::FInterpTo(Progreso, Objetivo, DeltaTime, SuavizadoCiclo);
	if (FMath::Abs(Progreso - UltimoAplicado) < 0.0005f)
	{
		return;	// optimización: el jugador no avanzó lo suficiente para que se note
	}
	UltimoAplicado = Progreso;
	Aplicar(Progreso);
}

void AQuibarCicloAmanecer::Aplicar(float P)
{
	P = FMath::Clamp(P, 0.f, 1.f);

	// Tramos del generador: noche -> amanecer (0..26 %), amanecer -> día (26..52 %), día -> atardecer (52..88 %).
	int32 HA = 0, HB = 1;
	float M = 0.f;
	if (P < 0.26f)
	{
		HA = 0; HB = 1; M = P / 0.26f;
	}
	else if (P < 0.52f)
	{
		HA = 1; HB = 2; M = (P - 0.26f) / 0.26f;
	}
	else
	{
		HA = 2; HB = 3; M = FMath::Min(1.f, (P - 0.52f) / 0.36f);
	}
	const FHora& A = Hora(HA);
	const FHora& B = Hora(HB);
	const FVector HaciaSolUE = FMath::Lerp(HaciaUE(A.HaciaSol).GetSafeNormal(), HaciaUE(B.HaciaSol).GetSafeNormal(), M).GetSafeNormal();
	const FLinearColor ColorSolMezcla = FMath::Lerp(A.ColorSol, B.ColorSol, M);
	const FLinearColor Zenit = FMath::Lerp(A.Zenit, B.Zenit, M);
	const FLinearColor Horiz = FMath::Lerp(A.Horizonte, B.Horizonte, M);
	const FLinearColor Bruma = FMath::Lerp(A.Bruma, B.Bruma, M);
	const FLinearColor CieloMezcla = FMath::Lerp(A.Cielo, B.Cielo, M);
	const float FogRatio = FMath::Lerp(A.Niebla, B.Niebla, M) / 0.0025f;

	// intensidades por hora (luna, sol del alba, sol del día, sol del atardecer) y luz del cielo
	const float IntSol[4] = { IntensidadLuna, IntensidadSolAlba, IntensidadSolDia, IntensidadSolAtardecer };
	const float IntCielo[4] = { CieloNoche, CieloAlba, CieloDia, CieloAtardecer };
	const float Intensidad = FMath::Lerp(IntSol[HA], IntSol[HB], M);
	const float IntensidadCielo = FMath::Lerp(IntCielo[HA], IntCielo[HB], M);
	const float Alba = Suave(0.02f, 0.2f, P);	// el disco del sol aparece cuando amanece

	// --- luz principal: luna de noche, sol después (dirección y color del generador)
	if (Sol && Sol->GetLightComponent())
	{
		Sol->SetActorRotation((-HaciaSolUE).Rotation());
		UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(Sol->GetLightComponent());
		L->SetLightColor(Normalizado(ColorSolMezcla));
		L->SetIntensity(Intensidad * FMath::Min(FMath::Max3(ColorSolMezcla.R, ColorSolMezcla.G, ColorSolMezcla.B), 1.1f));

		// disco del sol, siempre en la dirección de la que viene la luz
		for (AActor* O : OrbesSol)
		{
			if (!O)
			{
				continue;
			}
			O->SetActorHiddenInGame(Alba < 0.02f);
			O->SetActorLocation(CentroFondo + HaciaSolUE * DistanciaSol);
			O->SetActorScale3D(FVector(0.035f * DistanciaSol / 50.f));
		}
	}

	if (LuzCielo && LuzCielo->GetLightComponent())
	{
		LuzCielo->GetLightComponent()->SetLightColor(Normalizado(CieloMezcla));
		LuzCielo->GetLightComponent()->SetIntensity(IntensidadCielo);
	}

	if (Niebla && Niebla->GetComponent())
	{
		Niebla->GetComponent()->SetFogInscatteringColor(Bruma);
		Niebla->GetComponent()->SetFogDensity(DensidadNiebla * FogRatio);
	}

	// --- materiales (cielo, disco del sol, luces nocturnas) por colección de parámetros
	if (Coleccion)
	{
		UKismetMaterialLibrary::SetVectorParameterValue(this, Coleccion, TEXT("ColorZenit"), Zenit);
		UKismetMaterialLibrary::SetVectorParameterValue(this, Coleccion, TEXT("ColorHorizonte"), Horiz);
		UKismetMaterialLibrary::SetVectorParameterValue(this, Coleccion, TEXT("ColorSol"), ColorSolMezcla);
		UKismetMaterialLibrary::SetScalarParameterValue(this, Coleccion, TEXT("LuzNoche"), 1.f - Suave(0.26f, 0.52f, P));
		const float PNoche = 1.f - Suave(0.f, 0.26f, P);
		const float PDia = Suave(0.26f, 0.52f, P);
		UKismetMaterialLibrary::SetScalarParameterValue(this, Coleccion, TEXT("PesoNoche"), PNoche);
		UKismetMaterialLibrary::SetScalarParameterValue(this, Coleccion, TEXT("PesoAmanecer"), FMath::Max(0.f, 1.f - PNoche - PDia));
		UKismetMaterialLibrary::SetScalarParameterValue(this, Coleccion, TEXT("PesoDia"), PDia);
		UKismetMaterialLibrary::SetScalarParameterValue(this, Coleccion, TEXT("FondoDia"), Suave(0.2f, 0.52f, P));
		UKismetMaterialLibrary::SetVectorParameterValue(this, Coleccion, TEXT("ColorAnillos"), FLinearColor::White);
	}

	// --- anillos 2.5D (cielo, nubes, cordillera, cerros, colinas, represa): mezcla de las texturas de dos horas
	for (const TPair<int32, TObjectPtr<UMaterialInstanceDynamic>>& Par : MatAnillos)
	{
		UMaterialInstanceDynamic* Mat = Par.Value;
		const int32 IA = Par.Key * 4 + HA, IB = Par.Key * 4 + HB;
		if (!Mat || !TexturasAnillos.IsValidIndex(IA) || !TexturasAnillos.IsValidIndex(IB))
		{
			continue;
		}
		Mat->SetTextureParameterValue(TEXT("TexA"), TexturasAnillos[IA].LoadSynchronous());
		Mat->SetTextureParameterValue(TEXT("TexB"), TexturasAnillos[IB].LoadSynchronous());
		Mat->SetScalarParameterValue(TEXT("Mezcla"), M);
	}

	// --- luna: visible arriba de noche y se desvanece al amanecer
	{
		const FVector HaciaLunaUE = HaciaUE(Hora(0).HaciaSol).GetSafeNormal();
		for (AActor* O : OrbesLuna)
		{
			if (!O)
			{
				continue;
			}
			O->SetActorHiddenInGame(P > 0.26f);
			O->SetActorLocation(CentroFondo + HaciaLunaUE * DistanciaSol);
			O->SetActorScale3D(FVector(0.03f * DistanciaSol / 50.f));
		}
	}
}
