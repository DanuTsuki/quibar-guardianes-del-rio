#pragma once

#include "CoreMinimal.h"

/**
 * Datos de la fauna low-poly (coleccion_10_animales_lowpoly.glb). El GLB no trae esqueleto: cada animal es una jerarquía
 * de partes rígidas y las animaciones mueven esas partes (traslación y rotación por clave). `QuibarFaunaDatos.cpp` lo
 * genera `fauna_gen.py` (no editar a mano). Unidades en cm, ejes de Unreal, el animal mira hacia +X.
 */
namespace QuibarFauna
{
	struct FHueso
	{
		const char* Nombre;
		int32 Padre;		// -1 = raíz
		float MidT[3];		// transformación fija entre el hueso padre y este (nodos intermedios sin animar)
		float MidQ[4];
		float ReposoT[3];	// pose de reposo propia (si la animación no la sobreescribe)
		float ReposoQ[4];
		const char* Malla;	// nombre del StaticMesh (vacío si no tiene geometría)
	};

	struct FPista
	{
		int32 Hueso;
		int32 bRotacion;	// 1 = rotación (xyzw), 0 = traslación (xyz)
		int32 NumClaves;
		int32 OffsetTiempos;
		int32 OffsetValores;
	};

	struct FAnimacion
	{
		const char* Nombre;
		float Duracion;
		int32 PrimeraPista;
		int32 NumPistas;
	};

	struct FEspecie
	{
		const char* Nombre;
		const FHueso* Huesos;
		int32 NumHuesos;
		const FPista* Pistas;
		const FAnimacion* Animaciones;
		int32 NumAnimaciones;
		float Extension[6];	// minX,maxX,minY,maxY,minZ,maxZ (cm)
	};

	extern const FEspecie Especies[];
	extern const int32 NumEspecies;
	const float* TiemposGlobal();
	const float* ValoresGlobal();
}
