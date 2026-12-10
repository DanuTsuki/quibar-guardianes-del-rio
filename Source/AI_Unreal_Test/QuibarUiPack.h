#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "QuibarUiPack.generated.h"

class UTexture2D;

/**
 * Texturas del pack de interfaz (Content/Quibar/UI/Pack). Se cargan en el constructor para que queden
 * referenciadas desde C++ (y por tanto incluidas al empaquetar). Uso: UQuibarUiPack::Get()->Pina.
 */
UCLASS()
class AI_UNREAL_TEST_API UQuibarUiPack : public UObject
{
	GENERATED_BODY()

public:
	UQuibarUiPack();

	static const UQuibarUiPack* Get() { return GetDefault<UQuibarUiPack>(); }

	// Iconos
	UPROPERTY() TObjectPtr<UTexture2D> Pina;
	UPROPERTY() TObjectPtr<UTexture2D> Lata;
	UPROPERTY() TObjectPtr<UTexture2D> Vaso;	// recolectable único del juego (vaso desechable)
	UPROPERTY() TObjectPtr<UTexture2D> Barril;	// tarro contaminante del río (nivel 2)
	UPROPERTY() TObjectPtr<UTexture2D> Tarro;
	UPROPERTY() TObjectPtr<UTexture2D> FamiliaPeces;	// meta del nivel 2: devolver el pez a su familia
	UPROPERTY() TObjectPtr<UTexture2D> CorazonLleno;
	UPROPERTY() TObjectPtr<UTexture2D> CorazonVacio;
	UPROPERTY() TObjectPtr<UTexture2D> Cronometro;
	UPROPERTY() TObjectPtr<UTexture2D> Estrella;
	UPROPERTY() TObjectPtr<UTexture2D> Ramita;		// recolectable del nivel 3 (manojo de ramitas)
	UPROPERTY() TObjectPtr<UTexture2D> Pajarera;	// meta del nivel 3

	// Marcos y paneles
	UPROPERTY() TObjectPtr<UTexture2D> MarcoReloj;
	UPROPERTY() TObjectPtr<UTexture2D> MarcoPlaca;
	UPROPERTY() TObjectPtr<UTexture2D> PanelVictoria;
	UPROPERTY() TObjectPtr<UTexture2D> CintaTitulo;
	UPROPERTY() TObjectPtr<UTexture2D> BarraFondo;
	UPROPERTY() TObjectPtr<UTexture2D> BarraRelleno;

	// Botones y teclas
	UPROPERTY() TObjectPtr<UTexture2D> BtnTurquesa;
	UPROPERTY() TObjectPtr<UTexture2D> BtnNaranja;
	UPROPERTY() TObjectPtr<UTexture2D> BtnMadera;
	UPROPERTY() TObjectPtr<UTexture2D> TeclaEspacio;
	UPROPERTY() TObjectPtr<UTexture2D> TeclaEsc;
	UPROPERTY() TObjectPtr<UTexture2D> MandoA;
	UPROPERTY() TObjectPtr<UTexture2D> MandoB;
	// Glifos generados (SourceArt/Glifos/generar_glifos.py): PlayStation y teclas de mover. Ver QuibarDispositivo.
	UPROPERTY() TObjectPtr<UTexture2D> GlifoPSCruz;
	UPROPERTY() TObjectPtr<UTexture2D> GlifoPSCirculo;
	UPROPERTY() TObjectPtr<UTexture2D> GlifoCruceta;
	UPROPERTY() TObjectPtr<UTexture2D> GlifoPSPalanca;	// stick izquierdo: "mover" con mando PlayStation
	UPROPERTY() TObjectPtr<UTexture2D> GlifoFlechas;
	UPROPERTY() TObjectPtr<UTexture2D> IconoAvanzar;
	UPROPERTY() TObjectPtr<UTexture2D> IconoRepetir;

	// Personaje (arte del menú)
	UPROPERTY() TObjectPtr<UTexture2D> Zorro;

	// HUD del selector de niveles (Content/Selector/UI/Nuevo)
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> PuntajesNivel;	// panel "Mejores puntajes" de los niveles 1, 2 y 3
	UPROPERTY() TObjectPtr<UTexture2D> FilaPuntaje;				// barra de fila con cápsula oscura
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> MedallasPuesto;	// medallas de los puestos 1..5
	UPROPERTY() TObjectPtr<UTexture2D> ControlesPanel;			// panel "Controles de navegación" (dock abajo a la derecha)
};
