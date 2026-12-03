#pragma once

#include "CoreMinimal.h"

/**
 * Filtro de apodos para la tabla de puntajes del kiosco (pantalla pública, público infantil).
 *
 * El apodo se normaliza antes de comparar para atrapar variantes: mayúsculas, Ñ→N, números que imitan letras
 * (0→O, 1→I, 3→E, 4→A, 5→S, 7→T), K/Q→C, Z→S, V→B... Luego se rechaza si CUALQUIER trozo seguido del apodo
 * (de 2 o 3 letras) está en la lista. Así "CTM", "KTM", "C7M" o "XCTM" quedan bloqueados.
 *
 * Para agregar palabras: escribirlas YA normalizadas (ver Normalizar) en `Prohibidos`.
 */
namespace QuibarFiltroNombres
{
	inline TCHAR NormalizarLetra(TCHAR C)
	{
		C = TChar<TCHAR>::ToUpper(C);
		switch (C)
		{
		case 0x00D1: case 0x00F1: return TEXT('N');	// Ñ ñ
		case TEXT('0'): return TEXT('O');
		case TEXT('1'): return TEXT('I');
		case TEXT('3'): return TEXT('E');
		case TEXT('4'): return TEXT('A');
		case TEXT('5'): return TEXT('S');
		case TEXT('7'): return TEXT('T');
		case TEXT('8'): return TEXT('B');
		case TEXT('K'): case TEXT('Q'): return TEXT('C');
		case TEXT('Z'): return TEXT('S');
		case TEXT('V'): return TEXT('B');
		default: return C;
		}
	}

	inline FString Normalizar(const FString& Nombre)
	{
		FString R;
		for (TCHAR C : Nombre)
		{
			if (C != TEXT(' '))
			{
				R.AppendChar(NormalizarLetra(C));
			}
		}
		return R;
	}

	/** Abreviaturas y palabras ofensivas, ya normalizadas (K/Q→C, V→B, Z→S; la W se queda como W). */
	inline const TArray<FString>& Prohibidos()
	{
		static const TArray<FString> Lista = {
			// Garabatos chilenos abreviados
			TEXT("CTM"), TEXT("CSM"), TEXT("SPN"), TEXT("SCP"), TEXT("CDM"), TEXT("CHT"), TEXT("TMR"), TEXT("MMG"),
			TEXT("WN"), TEXT("WNS"), TEXT("WEA"), TEXT("WEO"), TEXT("HP"), TEXT("HDP"), TEXT("CUL"), TEXT("ANO"),
			TEXT("PTA"), TEXT("PUT"), TEXT("PTO"), TEXT("PIC"), TEXT("PCO"), TEXT("PCA"), TEXT("PNE"),
			TEXT("PJO"), TEXT("PAJ"), TEXT("PJA"), TEXT("MRD"), TEXT("MRC"), TEXT("MCO"), TEXT("CAC"), TEXT("CGO"), TEXT("CGA"),
			TEXT("BRG"), TEXT("BGA"),
			// Inglés
			TEXT("FUC"), TEXT("FCC"), TEXT("SHT"), TEXT("DIC"), TEXT("ASS"), TEXT("SEX"), TEXT("SXY"), TEXT("TIT"), TEXT("CUM"),
			TEXT("CNT"), TEXT("FAG"), TEXT("NIG"), TEXT("NGR"), TEXT("WTF"), TEXT("BCH"), TEXT("XXX"), TEXT("PRN"),
			// Odio
			TEXT("CCC"), TEXT("NAS"), TEXT("SS"),
		};
		return Lista;
	}

	/** true si el apodo (o cualquier trozo de 2+ letras seguidas) es ofensivo. */
	inline bool EsOfensivo(const FString& Nombre)
	{
		const FString N = Normalizar(Nombre);
		for (const FString& P : Prohibidos())
		{
			if (P.Len() >= 2 && N.Contains(P, ESearchCase::CaseSensitive))
			{
				return true;
			}
		}
		return false;
	}
}
