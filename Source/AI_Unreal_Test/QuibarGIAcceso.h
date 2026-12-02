#pragma once

#include "CoreMinimal.h"
#include "UObject/UnrealType.h"

/**
 * Acceso por nombre a variables y funciones sin parámetros del Game Instance / corredor, que siguen en Blueprint
 * (BP_QuibarGameInstance: Basura, Elementos, TiempoLimite, TiempoRestante, Meta, ReiniciarPartida;
 * BP_QuibarRunner: LlegarMeta). Si algo falta devuelve el valor por defecto sin romper.
 */
namespace QuibarGI
{
	inline FProperty* Buscar(const UObject* Objeto, const TCHAR* Nombre)
	{
		if (!Objeto)
		{
			return nullptr;
		}
		for (TFieldIterator<FProperty> It(Objeto->GetClass()); It; ++It)
		{
			if (It->GetName().Equals(Nombre, ESearchCase::IgnoreCase))
			{
				return *It;
			}
		}
		return nullptr;
	}

	inline int32 LeerInt(const UObject* Objeto, const TCHAR* Nombre, int32 Defecto = 0)
	{
		if (const FIntProperty* P = CastField<FIntProperty>(Buscar(Objeto, Nombre)))
		{
			return P->GetPropertyValue_InContainer(Objeto);
		}
		return Defecto;
	}

	inline bool LeerBool(const UObject* Objeto, const TCHAR* Nombre, bool bDefecto = false)
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(Buscar(Objeto, Nombre)))
		{
			return P->GetPropertyValue_InContainer(Objeto);
		}
		return bDefecto;
	}

	inline float LeerFloat(const UObject* Objeto, const TCHAR* Nombre, float Defecto = 0.f)
	{
		FProperty* P = Buscar(Objeto, Nombre);
		if (const FDoubleProperty* D = CastField<FDoubleProperty>(P))
		{
			return static_cast<float>(D->GetPropertyValue_InContainer(Objeto));
		}
		if (const FFloatProperty* F = CastField<FFloatProperty>(P))
		{
			return F->GetPropertyValue_InContainer(Objeto);
		}
		return Defecto;
	}

	inline void EscribirInt(UObject* Objeto, const TCHAR* Nombre, int32 Valor)
	{
		if (const FIntProperty* P = CastField<FIntProperty>(Buscar(Objeto, Nombre)))
		{
			P->SetPropertyValue_InContainer(Objeto, Valor);
		}
	}

	inline void EscribirFloat(UObject* Objeto, const TCHAR* Nombre, float Valor)
	{
		FProperty* P = Buscar(Objeto, Nombre);
		if (const FDoubleProperty* D = CastField<FDoubleProperty>(P))
		{
			D->SetPropertyValue_InContainer(Objeto, static_cast<double>(Valor));
		}
		else if (const FFloatProperty* F = CastField<FFloatProperty>(P))
		{
			F->SetPropertyValue_InContainer(Objeto, Valor);
		}
	}

	inline void EscribirBool(UObject* Objeto, const TCHAR* Nombre, bool bValor)
	{
		if (const FBoolProperty* P = CastField<FBoolProperty>(Buscar(Objeto, Nombre)))
		{
			P->SetPropertyValue_InContainer(Objeto, bValor);
		}
	}

	/** Llama a una función sin parámetros. Devuelve false si no existe. */
	inline bool Llamar(UObject* Objeto, const TCHAR* Nombre)
	{
		if (Objeto)
		{
			if (UFunction* F = Objeto->FindFunction(FName(Nombre)))
			{
				if (F->NumParms == 0)
				{
					Objeto->ProcessEvent(F, nullptr);
					return true;
				}
			}
		}
		return false;
	}
}
