#include "QuibarDatosCuriosos.h"

#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogQuibarContenidos, Log, All);

namespace
{
	/** Fila del banco interno (respaldo si el JSON falta o está roto). */
	struct FDatoInterno
	{
		int32 Nivel;
		const TCHAR* Id;
		const TCHAR* Nombre;
		const TCHAR* Cientifico;
		const TCHAR* Texto;
		int32 Foto;
		const TCHAR* Credito;
	};

	const FDatoInterno BancoInterno[] = {
#include "QuibarDatosCuriososDatos.inl"
	};

	const TCHAR* NombreArchivo = TEXT("contenidos_educativos.json");
	const TCHAR* NombreRegistro = TEXT("registro_contenidos.txt");
	constexpr int32 LargoMaximoDato = 220;	// lo que cabe en la tarjeta "¿SABÍAS QUE...?"

	TArray<FQuibarDatoCurioso> Banco;
	bool bCargado = false;
	FString RutaJsonLeido;			// JSON del que salió el banco (vacío = banco interno)
	FDateTime FechaJsonLeido;		// para releer solo si el archivo cambió
	TMap<FString, UTexture2D*> CacheImagenes;	// imágenes externas ya leídas (en el root set)

	TSet<int32> Vistos;		// índices ya mostrados en la sesión actual
	int32 Pendiente = -1;	// dato elegido para la carga del mapa siguiente
	int32 Ultimo = -1;		// último elegido (para no repetirlo al reiniciar el ciclo)

	/** Archivos de imagen originales de Contenidos/imagenes: el N-ésimo es la textura interna T_Dato_N. */
	const TCHAR* ImagenesOriginales[] = {
		TEXT("01_treile.jpg"),
		TEXT("02_treile.jpg"),
		TEXT("03_treile.jpg"),
		TEXT("04_coipo.jpg"),
		TEXT("05_chingue.jpg"),
		TEXT("06_choroy.jpg"),
		TEXT("07_pudu.jpg"),
		TEXT("08_puma.jpg"),
		TEXT("09_lagartija_tenue.jpg"),
		TEXT("10_zorzal.jpg"),
		TEXT("11_bandurria.jpg"),
		TEXT("12_pato_cortacorrientes.jpg"),
		TEXT("13_pocha_de_los_lagos.jpg"),
		TEXT("14_perca_criolla.jpg"),
		TEXT("15_carmelita_de_concepcion.jpg"),
		TEXT("16_puye.jpg"),
		TEXT("17_bagrecito.jpg"),
		TEXT("18_loica.jpg"),
		TEXT("19_loica.jpg"),
		TEXT("20_loica.jpg"),
		TEXT("21_loica.jpg"),
		TEXT("22_loica.jpg"),
		TEXT("23_coihue.jpg"),
		TEXT("24_roble.jpg"),
		TEXT("25_chilco.jpg"),
		TEXT("26_chercan.jpg"),
		TEXT("27_carpintero_negro.jpg"),
		TEXT("28_carpintero_negro.jpg")
	};

	/** Foto interna de respaldo para una imagen original (por el nombre del archivo); 0 si es una imagen nueva. */
	int32 FotoInterna(const FString& Imagen)
	{
		const FString Archivo = FPaths::GetCleanFilename(Imagen);
		for (int32 i = 0; i < UE_ARRAY_COUNT(ImagenesOriginales); ++i)
		{
			if (Archivo.Equals(ImagenesOriginales[i], ESearchCase::IgnoreCase))
			{
				return i + 1;
			}
		}
		return 0;
	}

	void UsarBancoInterno()
	{
		Banco.Reset();
		for (const FDatoInterno& D : BancoInterno)
		{
			FQuibarDatoCurioso Dato;
			Dato.Nivel = D.Nivel;
			Dato.Id = D.Id;
			Dato.Nombre = D.Nombre;
			Dato.Cientifico = D.Cientifico;
			Dato.Texto = D.Texto;
			Dato.Foto = D.Foto;
			Dato.Credito = D.Credito;
			Banco.Add(MoveTemp(Dato));
		}
	}

	FString RutaJson()
	{
		const FString Carpeta = QuibarDatosCuriosos::CarpetaContenidos();
		return Carpeta.IsEmpty() ? FString() : FPaths::Combine(Carpeta, NombreArchivo);
	}

	void EscribirRegistro(const FString& Carpeta, const TArray<FString>& Lineas)
	{
		for (const FString& L : Lineas)
		{
			UE_LOG(LogQuibarContenidos, Log, TEXT("%s"), *L);
		}
		if (!Carpeta.IsEmpty())
		{
			// Para el personal del centro: queda junto al JSON. Si la carpeta es de solo lectura, basta con el log del juego.
			const FString Texto = FString::Printf(TEXT("Lectura de %s (%s)\r\n\r\n%s\r\n"), NombreArchivo,
				*FDateTime::Now().ToString(TEXT("%d-%m-%Y %H:%M:%S")), *FString::Join(Lineas, TEXT("\r\n")));
			FFileHelper::SaveStringToFile(Texto, *FPaths::Combine(Carpeta, NombreRegistro), FFileHelper::EEncodingOptions::ForceUTF8);
		}
	}

	/** Lee el JSON; si no sirve, deja el banco interno. Devuelve las líneas del registro. */
	void LeerJson(const FString& Ruta)
	{
		TArray<FString> Registro;
		const FString Carpeta = FPaths::GetPath(Ruta);
		RutaJsonLeido = Ruta;
		FechaJsonLeido = IFileManager::Get().GetTimeStamp(*Ruta);

		FString Texto;
		TSharedPtr<FJsonObject> Raiz;
		if (!FFileHelper::LoadFileToString(Texto, *Ruta))
		{
			Registro.Add(TEXT("ERROR: no se pudo abrir el archivo. Se usan los datos curiosos por defecto."));
		}
		else if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Texto), Raiz) || !Raiz.IsValid())
		{
			Registro.Add(TEXT("ERROR: el archivo no es un JSON válido (revisa comas, comillas y llaves). Se usan los datos curiosos por defecto."));
			Raiz.Reset();
		}

		const TArray<TSharedPtr<FJsonValue>>* Lista = nullptr;
		if (Raiz.IsValid() && !Raiz->TryGetArrayField(TEXT("datos_curiosos"), Lista))
		{
			Registro.Add(TEXT("ERROR: falta la lista \"datos_curiosos\". Se usan los datos curiosos por defecto."));
		}

		TArray<FQuibarDatoCurioso> Nuevos;
		if (Lista)
		{
			for (int32 i = 0; i < Lista->Num(); ++i)
			{
				const FString Donde = FString::Printf(TEXT("Dato %d"), i + 1);
				const TSharedPtr<FJsonObject>* Obj = nullptr;
				if (!(*Lista)[i]->TryGetObject(Obj))
				{
					Registro.Add(Donde + TEXT(": no es un objeto { ... }; se omite."));
					continue;
				}
				FQuibarDatoCurioso D;
				(*Obj)->TryGetNumberField(TEXT("nivel"), D.Nivel);
				(*Obj)->TryGetStringField(TEXT("nombre"), D.Nombre);
				(*Obj)->TryGetStringField(TEXT("cientifico"), D.Cientifico);
				(*Obj)->TryGetStringField(TEXT("dato"), D.Texto);
				(*Obj)->TryGetStringField(TEXT("credito"), D.Credito);
				FString Imagen;
				(*Obj)->TryGetStringField(TEXT("imagen"), Imagen);
				D.Nombre.TrimStartAndEndInline();
				D.Texto.TrimStartAndEndInline();
				const FString Nombre = FString::Printf(TEXT("%s (%s)"), *Donde, D.Nombre.IsEmpty() ? TEXT("sin nombre") : *D.Nombre);

				if (D.Nivel < 1 || D.Nivel > 3)
				{
					Registro.Add(Nombre + TEXT(": \"nivel\" debe ser 1, 2 o 3; se omite."));
					continue;
				}
				if (D.Nombre.IsEmpty() || D.Texto.IsEmpty())
				{
					Registro.Add(Nombre + TEXT(": faltan \"nombre\" o \"dato\"; se omite."));
					continue;
				}
				if (D.Texto.Len() > LargoMaximoDato)
				{
					Registro.Add(FString::Printf(TEXT("%s: el dato tiene %d caracteres (máximo %d); se omite."), *Nombre, D.Texto.Len(), LargoMaximoDato));
					continue;
				}
				// Sin "id" en el JSON (era fácil equivocarse): el respaldo sale del nombre del archivo de imagen.
				D.Id = FString::Printf(TEXT("json.%d"), i + 1);
				D.Foto = FotoInterna(Imagen);
				if (!Imagen.IsEmpty())
				{
					D.Imagen = FPaths::IsRelative(Imagen) ? FPaths::Combine(Carpeta, Imagen) : Imagen;
					FPaths::NormalizeFilename(D.Imagen);
					if (!FPaths::FileExists(D.Imagen))
					{
						Registro.Add(FString::Printf(TEXT("%s: no se encontró la imagen \"%s\"%s."), *Nombre, *Imagen,
							D.Foto ? TEXT("; se usa la foto original") : TEXT("; se muestra sin imagen")));
						D.Imagen.Reset();
					}
				}
				else if (!D.Foto)
				{
					Registro.Add(Nombre + TEXT(": no tiene \"imagen\"; se muestra sin imagen."));
				}
				Nuevos.Add(MoveTemp(D));
			}
		}

		if (Nuevos.IsEmpty())
		{
			if (Lista)
			{
				Registro.Add(TEXT("ERROR: ningún dato curioso es válido. Se usan los datos curiosos por defecto."));
			}
			UsarBancoInterno();
		}
		else
		{
			Banco = MoveTemp(Nuevos);
			int32 PorNivel[4] = {};
			for (const FQuibarDatoCurioso& D : Banco)
			{
				++PorNivel[D.Nivel];
			}
			Registro.Insert(FString::Printf(TEXT("OK: %d datos curiosos cargados (nivel 1: %d, nivel 2: %d, nivel 3: %d)."),
				Banco.Num(), PorNivel[1], PorNivel[2], PorNivel[3]), 0);
			for (int32 N = 1; N <= 3; ++N)
			{
				if (!PorNivel[N])
				{
					Registro.Add(FString::Printf(TEXT("AVISO: el nivel %d no tiene datos curiosos; su pantalla de carga mostrará uno de otro nivel."), N));
				}
			}
		}
		EscribirRegistro(Carpeta, Registro);
	}

	/** Carga el banco la primera vez y lo relee si el JSON cambió (o apareció/desapareció). */
	void Asegurar(bool bRevisarCambios)
	{
		if (bCargado && !bRevisarCambios)
		{
			return;
		}
		const FString Ruta = RutaJson();
		const bool bExiste = !Ruta.IsEmpty() && FPaths::FileExists(Ruta);
		if (bCargado)
		{
			const bool bMismo = bExiste ? (Ruta == RutaJsonLeido && IFileManager::Get().GetTimeStamp(*Ruta) == FechaJsonLeido) : RutaJsonLeido.IsEmpty();
			if (bMismo)
			{
				return;
			}
		}
		bCargado = true;
		Vistos.Reset();
		Pendiente = -1;
		Ultimo = -1;
		if (bExiste)
		{
			LeerJson(Ruta);
		}
		else
		{
			RutaJsonLeido.Reset();
			UsarBancoInterno();
			UE_LOG(LogQuibarContenidos, Log, TEXT("No hay %s; se usan los %d datos curiosos por defecto."), NombreArchivo, Banco.Num());
		}
	}
}

FString QuibarDatosCuriosos::CarpetaContenidos()
{
	// 1) Junto al ejecutable (instalación del kiosco). 2) En la carpeta del proyecto (editor y build empaquetado).
	const FString Candidatas[] = {
		FPaths::Combine(FPaths::LaunchDir(), TEXT("Contenidos")),
		FPaths::Combine(FPaths::ProjectDir(), TEXT("Contenidos")),
	};
	for (const FString& C : Candidatas)
	{
		const FString Completa = FPaths::ConvertRelativePathToFull(C);
		if (FPaths::DirectoryExists(Completa))
		{
			return Completa;
		}
	}
	return FString();
}

int32 QuibarDatosCuriosos::Cantidad()
{
	Asegurar(false);
	return Banco.Num();
}

const FQuibarDatoCurioso& QuibarDatosCuriosos::Dato(int32 Indice)
{
	Asegurar(false);
	return Banco[FMath::Clamp(Indice, 0, Banco.Num() - 1)];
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
	Asegurar(false);
	auto Candidatos = [&](bool bSoloNuevos)
	{
		TArray<int32> Lista;
		for (int32 i = 0; i < Banco.Num(); ++i)
		{
			if ((Nivel == 0 || Banco[i].Nivel == Nivel) && (!bSoloNuevos || !Vistos.Contains(i)))
			{
				Lista.Add(i);
			}
		}
		return Lista;
	};

	// Si el nivel no tiene datos (el personal los borró todos), sale uno de cualquier nivel.
	if (Nivel != 0 && Candidatos(false).IsEmpty())
	{
		Nivel = 0;
	}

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
	Asegurar(true);	// si el personal editó el JSON, los cambios se ven desde la sesión siguiente
}

UTexture2D* QuibarDatosCuriosos::CargarFoto(int32 Indice)
{
	const FQuibarDatoCurioso& D = Dato(Indice);
	if (!D.Imagen.IsEmpty())
	{
		if (UTexture2D** EnCache = CacheImagenes.Find(D.Imagen))
		{
			return *EnCache;
		}
		if (UTexture2D* T = FImageUtils::ImportFileAsTexture2D(D.Imagen))
		{
			T->AddToRoot();	// vive mientras dure el juego (son pocas y se reutilizan entre cargas)
			CacheImagenes.Add(D.Imagen, T);
			return T;
		}
		UE_LOG(LogQuibarContenidos, Warning, TEXT("No se pudo leer la imagen %s (¿formato distinto de JPG/PNG?)."), *D.Imagen);
	}
	if (D.Foto > 0)
	{
		const FString Ruta = FString::Printf(TEXT("/Game/Quibar/DatosCuriosos/T_Dato_%02d.T_Dato_%02d"), D.Foto, D.Foto);
		return LoadObject<UTexture2D>(nullptr, *Ruta);
	}
	return nullptr;
}
