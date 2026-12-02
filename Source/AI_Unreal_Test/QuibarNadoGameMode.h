#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "QuibarNadoGameMode.generated.h"

class UUserWidget;

/**
 * Modo de juego del nivel 2 (nado 2D): usa AQuibarNadador y el AQuibarPlayerController (que crea el HUD del nivel 1).
 * Se asigna en la configuración del mundo de lvl2.
 *
 * Lleva la partida sobre el mismo estado global que el nivel 1 (BP_QuibarGameInstance: Vidas, VidasMax, TiempoRestante,
 * Elementos, Basura, Meta, Agotado), así el HUD no distingue de nivel. Cuenta el tiempo hacia atrás, quita vidas
 * (QuitarVida: la descarga eléctrica) y, al acabarse el tiempo o las vidas, detiene al nadador y reinicia el nivel.
 * La caña (AQuibarPeligroPesca) no pasa por aquí: sigue perdiendo de golpe con su propio panel.
 */
UCLASS()
class AI_UNREAL_TEST_API AQuibarNadoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AQuibarNadoGameMode();

	virtual void Tick(float DeltaTime) override;

	/** Segundos para completar el nivel (reloj del HUD). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida", meta = (ClampMin = "10"))
	float TiempoLimite = 210.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida", meta = (ClampMin = "1", ClampMax = "3"))
	int32 Vidas = 3;

	/** Segundos entre que se acaba la partida y sale el panel de reintentar (deja ver la animación de la descarga). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida", meta = (ClampMin = "0.1"))
	float RetardoPanel = 2.f;

	/** Panel de fin de partida (el mismo del nivel 1, con "reintentar"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida")
	TSubclassOf<UUserWidget> ClasePanelPerdido;

	/** Panel cuando se acaba el TIEMPO con vidas ("¡Quíbar se cansó!"). Por defecto `UQuibarCansadoWidget`. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida")
	TSubclassOf<UUserWidget> ClasePanelCansado;

	/** Pantalla de cierre (el pez ya está libre en el río). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida")
	TSubclassOf<UUserWidget> ClasePanelFinal;

	/** Tiempo de referencia (s) del bono de rapidez: el límite de la dificultad Normal (TiempoLimite base). Igual para todas las dificultades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Puntos")
	float TiempoReferencia = 210.f;

	/** Puntos por cada tarro recogido y por cada segundo ganado sobre el tiempo de referencia. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Puntos")
	int32 PuntosPorVaso = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Puntos")
	int32 PuntosPorSegundoSobrante = 1;

	/** Muestra una flecha sobre Quíbar que apunta al pez atrapado (AQuibarFlechaGuia). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida")
	bool bFlechaGuia = true;

	/** El punto final del nivel es el primer actor con esta etiqueta (AQuibarZonaLiberacion la lleva). La barra del HUD mide hasta él. Sin actor no hay final. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|Partida")
	FName EtiquetaMeta = TEXT("MetaNivel");

	/** Actor del final del nivel (null si el nivel no lo tiene). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Partida")
	AActor* ObtenerMeta();

	/** El pez quedó libre: detiene el reloj y las vidas, la barra marca 100 %. Lo llama AQuibarZonaLiberacion. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Partida")
	void TerminarNivel();

	/** DEBUG: teletransporta al nadador a la tercera zona (tecla P). Quitar antes de entregar. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Partida|Debug")
	void IrATerceraZona();

	/** Muestra la pantalla de cierre del nivel. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Partida")
	void MostrarPanelFinal();

	UFUNCTION(BlueprintPure, Category = "Quibar|Partida")
	bool EstaTerminado() const { return bTerminado; }

	/** Pierde una vida; con la última se acaba la partida. No hace nada si ya se acabó o se llegó a la meta. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Partida")
	void QuitarVida();

	UFUNCTION(BlueprintPure, Category = "Quibar|Partida")
	bool EstaAgotado() const { return bAgotado; }

protected:
	virtual void BeginPlay() override;

private:
	void Agotarse(bool bPorTiempo = false);
	void MostrarPanel();

	bool bAgotado = false;
	bool bAgotadoPorTiempo = false;
	bool bTerminado = false;
	float Restante = 0.f;
	bool bBuscoMeta = false;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Meta;
	FTimerHandle TemporizadorPanel;
};
