#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuibarHudWidget.generated.h"

class UCanvasPanel;
class UHorizontalBox;
class UQuibarUiPack;
class UTexture2D;
class UImage;
class UProgressBar;
class UTextBlock;
class UWidget;

/**
 * HUD de partida armado por código con el pack de arte: corazones, reloj, contadores de piñas y latas
 * y barra de progreso hacia el tarro. Lee todo del Game Instance (Blueprint) y del corredor cada fotograma.
 * Oculta el WBP_HUD antiguo mientras esté activo.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Colapsa el WBP_HUD de la plantilla original. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD")
	bool bOcultarHudAntiguo = true;

	/** Tamaño del HUD respecto al diseño original (1 = grande). Cada pieza se encoge desde su esquina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD", meta = (ClampMin = "0.3", ClampMax = "1.5"))
	float EscalaHud = 0.6f;

	/** Segundos finales en que el reloj se pone rojo y late. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD")
	float SegundosAlerta = 10.f;

	/** Lo esconde del todo (p. ej. durante el resumen de fin de nivel). */
	UFUNCTION(BlueprintCallable, Category = "Quibar|HUD")
	void SetOculto(bool bNuevo) { bForzarOculto = bNuevo; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

protected:
	/** Ganchos para HUDs hijos (p. ej. el del nivel 3): qué contadores lleva, qué ícono hay al final de la barra y cómo se calcula el avance. */
	virtual void CrearContadores(UHorizontalBox* Fila, const UQuibarUiPack* P);
	virtual UTexture2D* IconoMeta(const UQuibarUiPack* P) const;
	/** Devuelve true si el hijo calcula el avance (0..1) por su cuenta. */
	virtual bool ProgresoPropio(float& Salida) { return false; }
	void AgregarContador(UHorizontalBox* Fila, UTexture2D* Icono, float W, float H, TObjectPtr<UTextBlock>& Texto, TObjectPtr<UWidget>& Caja);

	UPROPERTY() TObjectPtr<UWidget> CajaPinas;
	UPROPERTY() TObjectPtr<UTextBlock> TxtPinas;

	bool bModoRio = false;	// true en el nivel 2 (AQuibarNadoGameMode): HUD con tarros en vez de piñas y latas

	/** Segundos que tarda un objeto recogido en volar hasta su contador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD", meta = (ClampMin = "0.1"))
	float DuracionVuelo = 0.75f;

	/** Tamaño (px de diseño) del ícono al aparecer donde se recogió; se encoge hasta el tamaño del contador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quibar|HUD", meta = (ClampMin = "10"))
	float TamanoInicioVuelo = 150.f;

private:
	void Construir();
	void OcultarAntiguo();
	void Rebotar(UWidget* Widget, float Fuerza);

	UPROPERTY() TArray<TObjectPtr<UImage>> Corazones;
	UPROPERTY() TArray<TObjectPtr<UWidget>> CajasCorazon;
	UPROPERTY() TObjectPtr<UWidget> CajaReloj;
	UPROPERTY() TObjectPtr<UWidget> PlacaVidasW;
	UPROPERTY() TObjectPtr<UWidget> PlacaCuentasW;
	UPROPERTY() TObjectPtr<UWidget> BarraW;
	UPROPERTY() TObjectPtr<UTextBlock> TxtTiempo;
	UPROPERTY() TObjectPtr<UWidget> CajaLatas;
	UPROPERTY() TObjectPtr<UTextBlock> TxtLatas;
	UPROPERTY() TObjectPtr<UProgressBar> Barra;

	// Objetos recogidos volando al contador: el número sube cuando cada uno llega.
	struct FVueloHud
	{
		TWeakObjectPtr<UImage> Img;
		FVector2D Desde = FVector2D::ZeroVector;
		float T = 0.f;			// < 0 = aún esperando su turno (salen escalonados)
		int32 Valor = 1;
		bool bPinas = true;		// true = contador de piñas/ramitas (Elementos); false = latas/tarros (Basura)
	};
	TArray<FVueloHud> Vuelos;
	UPROPERTY() TObjectPtr<UCanvasPanel> RaizHud;
	UPROPERTY() TObjectPtr<UTexture2D> IconoPinas;
	UPROPERTY() TObjectPtr<UTexture2D> IconoLatas;
	UPROPERTY() TObjectPtr<UWidget> DestinoPinas;	// ícono del contador (adonde vuela)
	UPROPERTY() TObjectPtr<UWidget> DestinoLatas;
	int32 PinasMostradas = 0;
	int32 LatasMostradas = 0;
	void LanzarVuelos(bool bPinas, int32 Cantidad);
	void CancelarVuelos(bool bPinas);
	void ActualizarVuelos(float DeltaTime);
	FVector2D PuntoEnHud(const UWidget* W) const;
	void MostrarCuenta(bool bPinas);

	TArray<float> Temblor;	// por corazón: 1 = recién perdido
	float RebotePinas = 0.f;
	float ReboteLatas = 0.f;

	int32 VidasPrevias = -1;
	int32 PinasPrevias = -1;
	int32 LatasPrevias = -1;
	int32 SegundosMostrados = -1;
	float Reloj = 0.f;
	float ProximoBarrido = 0.f;

	bool bBuscoMeta = false;
	UPROPERTY() TObjectPtr<AActor> ActorMeta;	// AQuibarMetaFinal (nivel 1) o MetaNivel del modo de juego (nivel 2)

	bool bTieneInicio = false;
	FVector Inicio = FVector::ZeroVector;
	FVector PosPrevia = FVector::ZeroVector;
	float Recorrido = 0.f;	// distancia realmente recorrida (la ruta no es recta)
	float Progreso = 0.f;
	bool bForzarOculto = false;
};
