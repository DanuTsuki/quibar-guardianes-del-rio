#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "QuibarTipos.h"
#include "QuibarPlayerController.generated.h"

class UQuibarMenuRootWidget;
class UQuibarMisionWidget;
class UQuibarHudWidget;
class UQuibarEtiquetasWidget;
class UQuibarTransicionBase;
class IInputProcessor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInactividadExpirada);

/** Crea el menú, gestiona el modo de entrada del kiosco y detecta inactividad global. */
UCLASS()
class AI_UNREAL_TEST_API AQuibarPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AQuibarPlayerController();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quibar|Menu")
	TSubclassOf<UQuibarMenuRootWidget> MenuRootClass;

	/** Segundos sin input antes de volver a la pantalla de atracción. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Quibar|Inactividad")
	float TiempoInactividad = 30.f;

	/** Se emite al expirar. En partida, enlazar aquí el reinicio del nivel. */
	UPROPERTY(BlueprintAssignable, Category = "Quibar|Inactividad")
	FOnInactividadExpirada OnInactividadExpirada;

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Menu")
	TObjectPtr<UQuibarMenuRootWidget> MenuRoot;

	/** Pantalla de misión actual (null si no se ha mostrado). */
	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Menu")
	TObjectPtr<UQuibarMisionWidget> Mision;

	/** HUD de partida (por defecto UQuibarHudWidget, armado por código con el pack de arte). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quibar|HUD")
	TSubclassOf<UQuibarHudWidget> HudClass;

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|HUD")
	TObjectPtr<UQuibarHudWidget> Hud;

	/** Nombres sobre las criaturas del nivel 2 (se dibujan en pantalla, no en el mundo). */
	UPROPERTY(BlueprintReadOnly, Category = "Quibar|HUD")
	TObjectPtr<UQuibarEtiquetasWidget> Etiquetas;
	/** Transición (círculo + carga) entre mapas; hijo de UQuibarTransicionBase. */
	UPROPERTY(EditDefaultsOnly, Category = "Quibar|Transicion")
	TSoftClassPtr<UUserWidget> ClaseTransicion = TSoftClassPtr<UUserWidget>(FSoftObjectPath(TEXT("/Game/Selector/UI/WBP_Transicion.WBP_Transicion_C")));

	UPROPERTY(BlueprintReadOnly, Category = "Quibar|Transicion")
	TObjectPtr<UQuibarTransicionBase> Transicion;

	/** Vuelve al selector de niveles (círculo que se cierra + pestaña de carga). bFinSesion: terminó la partida o se agotó la espera,
	 *  así que el selector arranca desde la panorámica y vuelve a pedir el nombre; si no (Esc), conserva nombre y nivel. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Transicion")
	void VolverAlSelector(bool bFinSesion = false);

	/** Fin de partida en modo kiosco (perdió o terminó): resetea puntos/vidas/tiempo y vuelve a la pantalla inicial para el siguiente visitante. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Transicion", meta = (WorldContext = "ContextoMundo"))
	static void VolverAlInicioKiosco(const UObject* ContextoMundo);

	UFUNCTION(BlueprintCallable, Category = "Quibar|Menu")
	void MostrarMenu(EPantallaMenu Pantalla = EPantallaMenu::Atraccion);

	/**
	 * Muestra la pantalla de misión del nivel (1..3) con la tabla de mejores tiempos y ¡JUGAR!.
	 * bPartidaDirecta (niveles 2 y 3): pausa el juego, y al pulsar ¡JUGAR! hace la cuenta 3-2-1-¡YA! y lo reanuda.
	 * Si es falso (nivel 1), ¡JUGAR! emite MenuRoot->OnJugarSolicitado y el Blueprint arranca la partida.
	 */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Menu")
	void MostrarMision(int32 Nivel, bool bPartidaDirecta);

	/** Quita el menú y devuelve la entrada al juego. */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Menu")
	void OcultarMenu();

	/** Reinicia el contador de inactividad (lo llama el preprocesador de entrada). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|Inactividad")
	void NotificarActividad() { Inactivo = 0.f; }

	/** El preprocesador de entrada reenvía aquí las teclas mientras el menú está visible. */
	bool ProcesarTeclaMenu(const FKey& Tecla);

	UFUNCTION(BlueprintCallable, Category = "Quibar|Inactividad")
	void SetInactividadActiva(bool bActiva);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Con la misión/cuenta en pausa (tiempo del mundo en 0) Unreal ignora la caché de la cámara y usa los "ojos" del peón: se usa su cámara. */
	virtual void GetPlayerViewPoint(FVector& Location, FRotator& Rotation) const override;

	/** Por defecto emite el delegado y vuelve a Atracción si el menú está visible. */
	UFUNCTION(BlueprintNativeEvent, Category = "Quibar|Inactividad")
	void AlExpirarInactividad();
	virtual void AlExpirarInactividad_Implementation();

private:
	void AlJugarMision();
	void AlVolverMision();
	void AlTerminarCuentaMision();
	void QuitarMision();

	bool bMisionDirecta = false;
	TSharedPtr<IInputProcessor> Procesador;
	float Inactivo = 0.f;
	bool bInactividadActiva = true;
};
