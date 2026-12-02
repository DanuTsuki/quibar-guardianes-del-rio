#include "QuibarDatosCuriosos.h"

#include "Engine/Texture2D.h"

namespace
{
	const FQuibarDatoCurioso Banco[] = {
#include "QuibarDatosCuriososDatos.inl"
	};

	TSet<int32> Vistos;		// índices ya mostrados en la sesión actual
	int32 Pendiente = -1;	// dato elegido para la carga del mapa siguiente
	int32 Ultimo = -1;		// último elegido (para no repetirlo al reiniciar el ciclo)
}

int32 QuibarDatosCuriosos::Cantidad()
{
	return UE_ARRAY_COUNT(Banco);
}

const FQuibarDatoCurioso& QuibarDatosCuriosos::Dato(int32 Indice)
{
	return Banco[FMath::Clamp(Indice, 0, Cantidad() - 1)];
}

int32 QuibarDatosCuriosos::NivelDeMapa(const FString& NombreMapa)
{
	for (int32 N = 1; N <= 3; ++N)
	{
		if (NombreMapa.Contains(FString::Printf(TEXT("lvl%d"), N), ESearchCase::IgnoreCase))
		{
			return N;
		}
	}
	return 0;
}

int32 QuibarDatosCuriosos::Elegir(int32 Nivel)
{
	auto Candidatos = [&](bool bSoloNuevos)
	{
		TArray<int32> Lista;
		for (int32 i = 0; i < Cantidad(); ++i)
		{
			if ((Nivel == 0 || Banco[i].Nivel == Nivel) && (!bSoloNuevos || !Vistos.Contains(i)))
			{
				Lista.Add(i);
			}
		}
		return Lista;
	};

	TArray<int32> Lista = Candidatos(true);
	if (Lista.IsEmpty())
	{
		// Se agotaron los de este nivel dentro de la sesión: se vuelve a empezar con ellos (sin repetir el último).
		for (int32 i : Candidatos(false))
		{
			Vistos.Remove(i);
		}
		Lista = Candidatos(true);
		if (Lista.Num() > 1)
		{
			Lista.Remove(Ultimo);
		}
	}
	if (Lista.IsEmpty())
	{
		return 0;
	}
	const int32 Elegido = Lista[FMath::RandRange(0, Lista.Num() - 1)];
	Vistos.Add(Elegido);
	Ultimo = Elegido;
	return Elegido;
}

int32 QuibarDatosCuriosos::ElegirPendiente(int32 Nivel)
{
	Pendiente = Elegir(Nivel);
	return Pendiente;
}

int32 QuibarDatosCuriosos::TomarPendiente()
{
	const int32 P = Pendiente;
	Pendiente = -1;
	return P;
}

void QuibarDatosCuriosos::NuevaSesion()
{
	Vistos.Reset();
	Pendiente = -1;
}

UTexture2D* QuibarDatosCuriosos::CargarFoto(int32 Indice)
{
	const FString Ruta = FString::Printf(TEXT("/Game/Quibar/DatosCuriosos/T_Dato_%02d.T_Dato_%02d"), Dato(Indice).Foto, Dato(Indice).Foto);
	return LoadObject<UTexture2D>(nullptr, *Ruta);
}
