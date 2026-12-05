#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "QuibarPersonajeLibre.generated.h"

class UCameraComponent;
class UPointLightComponent;
class USpringArmComponent;
class UQuibarAnimadorTierra;

/**
 * Quíbar con movimiento libre sobre el terreno (nivel 3): mismo modelo, animaciones y valores de movimiento que
 * `BP_QuibarRunner` del nivel 1 (salto 700 con gravedad 1,6 = ~1,5 m de altura), pero sin seguir una ruta de splines.
 * Cámara fija como en el nivel 1 (pitch -30°, brazo 550 cm) mirando hacia -Y. Controles en ejes del mundo:
 * W/↑ = avanzar (-Y), S/↓ = retroceder, A/← y D/→ = izquierda/derecha (+X), Espacio o A (mando) = saltar; stick izquierdo.
 * Las teclas se leen por polling (como `AQuibarNadador`), no hacen falta mapeos de Enhanced Input.
 * Si cae por debajo de `CaidaMortalZ` reaparece en el último punto de partida (`PlayerStart`).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPersonajeLibre : public ACharacter
{
	GENERATED_BODY()

public:
	AQuibarPersonajeLibre();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Landed(const FHitResult& Hit) override;

	/** DEBUG (tecla C): distancia (cm) antes de la zona del final a la que aparece. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Debug")
	float DistanciaDebugC = 1200.f;

	/** Bloquea (true) o devuelve el control al jugador; bloqueado se detiene en el acto (la cámara sigue). Lo usa el final del nivel 3. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Control")
	void BloquearControl(bool bBloquear);

	/**
	 * Caída al vacío (como en el nivel 1): Quíbar cae unos instantes (animación de caída, control bloqueado, cámara quieta),
	 * pierde `VidasPorCaida` vidas y reaparece en `Destino` (mundo) si `bUsarDestino`, o si no en un punto firme reciente del
	 * recorrido (retrocede más si cae otra vez en `VentanaReincidencia` s). Sin vidas no se desbloquea: se encarga el fin de partida.
	 * Lo llaman `AQuibarZonaCaida` y la propia caída libre (muy por debajo del último suelo).
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Caida")
	void Caer(bool bUsarDestino, FVector Destino, float Guinada);

	/** Segundos que se ve caer antes de reaparecer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0.2"))
	float TiempoCaida = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0", ClampMax = "3"))
	int32 VidasPorCaida = 1;

	/** Cuántos cm bajo el último suelo pisado, en el aire, cuenta como caída libre (fuera de las zonas de caída). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "300"))
	float UmbralCaidaLibre = 1800.f;

	/** Si pisa suelo más de estos cm por debajo del último suelo que pisó (fondo de un foso, etc.) cuenta como caída. Un salto sube ~156 cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "200"))
	float UmbralAterrizajeCaida = 350.f;

	/** Puntos del historial (cada 200 cm) que se retrocede en la 1.ª caída libre y por cada caída repetida. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0"))
	int32 RetrocesoBase = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "1"))
	int32 RetrocesoPorReincidencia = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "1"))
	float VentanaReincidencia = 25.f;

	UFUNCTION(BlueprintPure, Category = "Quibar|Caida")
	bool EstaCayendo() const { return bCayendo; }

	/**
	 * Choque con un obstáculo, como `BP_QuibarRunner.Tropezar` del nivel 1: se detiene en el sitio, pierde 1 vida, parpadea y
	 * recupera el control tras `TiempoTropiezo`. Se ignora si ya tropieza, está cayendo o el control está bloqueado.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Tropiezo")
	void Tropezar();

	/** El mismo nombre que en el Blueprint del nivel 1: `UQuibarAnimadorTierra` lo lee para poner la animación de tropiezo. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quibar|Tropiezo")
	bool Tropezando = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tropiezo", meta = (ClampMin = "0.2"))
	float TiempoTropiezo = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Tropiezo", meta = (ClampMin = "0"))
	float TiempoParpadeo = 1.6f;

	/** Segundos tras dejar el suelo en los que todavía se puede saltar (tiempo de gracia en los bordes). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Salto", meta = (ClampMin = "0"))
	float TiempoCoyote = 0.15f;

	/** Segundos antes de aterrizar en los que una pulsación de salto se recuerda y salta al tocar el suelo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Salto", meta = (ClampMin = "0"))
	float TiempoBufferSalto = 0.12f;

	/** Gravedad mientras sube en el salto (define la altura: 1,6 = ~156 cm con salto 700). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Salto", meta = (ClampMin = "0.1"))
	float GravedadSubida = 1.6f;

	/** Gravedad mientras cae. Mayor que la de subida: el salto no se alarga tanto al saltar cuesta abajo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Salto", meta = (ClampMin = "0.1"))
	float GravedadCaida = 2.8f;

	/** Al soltar el salto mientras sube, la velocidad vertical se multiplica por esto (1 = sin salto variable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Salto", meta = (ClampMin = "0", ClampMax = "1"))
	float CorteSaltoAlSoltar = 0.55f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> Brazo;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camara;

	/** Luz de relleno solo para Quíbar (canal de luz 1, candelas): sol y luna salen por delante del camino y lo dejaban a contraluz. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> LuzRelleno;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Luz", meta = (ClampMin = "0"))
	float IntensidadRelleno = 60.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UQuibarAnimadorTierra> Animador;

	/** Pitch de la cámara (grados, negativo = mira hacia abajo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	float PitchCamara = -30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "100"))
	float DistanciaCamara = 550.f;

	/** La cámara sigue la línea central del corredor (`AQuibarParedesCorredor`): mira siempre hacia el avance, gira en las curvas
	 *  y se coloca en el medio del camino. Los controles son relativos a esa cámara (arriba = avanzar por el camino). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	bool bCamaraSigueRuta = true;

	/** 0 = el pivote sigue al personaje; 1 = el pivote está siempre sobre el centro del camino. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0", ClampMax = "1"))
	float CentradoCamara = 0.85f;

	/** Cuánto (cm) se adelanta el pivote de la cámara sobre el camino para ver lo que viene. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0"))
	float AdelantoCamara = 150.f;

	/** Rapidez con la que la cámara gira para alinearse con el camino (mayor = más rápido). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "0.1"))
	float SuavizadoGiroCamara = 3.5f;

	/** Z por debajo de la cual se considera caída mortal y se reaparece. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Personaje")
	float CaidaMortalZ = -2500.f;

	/**
	 * Cámara "hacia atrás" (persecución del tronco, estilo Crash Bandicoot): la cámara pasa por delante del personaje y mira hacia
	 * donde viene el peligro. Los controles siguen siendo del camino (arriba = avanzar = acercarse a la cámara; izquierda/derecha
	 * se invierten para que coincidan con la pantalla). El giro de 180° es suave (lo hace `ActualizarCamara`).
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Camara")
	void PonerCamaraAtras(bool bAtras);

	UFUNCTION(BlueprintPure, Category = "Quibar|Camara")
	bool EstaCamaraAtras() const { return bCamaraAtras; }

	/**
	 * Distancia del brazo, pitch y cuánto (cm) se retrasa el pivote respecto al personaje con la cámara hacia atrás.
	 * Valores de 02-12-2026 (2.ª pasada): estilo "Indiana Jones" — cámara baja por delante, el tronco se ve grande detrás de Quíbar
	 * y el pivote 200 cm por delante del personaje (desfase negativo) deja ver ~9 m del camino que viene (antes ~6,5 m; la 1.ª
	 * pasada, 1700/−38/−350, mostraba ~12 m pero parecía vista de satélite).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara", meta = (ClampMin = "100"))
	float DistanciaCamaraAtras = 1150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	float PitchCamaraAtras = -21.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Camara")
	float DesfaseCamaraAtras = -200.f;	// negativo = el pivote va por delante del personaje (hacia la cámara): Quíbar queda alto en pantalla y se ve más camino

	/** Lanza al personaje en un salto parabólico que cae justo en `Destino` (mundo) tras `Tiempo` s. Para escenas automáticas. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Control")
	void SaltarHacia(FVector Destino, float Tiempo);

	UFUNCTION(BlueprintPure, Category = "Quibar|Control")
	bool EstaControlBloqueado() const { return bControlBloqueado; }

	/**
	 * Aplastado por el tronco: como `Caer` (pierde vidas y reaparece en `Destino`), pero Quíbar queda achatado en el sitio
	 * (animación congelada) durante `TiempoAplastado` s mientras el tronco le pasa por encima, y al reaparecer recupera su forma
	 * con un rebote elástico.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Caida")
	void Aplastar(FVector Destino, float Guinada);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida", meta = (ClampMin = "0.3"))
	float TiempoAplastado = 1.7f;

	/** Escala relativa de la malla aplastada (X, Y se ensanchan; Z se achata). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Caida")
	FVector EscalaAplastado = FVector(1.45f, 1.45f, 0.18f);

private:
	// Aplastado por el tronco
	void AnimarAplastado(float DeltaTime);
	FVector EscalaMallaBase = FVector::OneVector;
	bool bAplastado = false;
	float RelojAplastado = 0.f;
	float RelojRecuperar = 10.f;	// > duración = sin animación de recuperación en curso

	FVector PuntoReaparicion = FVector::ZeroVector;
	FRotator RotacionReaparicion = FRotator::ZeroRotator;
	bool bSaltoPulsado = false;
	bool bControlBloqueado = false;
	// Cámara por la ruta
	TArray<FVector> LineaCentral;	// punto medio entre bordes izquierdo y derecho del corredor, en orden de avance
	TArray<FVector> TangentesLinea;	// tangente (XY normalizada) en cada vértice de la línea central
	float YawCamara = -90.f;
	float YawControl = -90.f;	// yaw del camino (sin el giro de 180° de la cámara hacia atrás): base de los controles
	float LargoBrazo = 550.f;
	float PitchActual = -30.f;
	bool bCamaraAtras = false;
	FVector PivoteCamara = FVector::ZeroVector;
	bool bCamaraInicializada = false;
	void ConstruirLineaCentral();
	/** Punto de la línea central más cercano a P (XY) y su tangente interpolada. false si no hay línea. */
	bool ConsultarRuta(const FVector& P, FVector& OutCentro, FVector& OutTangente) const;
	void ActualizarCamara(float DeltaTime);

	// Caída al vacío
	bool HaySuelo(const FVector& P, float Alcance) const;
	bool EsPuntoFirme(const FVector& P) const;
	void RegistrarSuelo();
	void TerminarCaida();
	void TerminarTropiezo();
	void Parpadear();
	void TerminarParpadeo();
	FTimerHandle TimerTropiezo;
	FTimerHandle TimerParpadeo;
	FTimerHandle TimerFinParpadeo;
	bool bCayendo = false;
	bool bUsarDestinoPend = false;
	FVector DestinoPend = FVector::ZeroVector;
	float GuinadaPend = -90.f;
	FTimerHandle TimerCaida;
	TArray<FVector> Historial;
	float UltimoSueloZ = 0.f;
	bool bTengoSuelo = false;
	float UltimaCaida = -1000.f;
	int32 Reincidencias = 0;

	float RelojAire = 0.f;			// segundos desde que dejó el suelo
	float RelojBuffer = 10.f;		// segundos desde la última pulsación de salto
};

/**
 * GameMode del nivel 3: usa `AQuibarPersonajeLibre` y lleva el reloj (contra reloj, como los niveles 1 y 2) sobre el estado
 * del Game Instance (TiempoLimite/TiempoRestante/Agotado). Al llegar a 0 bloquea al personaje y el animador
 * (`UQuibarAnimadorTierra`) lo deja cansado y muestra el panel "¡Quíbar se cansó!". El reloj se detiene con el menú del kiosco
 * abierto y al llegar al final (GI.Meta).
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarNivel3GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQuibarNivel3GameMode();

	virtual void Tick(float DeltaSeconds) override;

	/** Segundos para completar el nivel en dificultad normal (se multiplica por el factor de la dificultad elegida). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida", meta = (ClampMin = "10"))
	float TiempoLimite = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida", meta = (ClampMin = "1", ClampMax = "3"))
	int32 Vidas = 3;

protected:
	virtual void BeginPlay() override;

private:
	float Restante = 0.f;
	bool bAgotado = false;
};
