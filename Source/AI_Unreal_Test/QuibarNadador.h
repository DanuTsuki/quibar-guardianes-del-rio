#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/SkinnedMeshComponent.h"
#include "QuibarNadador.generated.h"

class AQuibarLimitesCamara;
class UAnimSequence;
class USkeletalMesh;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UCameraComponent;
class USpringArmComponent;

/**
 * Personaje nadador del nivel 2: movimiento 2D de lado (estilo Crash Bandicoot en un corte lateral).
 * Se mueve adelante/atrás (+X/-X) y arriba/abajo (Z) con teclado (WASD / flechas / Espacio) o mando (stick izquierdo);
 * nunca se acerca ni se aleja de la cámara (restringido al plano Y del punto de aparición).
 * Los límites (suelo, techo del agua, extremos) son colisiones del nivel: terreno y AQuibarLimitesRio.
 * La cámara va a un lado (+Y mirando a -Y) para que avanzar sea ir hacia la derecha de la pantalla.
 * La malla es Quíbar (/Game/Quibar/Personaje): sin Animation Blueprint, se reproduce un clip por estado
 * (flotar, nadar, subir, bajar) y dos secuencias de una vez (SecuenciaRescate, Golpear).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarNadador : public ACharacter
{
	GENERATED_BODY()

public:
	AQuibarNadador();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Tamaño de Quíbar respecto al modelo original (180 cm): los peces del río miden 3-6 m, así que se agranda. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose", meta = (ClampMin = "0.5", ClampMax = "6"))
	float EscalaCuerpo = 2.3f;

	/** Tamaño de la cápsula de colisión respecto a la original (110x120 cm). Más pequeña que el cuerpo para poder pasar entre los pilotes del muelle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose", meta = (ClampMin = "0.3", ClampMax = "6"))
	float EscalaColision = 0.75f;

	/** Velocidad máxima de nado (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "50"))
	float VelocidadNado = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "100"))
	float Aceleracion = 2200.f;

	/** Cuánto se frena al soltar los controles (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "100"))
	float Frenado = 1800.f;

	/** Permite controlar con teclado/mando. Se apaga al llegar a la meta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado")
	bool bControlActivo = true;

	// --- Pose extra sobre las animaciones (los clips de Quíbar ya traen la inclinación: 0 = sin extra) ---

	/** Inclinación adicional del cuerpo en grados (con el Manny sin animación de nado se usaba 75). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float InclinacionCuerpo = 0.f;

	/** Altura (cm) del centro del cuerpo sobre el origen de la malla (los pies); centra el cuerpo en la cápsula. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float CentroCuerpo = 90.f;

	/** Giro máximo adicional al subir o bajar (grados). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float InclinacionVertical = 0.f;

	/** Velocidad de giro al cambiar de sentido (grados/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float VelocidadGiro = 540.f;

	/** Amplitud (grados) y frecuencia (Hz) de la ondulación al nadar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float Ondulacion = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float FrecuenciaOndulacion = 2.5f;

	// --- Cámara lateral ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Camara", meta = (ClampMin = "200"))
	float DistanciaCamara = 3200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Camara", meta = (ClampMin = "0"))
	float SuavizadoCamara = 5.f;

	/** Se llama al cambiar de estado de control (p. ej. al liberar al pez). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void SetControlActivo(bool bActivo);

	/**
	 * Corta la red: quita el control y reproduce Cut_Net una vez. Con bCelebrar sigue con Celebrate en bucle (sin control);
	 * sin bCelebrar, al terminar Cut_Net devuelve el control y Quíbar vuelve a nadar con normalidad.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void SecuenciaRescate(bool bCelebrar = true);

	/**
	 * Un aparejo de pesca lo agarra: sin control ni colisión, reproduce Hit una vez y queda colgando (cuerpo erguido).
	 * Lo mueve el actor AQuibarPeligroPesca; no se vuelve a nadar (la partida se reinicia).
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void Atrapar();

	UFUNCTION(BlueprintPure, Category = "Quibar|Nado")
	bool EstaAtrapado() const { return bAtrapado; }

	/** Grados que se endereza el cuerpo al quedar atrapado (la cabeza apunta hacia arriba). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Pose")
	float InclinacionAtrapado = 80.f;

	/**
	 * Una criatura lo pica (p. ej. el cangrejo): pierde una vida, reproduce Hit, sale despedido lejos de `Desde`
	 * y queda parpadeando e intocable unos segundos. Sin efecto si ya está intocable, electrocutado, atrapado o en el final.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void Picar(const FVector& Desde);

	/** Segundos de invulnerabilidad tras una picadura. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "0"))
	float DuracionInvulnerable = 1.8f;

	/** Empujón hacia atrás al ser picado: velocidad inicial (cm/s, baja hasta 0) y duración (s). Recorre ~VelocidadRetroceso x Duracion / 2 cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "0"))
	float VelocidadRetroceso = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado", meta = (ClampMin = "0.05"))
	float DuracionRetroceso = 0.3f;

	// --- DEBUG (temporal: borrar antes de entregar) ---
	/** Tecla L: te manda a la sala seca (zona intermedia). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|DEBUG")
	bool bTeclaDebugSala = true;

	/** Dónde aparece con la tecla L (centro del nadador; el punto de entrada de la sala, TargetPoint_3). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|DEBUG")
	FVector PuntoDebugSala = FVector(-3900.f, 0.f, -1500.f);

	// --- Caída de las plataformas al suelo de la sala seca ---

	/** Centro del nadador por debajo de esta Z (cm) = está en el suelo de la sala, no en una plataforma (las plataformas están a Z >= -1000, el suelo a ~-1800). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Caida")
	float AlturaSueloCaida = -1650.f;

	/**
	 * Etiqueta de las plataformas de la sala seca. Si el nivel tiene actores con ella, solo esas cuentan como apoyo: tocar el piso,
	 * un generador o cualquier otra cosa tras haber pisado una plataforma = caída (quita 1 vida y vuelve a la última plataforma).
	 * Sin actores marcados se usa la regla antigua por altura (`AlturaSueloCaida`).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Caida")
	FName TagPlataforma = TEXT("PlataformaSala");

	/** Segundos que queda tirado de cara contra el suelo antes de volver a la última plataforma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Caida", meta = (ClampMin = "0.5"))
	float DuracionCaida = 2.2f;

	/** Segundos seguidos de pie sobre algo para que cuente como "última plataforma tocada" (evita guardar el borde por el que resbala). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Caida", meta = (ClampMin = "0"))
	float TiempoApoyoMinimo = 0.3f;

	/** Cayó desde una plataforma hasta el suelo: pierde una vida, queda tirado y vuelve a la última plataforma que pisó. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tierra")
	void IniciarCaida();

	UFUNCTION(BlueprintPure, Category = "Quibar|Tierra")
	bool EstaCaido() const { return bCaido; }

	/** Reproduce Hit una vez (choque con un obstáculo) y vuelve a nadar. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void Golpear();

	// --- Zona seca (camina y salta en 2D, sin agua) ---

	/** Cambia entre nadar (sin gravedad) y caminar/saltar (con gravedad). Lo llama TeletransportarA. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tierra")
	void SetModoTierra(bool bTierra);

	UFUNCTION(BlueprintPure, Category = "Quibar|Tierra")
	bool EstaEnTierra() const { return bModoTierra; }

	/** Lo coloca en Destino (sin barrido), reinicia su plano 2D y la cámara, y fija el punto de reaparición. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tierra")
	void TeletransportarA(const FVector& Destino, bool bTierra);

	/** True un instante tras teletransportarse: evita que el tubo de salida lo devuelva enseguida. */
	UFUNCTION(BlueprintPure, Category = "Quibar|Tierra")
	bool PortalEnEnfriamiento() const { return EnfriamientoPortal > 0.f; }

	/**
	 * Lo lleva solo, nadando, hasta Destino en Duracion segundos (el jugador no controla). Lo usan los tubos de entrada
	 * automática. Termina solo; el llamador devuelve el control cuando acabe la transición.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void GuiarHacia(const FVector& Destino, float Duracion);

	/** 1 si mira a +X (derecha de la pantalla), -1 si mira a -X. */
	UFUNCTION(BlueprintPure, Category = "Quibar|Nado")
	int32 DireccionMirada() const { return YawObjetivo < 90.f ? 1 : -1; }

	/** Final del nivel: quita el control y celebra en bucle (Celebrate). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void Celebrar();

	/** Tras cortar la red: vuelve a poder nadar (SecuenciaRescate lo deja celebrando y sin control). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Nado")
	void ReanudarTrasRescate();

	/** Fija dónde reaparece si cae al vacío. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tierra")
	void FijarPuntoReaparicion(const FVector& Punto) { PuntoReaparicion = Punto; }

	/** Descarga eléctrica: se queda quieto con la animación de electrocución y luego reaparece en `Destino` (que pasa a ser su punto de reaparición). */
	void Electrocutar(const FVector& Destino);

	/** Reaparece en el último punto fijado (al caerse al vacío). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tierra")
	void Reaparecer();

	/** Escala del cuerpo en tierra (1 = 180 cm, tamaño normal de personaje). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "0.3", ClampMax = "4"))
	float EscalaCuerpoTierra = 1.f;

	/** Semialtura de la cápsula a pie (cm, a escala 1). El cuerpo mide 180; 80 deja 20 cm menos de cabeza para pasar bajo el tubo de la sala (170 cm de luz). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "40", ClampMax = "90"))
	float AlturaMediaCapsulaTierra = 80.f;

	/** Si el centro cae por debajo de esta Z estando a la derecha de `SueloMortalDesdeX`, reaparece (el piso de la sala está dividido por pedestales y no tiene salida). Desactivado = muy bajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra")
	float SueloMortalZ = -1810.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra")
	float SueloMortalDesdeX = -3150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "100"))
	float VelocidadCorrer = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "100"))
	float VelocidadSalto = 700.f; // antes 950 (saltaba ~210 cm); con gravedad 2.2 ahora ~115 cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "0.1"))
	float GravedadTierra = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "200"))
	float DistanciaCamaraTierra = 1300.f;

	/** Cuánto por debajo del punto de reaparición se considera caída al vacío (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra", meta = (ClampMin = "200"))
	float CaidaVacio = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Animaciones")
	TObjectPtr<UAnimSequence> AnimIdleTierra;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Animaciones")
	TObjectPtr<UAnimSequence> AnimCorrer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Animaciones")
	TObjectPtr<UAnimSequence> AnimSaltoInicio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Animaciones")
	TObjectPtr<UAnimSequence> AnimSaltoAire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Animaciones")
	TObjectPtr<UAnimSequence> AnimSaltoAterrizaje;

	// --- Quíbar con la pecera de la Pocha en la cabeza (solo en la sala a pie: la Pocha no puede seguirlo fuera del agua) ---

	/** Malla que reemplaza a Quíbar mientras camina por tierra (SKM_QuibarPecera). Al volver al agua se restituye la normal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<USkeletalMesh> MallaPecera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	bool bUsarPeceraEnTierra = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraIdle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraCorrer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraSaltoInicio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraSaltoAire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraSaltoAterrizaje;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraCelebrar;

	/** Electrocución con la pecera (Bowl_Electrocuted, 1,17 s). Bowl_Electrocuted_Loop (0,8 s, en bucle) queda disponible sin usar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tierra|Pecera")
	TObjectPtr<UAnimSequence> AnimPeceraElectrocutado;

	// --- Clips (se asignan por ruta en el constructor; editables en el Blueprint/instancia) ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimIdle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimAdelante;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimSubir;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimBajar;

	/** Sin usar por ahora: el giro lo hace la rotación suave de la malla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimGirar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimCortar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimCelebrar;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Nado|Animaciones")
	TObjectPtr<UAnimSequence> AnimGolpe;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> Brazo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camara;

private:
	FVector2D LeerEntrada() const;
	bool LeerSalto() const;
	void AplicarModo();
	void AplicarPose(float Dt, const FVector2D& Entrada, bool bInstantaneo);
	void ActualizarAnimacion(float Dt, const FVector2D& Entrada);
	void Reproducir(UAnimSequence* Clip, bool bBucle);
	void ReproducirUnaVez(UAnimSequence* Clip);
	/** Con la pecera puesta los clips normales (otro esqueleto) se cambian por su equivalente de la pecera. */
	UAnimSequence* ClipParaMalla(UAnimSequence* Clip) const;
	void PonerMalla(bool bPecera);

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMesh> MallaNormal;

	bool bPeceraPuesta = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ClipActual;

	float TiempoClip = 0.f;
	bool bUnaVez = false;
	bool bAterrizando = false; // el clip de una vez es el aterrizaje (se puede cortar al moverse)
	bool bCelebrarAlTerminar = false;
	bool bReanudarAlTerminar = false; // SecuenciaRescate(false): al acabar Cut_Net se devuelve el control
	bool bFinal = false;
	bool bAtrapado = false;
	float ExtraAtrapado = 0.f; // inclinación suavizada

	float YawActual = 0.f;     // 0 = mira a +X, 180 = mira a -X
	float YawObjetivo = 0.f;
	float PitchVertical = 0.f; // inclinación suavizada por el movimiento vertical
	float Reloj = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<AQuibarLimitesCamara> LimitesCamara;

	bool bGuiado = false;
	FVector GuiaOrigen = FVector::ZeroVector;
	FVector GuiaDestino = FVector::ZeroVector;
	float GuiaT = 0.f;
	float GuiaDuracion = 1.f;

	bool bModoTierra = false;
	bool bCambiandoModo = false; // guardia contra reentrada de SetModoTierra
	bool bElectrocutado = false;

	// Caída al suelo (ver IniciarCaida)
	void TerminarCaida();
	void GuardarApoyo();
	/** True si lo que pisa es una plataforma de la sala (actor con la etiqueta `TagPlataforma`). */
	bool PisaPlataforma() const;
	/** El nivel marca sus plataformas con `TagPlataforma`: entonces solo ellas cuentan como apoyo (el piso, los generadores y lo demás = caída). */
	bool bHayPlataformasMarcadas = false;
	bool bCaido = false;
	float TCaido = 0.f;
	float TumbadoCaida = 0.f;	// 0 = de pie, 1 = tirado de cara al suelo
	float TiempoApoyo = 0.f;
	bool bTieneApoyo = false;
	FVector UltimoApoyo = FVector::ZeroVector;
	FVector ApoyoLocal = FVector::ZeroVector;
	TWeakObjectPtr<UPrimitiveComponent> BaseApoyo;
	float TiempoElectro = 0.f;
	EVisibilityBasedAnimTickOption OpcionTickPoseAnterior = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Efecto rayos X de la electrocución: palitos y nudos blancos que siguen los huesos y parpadean con el cuerpo, más rayos alrededor.
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MallaCuboX;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MallaEsferaX;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> MallaCilindroX;
	/** Rayos (energía), huesos (sin prueba de profundidad: se ven a través del cuerpo) y cuerpo (silueta oscura / destello). */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatRayosX;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatHuesosX;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MatCuerpoX;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MIDSiluetaX;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MIDDestelloX;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MIDOjosX;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> MatOriginalesX;
	/** Cráneo (0), cuencas (1,2), costillas (3..5) y pelvis (6). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ExtrasX;
	void PonerMaterialCuerpo(UMaterialInterface* Mat); // nullptr = restituye los originales
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PalitosX;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> NudosX;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RayosX;
	TArray<FName> HuesosX;
	TArray<int32> PadreHuesoX;
	void CrearRayosX();
	void ActualizarRayosX(float DeltaTime);
	void OcultarRayosX();
	FVector DestinoElectrocucion = FVector::ZeroVector;
	FTimerHandle TemporizadorElectrocucion;
	void TerminarElectrocucion();
	float MallaZNado = 0.f;      // Z relativa de la malla en el nado (se restituye al salir de tierra)
	bool bEnAireAntes = false;
	FVector PuntoReaparicion = FVector::ZeroVector;
	float EnfriamientoPortal = 0.f;
	float Invulnerable = 0.f;
	float Retroceso = 0.f;
	float LadoRetroceso = 1.f;
	float LargoBrazoObjetivo = 0.f; // el brazo se acerca/aleja suavemente al cambiar de modo
	int32 CuadrosSinSuavizado = 0; // tras teletransportarse la cámara no debe barrer el trayecto
};
