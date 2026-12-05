#include "QuibarCriatura.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "QuibarNadador.h"

namespace
{
#include "QuibarFaunaDatos.inl"

	const FQuibarCriaturaDef* BuscarDef(FName Especie)
	{
		const FString Nombre = Especie.ToString();
		for (const FQuibarCriaturaDef& D : GQuibarFauna)
		{
			if (Nombre == D.Especie)
			{
				return &D;
			}
		}
		return nullptr;
	}

	/** Claves de la animación (nado.bin), cargadas una sola vez. Vacío si falta el archivo: las piezas quedan en reposo. */
	const TArray<float>& ClavesNado()
	{
		static TArray<float> Datos;
		static bool bCargado = false;
		if (!bCargado)
		{
			bCargado = true;
			TArray<uint8> Bytes;
			const FString Ruta = FPaths::ProjectContentDir() / TEXT("Quibar/Fauna/nado.bin");
			if (FFileHelper::LoadFileToArray(Bytes, *Ruta) && Bytes.Num() % sizeof(float) == 0)
			{
				Datos.SetNumUninitialized(Bytes.Num() / sizeof(float));
				FMemory::Memcpy(Datos.GetData(), Bytes.GetData(), Bytes.Num());
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("QuibarCriatura: no se pudo leer %s; las criaturas no se animan."), *Ruta);
			}
		}
		return Datos;
	}

	constexpr float DuracionClip = (GQuibarFaunaFrames - 1) * GQuibarFaunaDt;
}

AQuibarCriatura::AQuibarCriatura()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f;
	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	SetRootComponent(Raiz);
}

void AQuibarCriatura::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Construir();
	if (bFaseAleatoria)
	{
		FRandomStream Azar(GetTypeHash(GetFName()));
		Reloj = Azar.FRand() * DuracionClip;
	}
	Evaluar(Reloj);
}

void AQuibarCriatura::BeginPlay()
{
	Super::BeginPlay();
	// Las piezas son transitorias: el actor duplicado a PIE o cargado en juego llega sin ellas.
	if (Componentes.IsEmpty())
	{
		Construir();
		if (bFaseAleatoria)
		{
			FRandomStream Azar(GetTypeHash(GetFName()));
			Reloj = Azar.FRand() * DuracionClip;
		}
		Evaluar(Reloj);
	}
	Origen = GetActorLocation();
	YawBase = GetActorRotation().Yaw;
	YawObjetivo = YawBase;
	CrearNombre();
}

namespace
{
	/** Nombre común en español de cada especie; vacío = sin cartel (aparejos). */
	FText NombreComun(const FName Especie)
	{
		static const TMap<FName, const TCHAR*> Tabla = {
			{TEXT("pocha_lagos"), TEXT("Pocha de los lagos")},
			{TEXT("carmelita_conce"), TEXT("Carmelita de Concepción")},
			{TEXT("bagre_grande"), TEXT("Bagre grande")},
			{TEXT("pejerrey_chileno"), TEXT("Pejerrey chileno")},
			{TEXT("trucha_arcoiris"), TEXT("Trucha arcoíris")},
			{TEXT("trucha_cafe"), TEXT("Trucha café")},
			{TEXT("carpa_comun"), TEXT("Carpa común")},
			{TEXT("enemigo_trucha_feroz"), TEXT("Trucha")},
			{TEXT("enemigo_pancora_biobio"), TEXT("Pancora")},
			{TEXT("enemigo_vison_invasor"), TEXT("(En Investigación)")},
			{TEXT("enemigo_ave_zambullidora"), TEXT("(En Investigación)")},
		};
		const TCHAR* const* Nombre = Tabla.Find(Especie);
		return Nombre ? FText::FromString(*Nombre) : FText::GetEmpty();
	}
}

void AQuibarCriatura::CrearNombre()
{
	const FText Texto = NombreVisible.IsEmpty() ? NombreComun(Especie) : NombreVisible;
	bTieneCartel = bMostrarNombre && !Texto.IsEmpty();
	if (!bTieneCartel)
	{
		return;
	}
	TextoCartel = Texto;
	FVector Centro, Extension;
	GetActorBounds(false, Centro, Extension);
	ZNombre = (Centro.Z + Extension.Z - GetActorLocation().Z) + AlturaNombre;
}

bool AQuibarCriatura::ObtenerCartel(FText& Texto, FColor& Color, FVector& Pos, float& Distancia) const
{
	if (!bTieneCartel)
	{
		return false;
	}
	Texto = TextoCartel;
	Color = Especie.ToString().StartsWith(TEXT("enemigo_")) ? ColorNombreEnemigo : ColorNombre;
	Pos = GetActorLocation() + FVector(0.f, 0.f, ZNombre);
	const APawn* Nadador = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector D = Nadador ? Nadador->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	Distancia = FMath::Sqrt(D.X * D.X + D.Z * D.Z);
	return true;
}

void AQuibarCriatura::Construir()
{
	for (UStaticMeshComponent* C : Componentes)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	Componentes.Reset();
	Def = BuscarDef(Especie);
	if (!Def)
	{
		UE_LOG(LogTemp, Warning, TEXT("QuibarCriatura: especie desconocida '%s'."), *Especie.ToString());
		return;
	}

	auto Crear = [this](const FString& Parte, USceneComponent* Padre) -> UStaticMeshComponent*
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Nivel2_Biobio/Fauna/%s/%s.%s"), *Especie.ToString(), *Parte, *Parte);
		UStaticMesh* Malla = LoadObject<UStaticMesh>(nullptr, *Ruta);
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		C->SetStaticMesh(Malla);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->bReceivesDecals = false;
		C->SetupAttachment(Padre);
		C->RegisterComponent();
		Componentes.Add(C);
		return C;
	};

	Crear(TEXT("Cuerpo"), Raiz);
	for (const FQuibarParteDef& P : Def->Partes)
	{
		USceneComponent* Padre = P.Padre >= 0 ? Componentes[P.Padre + 1].Get() : Raiz.Get();
		Crear(P.Nombre, Padre);
	}

	// Patas (..._Pata_N): fases alternadas, cada pata en contrafase con su vecina de delante y con la del lado opuesto.
	FasePata.Init(-1.f, Def->Partes.Num());
	for (int32 i = 0; i < Def->Partes.Num(); ++i)
	{
		const FString Nombre = Def->Partes[i].Nombre;
		const int32 Pos = Nombre.Find(TEXT("_Pata_"));
		if (Pos != INDEX_NONE)
		{
			const int32 N = FCString::Atoi(*Nombre.Mid(Pos + 6));
			FasePata[i] = ((((N - 1) / 2) + (N % 2)) % 2) * PI;
		}
	}
	bPiesMedidos = false;
}

void AQuibarCriatura::Evaluar(float Tiempo)
{
	if (!Def || Componentes.Num() != Def->Partes.Num() + 1)
	{
		return;
	}
	const TArray<float>& K = ClavesNado();
	const bool bHayClaves = K.Num() >= GQuibarFaunaFrames * 3;

	const float Cuadro = FMath::Clamp(Tiempo / GQuibarFaunaDt, 0.f, float(GQuibarFaunaFrames - 1));
	const int32 I0 = FMath::Min(int32(Cuadro), GQuibarFaunaFrames - 2);
	const int32 I1 = I0 + 1;
	const float A = Cuadro - I0;

	for (int32 i = 0; i < Def->Partes.Num(); ++i)
	{
		const FQuibarParteDef& P = Def->Partes[i];
		FQuat Rot = P.RotReposo;
		FVector Loc = P.LocReposo;
		if (bAnimar && bHayClaves)
		{
			if (P.OffRot >= 0 && K.IsValidIndex(P.OffRot + I1 * 4 + 3))
			{
				const float* Q0 = &K[P.OffRot + I0 * 4];
				const float* Q1 = &K[P.OffRot + I1 * 4];
				Rot = FQuat::Slerp(FQuat(Q0[0], Q0[1], Q0[2], Q0[3]), FQuat(Q1[0], Q1[1], Q1[2], Q1[3]), A);
			}
			if (P.OffLoc >= 0 && K.IsValidIndex(P.OffLoc + I1 * 3 + 2))
			{
				const float* V0 = &K[P.OffLoc + I0 * 3];
				const float* V1 = &K[P.OffLoc + I1 * 3];
				Loc = FMath::Lerp(FVector(V0[0], V0[1], V0[2]), FVector(V1[0], V1[1], V1[2]), A);
			}
		}
		if (bCaminarSuelo && FasePata.IsValidIndex(i) && FasePata[i] >= 0.f)
		{
			// Paso: la pata barre hacia delante/atrás (giro en Z) y se levanta (giro en X, hacia el lado de la pata) en media vuelta.
			const float Fase = RelojPaso + FasePata[i];
			const float Barrido = FMath::Sin(Fase) * AmplitudPaso;
			const float Levante = FMath::Max(0.f, FMath::Cos(Fase)) * AmplitudPaso * 0.6f * (P.LocReposo.Y < 0.f ? -1.f : 1.f);
			Rot = FQuat(FVector::UpVector, FMath::DegreesToRadians(Barrido))
				* FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Levante)) * Rot;
		}
		// v' = Fold(Animada(v)): en notación FTransform se aplica primero la animada y después la fija.
		const FTransform Rel = FTransform(Rot.GetNormalized(), Loc) * FTransform(P.FoldRot, P.FoldLoc);
		if (UStaticMeshComponent* C = Componentes[i + 1])
		{
			C->SetRelativeTransform(Rel);
		}
	}
}

void AQuibarCriatura::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* Mundo = GetWorld();
	const bool bJuego = Mundo && Mundo->IsGameWorld();
	if (bJuego && bPicaAlTocar)
	{
		ComprobarPica();
	}
	// En juego, lo que no se ve no se calcula (30 FPS en el equipo del kiosco).
	if (bJuego && !WasRecentlyRendered(0.5f))
	{
		return;
	}

	if (bCaminarSuelo && bJuego && VelocidadNado > 0.f)
	{
		RelojPaso = FMath::Fmod(RelojPaso + DeltaTime * FrecuenciaPaso * TWO_PI, TWO_PI);
	}
	if (bAnimar || bCaminarSuelo)
	{
		Reloj = FMath::Fmod(Reloj + DeltaTime * VelocidadAnimacion * (bBailando ? 3.f : 1.f), DuracionClip);
		Evaluar(Reloj);
	}
	if (bJuego && bBailando)
	{
		AplicarBaile(DeltaTime);
		return;
	}

	if (bJuego && VelocidadNado > 0.f)
	{
		const FRotator Actual = GetActorRotation();
		const float Delta = FMath::FindDeltaAngleDegrees(Actual.Yaw, YawObjetivo);
		if (FMath::Abs(Delta) > 2.f)
		{
			const float Paso = FMath::Min(FMath::Abs(Delta), VelocidadGiro * DeltaTime);
			SetActorRotation(FRotator(Actual.Pitch, Actual.Yaw + FMath::Sign(Delta) * Paso, Actual.Roll));
		}
		else
		{
			// Avanza en horizontal aunque el cuerpo esté inclinado (sube/baja).
			AddActorWorldOffset(FRotator(0.f, GetActorRotation().Yaw, 0.f).Vector() * VelocidadNado * DeltaTime);
			const FVector Base = FRotator(0.f, YawBase, 0.f).Vector();
			const float Avance = FVector::DotProduct(GetActorLocation() - Origen, Base);
			if (Avance > Recorrido)
			{
				YawObjetivo = YawBase + 180.f;
			}
			else if (Avance < 0.f)
			{
				YawObjetivo = YawBase;
			}
		}
	}

	if (bJuego && AmplitudVertical > 0.f)
	{
		// Sube y baja con el reloj del mundo (no se desincroniza si deja de verse un rato) y se inclina hacia donde va.
		const float W = TWO_PI / FMath::Max(PeriodoVertical, 1.f);
		const float Angulo = Mundo->GetTimeSeconds() * W + FaseVertical * TWO_PI;
		FVector Pos = GetActorLocation();
		Pos.Z = Origen.Z + AmplitudVertical * FMath::Sin(Angulo);
		SetActorLocation(Pos);
		const float Vz = AmplitudVertical * W * FMath::Cos(Angulo);
		const float Inclinacion = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Vz, FMath::Max(VelocidadNado, 150.f))), -70.f, 70.f);
		const FRotator Actual = GetActorRotation();
		SetActorRotation(FRotator(Inclinacion, Actual.Yaw, Actual.Roll));
	}

	if (bJuego && bCaminarSuelo)
	{
		SeguirSuelo(DeltaTime);
	}
}

void AQuibarCriatura::Bailar()
{
	if (bBailando)
	{
		return;
	}
	bBailando = true;
	TBaile = 0.f;
	PosBaile = GetActorLocation();
	EscalaBaile = GetActorScale3D();
	YawBaile = GetActorRotation().Yaw;
	bAnimar = true;
}

void AQuibarCriatura::AplicarBaile(float Dt)
{
	TBaile += Dt * VelocidadBaile;
	const float T = TBaile;
	// Cada pez con su propio ritmo y sentido de giro, así no bailan sincronizados.
	const uint32 Hash = GetTypeHash(GetFName());
	const float Fase = (Hash & 0xFF) / 255.f * TWO_PI;
	const float Sentido = (Hash & 0x100) ? 1.f : -1.f;

	const float Brinco = AlturaBaile * FMath::Abs(FMath::Sin(T * 5.f + Fase));
	const FVector Pos = PosBaile + FVector(70.f * FMath::Sin(T * 3.f + Fase), 0.f, Brinco);
	const FRotator Rot(
		35.f * FMath::Sin(T * 4.f + Fase * 2.f),
		YawBaile + 45.f * FMath::Sin(T * 6.f + Fase),
		Sentido * T * 540.f);
	SetActorLocationAndRotation(Pos, Rot);
	SetActorScale3D(EscalaBaile * (1.f + 0.12f * FMath::Sin(T * 9.f + Fase)));
}

void AQuibarCriatura::ComprobarPica()
{
	AQuibarNadador* Nadador = Cast<AQuibarNadador>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Nadador)
	{
		return;
	}
	// Se compara en el plano de la pantalla (X/Z): la caja del cuerpo contra el centro del nadador.
	FVector Centro, Extension;
	GetActorBounds(false, Centro, Extension); // las piezas no tienen colisión: hay que contarlas todas
	const FVector P = Nadador->GetActorLocation();
	const float Radio = MargenPica + 45.f;
	const float Dx = FMath::Max(FMath::Abs(P.X - Centro.X) - Extension.X, 0.f);
	const float Dz = FMath::Max(FMath::Abs(P.Z - Centro.Z) - Extension.Z, 0.f);
	if (Dx * Dx + Dz * Dz <= Radio * Radio)
	{
		Nadador->Picar(Centro);
	}
}

void AQuibarCriatura::SeguirSuelo(float Dt)
{
	if (!bPiesMedidos)
	{
		// Altura de las puntas de las patas bajo el origen del actor, con las patas en reposo.
		float MinZ = TNumericLimits<float>::Max();
		for (UStaticMeshComponent* C : Componentes)
		{
			if (C && C->GetStaticMesh())
			{
				C->UpdateBounds();
				MinZ = FMath::Min(MinZ, C->Bounds.Origin.Z - C->Bounds.BoxExtent.Z);
			}
		}
		if (MinZ == TNumericLimits<float>::Max())
		{
			return;
		}
		DistanciaPies = GetActorLocation().Z - MinZ;
		bPiesMedidos = true;
	}

	const FVector Pos = GetActorLocation();
	TimerSuelo -= Dt;
	if (TimerSuelo <= 0.f || !bTieneSuelo)
	{
		TimerSuelo = 0.05f;
		TArray<FHitResult> Golpes;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(QuibarSuelo), false, this);
		const FVector Desde = Pos + FVector(0.f, 0.f, 400.f);
		const FVector Hasta = Pos - FVector(0.f, 0.f, 3000.f);
		GetWorld()->LineTraceMultiByChannel(Golpes, Desde, Hasta, ECC_WorldStatic, Params);
		for (const FHitResult& Golpe : Golpes)
		{
			if (!ActoresSuelo.IsEmpty() && !ActoresSuelo.Contains(Golpe.GetActor()))
			{
				continue;
			}
			ZObjetivoSuelo = Golpe.ImpactPoint.Z + DistanciaPies + AlturaSobreSuelo;
			bTieneSuelo = true;
			break;
		}
	}
	if (bTieneSuelo)
	{
		SetActorLocation(FVector(Pos.X, Pos.Y, FMath::FInterpTo(Pos.Z, ZObjetivoSuelo, Dt, 8.f)));
	}
}
