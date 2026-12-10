#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "QuibarAudioTipos.h"
#include "QuibarSelectorController.generated.h"

class ACameraActor;

/** Fase del selector 3D. */
UENUM(BlueprintType)
enum class EFaseSelector : uint8
{
	Panoramica UMETA(DisplayName = "Panorámica"),
	Niveles UMETA(DisplayName = "Elegir nivel"),
	Dificultad UMETA(DisplayName = "Elegir dificultad"),
	Cargando UMETA(DisplayName = "Cargando"),
	Nombre UMETA(DisplayName = "Pedir nombre")
};

/**
 * Controlador del selector de niveles 3D (mapa /Game/Selector/lvl_selector). No hay personaje: una cámara vuela
 * entre los puntos del diorama. Teclado (flechas/A-D, Enter/Espacio, Esc) o mando (cruceta/stick, A, B).
 *
 * Flujo: panorámica (intro) -> elegir nivel (cámara sobre el pad 1/2/3) -> Enter -> la cámara vuela a la consola de
 * dificultad y se elige Fácil/Normal/Difícil sobre los tótems -> Enter abre el nivel con "?Dificultad=N".
 * Esc/B retrocede. La dificultad elegida queda en DificultadElegida (0 fácil, 1 normal, 2 difícil).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarSelectorController : public APlayerController
{
	GENERATED_BODY()

public:
	AQuibarSelectorController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Dificultad elegida (0 fácil, 1 normal, 2 difícil); persiste al abrir el nivel. */
	static int32 DificultadElegida;

	/** True desde que un nivel se abrió desde el selector (el menú previo salta la atracción y la dificultad). */
	static bool bVieneDelSelector;

	/** Nombre del visitante de esta sesión (se pide al inicio de cada sesión y va a la tabla de puntajes). Vacío = aún no se pidió. */
	static FString NombreJugador;

	/** Al volver de un nivel, el selector arranca directamente sobre ese nivel (sin panorámica). */
	static bool bVolviendo;
	static int32 UltimoNivel;

	/** Multiplicador del tiempo límite según la dificultad elegida: fácil +30 %, normal 1, difícil −25 %. */
	static float FactorTiempo()
	{
		static const float Factores[3] = { 1.3f, 1.f, 0.75f };
		return Factores[FMath::Clamp(DificultadElegida, 0, 2)];
	}

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Selector")
	EFaseSelector Fase = EFaseSelector::Panoramica;

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Selector")
	int32 IndiceNivel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Selector")
	int32 IndiceDificultad = 1;

	/** Nombres de mapa de cada nivel (vacío = próximamente). */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	TArray<FName> MapasNiveles = { FName("lvl1"), FName("lvl2"), FName("lvl3") };

	/** Segundos de panorámica antes de volar al primer nivel. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector", meta = (ClampMin = "0"))
	float SegundosPanoramica = 3.f;

	/** Cámara de la panorámica. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	FVector UbicacionPanoramica = FVector(0.0, 10500.0, 8200.0);

	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	FRotator RotacionPanoramica = FRotator(-36.0, -90.0, 0.0);

	/** Distancia de la cámara al objetivo en los pads y en la consola (X lateral, Y hacia el jugador, Z altura). */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	FVector DistanciaPads = FVector(0.0, 2400.0, 260.0);

	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	FVector DistanciaConsola = FVector(0.0, 1700.0, 200.0);

	/** Altura mínima (cm) de la cámara sobre el terreno. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector", meta = (ClampMin = "0"))
	float HolguraCamara = 450.f;

	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector", meta = (ClampMin = "0.1"))
	float VelocidadCamara = 2.2f;

	/** Giro (yaw) de la malla de Quibar para que mire a la cámara (+Y). */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	float YawQuibar = 0.f;

	/** Intensidad (candelas) de la luz de relleno que acompaña a Quibar. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	float IntensidadLuzQuibar = 60.f;

	/** Campo de visión de la cámara del selector. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	float CampoVision = 60.f;

	/** Widget Blueprint del HUD (hijo de UQuibarSelectorHudBase). */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	TSoftClassPtr<class UUserWidget> ClaseHud = TSoftClassPtr<class UUserWidget>(FSoftObjectPath(TEXT("/Game/Selector/UI/WBP_SelectorHUD.WBP_SelectorHUD_C")));

	/** Transición (círculo + carga) entre mapas; hijo de UQuibarTransicionBase. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Selector")
	TSoftClassPtr<class UUserWidget> ClaseTransicion = TSoftClassPtr<class UUserWidget>(FSoftObjectPath(TEXT("/Game/Selector/UI/WBP_Transicion.WBP_Transicion_C")));

	bool NivelDisponible(int32 Indice) const;

	/** Los llama la pantalla de nombre (UQuibarNombreWidget). */
	void NombreConfirmado(const FString& Nombre);
	void NombreCancelado();

	/** Pantalla AJUSTES DE SONIDO (TAB / Y / triángulo al elegir nivel o dificultad, o consola Quibar.Ajustes). Mientras está abierta, el selector no lee entrada. */
	void AbrirAjustes();

private:
	UPROPERTY()
	TObjectPtr<ACameraActor> Camara;

	struct FObjetoFlota
	{
		TWeakObjectPtr<AActor> Actor;
		FVector Base = FVector::ZeroVector;
		FVector Centro = FVector::ZeroVector;
		FVector Min = FVector::ZeroVector;
		FVector Max = FVector::ZeroVector;
		/** Piezas que flotan junto con el principal (estrellas del portal/podio, fuego), con su posición base. */
		TArray<TWeakObjectPtr<AActor>> Extras;
		TArray<FVector> ExtrasBase;
	};
	FObjetoFlota Pads[3], Emblemas[3], Totems[3];
	FVector CentroConsola = FVector(-2600.0, 2800.0, 500.0);
	FObjetoFlota Consola, Portico;
	/** Malla del valle: la cámara nunca baja de su superficie + HolguraCamara (el terreno sube hacia el frente). */
	TWeakObjectPtr<AActor> Terreno;
	TWeakObjectPtr<AActor> Quibar;
	FVector QuibarObjetivo = FVector::ZeroVector;
	bool bQuibarInicializado = false;
	bool bQuibarCorre = false;
	bool bQuibarEnDificultad = false;
	float PopQuibar = 1.f;
	FVector EscalaQuibar = FVector(1.7);
	TObjectPtr<class UQuibarTransicionBase> Transicion;
	TWeakObjectPtr<class APointLight> LuzQuibar;
	FTimerHandle TimerCelebrar;

	float Tiempo = 0.f;
	float StickPrevio = 0.f;
	FTimerHandle TimerAbrir;

	void BuscarObjetos();
	/** Busca la malla por nombre exacto del asset (si no hay, por coincidencia parcial). */
	FObjetoFlota Localizar(const FString& ParteNombre) const;
	/** Añade a O las piezas indicadas (nombres exactos de asset) para que floten con él. */
	void AgregarExtras(FObjetoFlota& O, std::initializer_list<const TCHAR*> Nombres) const;
	/** Altura del terreno (solo la malla del valle, sin árboles) bajo (X, Y); si no hay, devuelve ZPorDefecto. */
	double AlturaTerreno(double X, double Y, double ZPorDefecto) const;
	/** Altura del suelo bajo (X, Y) con un trazo vertical; si no hay, devuelve ZPorDefecto. */
	double SueloEn(double X, double Y, double ZPorDefecto) const;
	void ObjetivoCamara(FVector& OutLoc, FRotator& OutRot) const;
	void Mover(int32 Delta);
	/** Sonido de interfaz del selector (mover, confirmar, volver, no disponible). */
	void SonarUI(EQuibarSonido Sonido) const;
	void Aceptar();
	void Volver();
	void AbrirNivel();
	/** Sale de la panorámica: pide el nombre si la sesión aún no lo tiene; si no, va a elegir nivel. */
	void AvanzarDePanoramica();
	void CerrarPantallaNombre();

	UPROPERTY()
	TObjectPtr<class UQuibarNombreWidget> PantallaNombre;

	void CerrarAjustes();
	UPROPERTY()
	TObjectPtr<class UQuibarAjustesSonidoWidget> PantallaAjustes;
	void Flotar(FObjetoFlota& O, bool bSeleccionado, float Tiempo) const;
	void ActualizarQuibar(float DeltaTime);
	void AnimarQuibar(const TCHAR* Ruta, bool bBucle);
};
