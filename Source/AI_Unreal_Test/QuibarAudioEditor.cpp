// Comando de editor que crea (o actualiza) los assets de audio en /Game/Quibar/Audio.
// Existe porque el MCP del editor no tiene herramienta para crear SoundClass/SoundMix/SoundConcurrency.
// Uso en la consola del editor:  Quibar.Audio.CrearAssets   (luego guardar con save_assets)

#if WITH_EDITOR

#include "QuibarBancoSonidos.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "AssetImportTask.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "IAssetTools.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundMix.h"
#include "UObject/Package.h"

namespace QuibarAudioEditor
{
	const FString Carpeta = TEXT("/Game/Quibar/Audio/");

	/** Carga el asset si existe; si no, lo crea en su propio paquete y lo registra. */
	template <typename T>
	T* ObtenerOCrear(const FString& Nombre, UClass* Clase = T::StaticClass())
	{
		const FString RutaPaquete = Carpeta + Nombre;
		if (T* Existente = LoadObject<T>(nullptr, *(RutaPaquete + TEXT(".") + Nombre), nullptr, LOAD_NoWarn))
		{
			Existente->Modify();
			Existente->MarkPackageDirty();
			return Existente;
		}
		UPackage* Paquete = CreatePackage(*RutaPaquete);
		T* Nuevo = NewObject<T>(Paquete, Clase, *Nombre, RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Nuevo);
		Nuevo->MarkPackageDirty();
		return Nuevo;
	}

	void Crear()
	{
		USoundClass* Musica = ObtenerOCrear<USoundClass>(TEXT("SC_Musica"));
		USoundClass* SFX = ObtenerOCrear<USoundClass>(TEXT("SC_SFX"));
		USoundClass* UI = ObtenerOCrear<USoundClass>(TEXT("SC_UI"));

		// Mezcla base del kiosco: la música bastante más baja que los efectos.
		USoundMix* Mezcla = ObtenerOCrear<USoundMix>(TEXT("SM_QuibarBase"));
		Mezcla->SoundClassEffects.Reset();
		auto Ajuste = [Mezcla](USoundClass* Clase, float Volumen)
		{
			FSoundClassAdjuster A;
			A.SoundClassObject = Clase;
			A.VolumeAdjuster = Volumen;
			A.PitchAdjuster = 1.f;
			A.bApplyToChildren = true;
			Mezcla->SoundClassEffects.Add(A);
		};
		Ajuste(Musica, 0.55f);
		Ajuste(SFX, 1.f);
		Ajuste(UI, 0.8f);

		// Sonidos rápidos: máximo 3 a la vez; si llega uno nuevo, se corta el más antiguo.
		USoundConcurrency* Rapidos = ObtenerOCrear<USoundConcurrency>(TEXT("SCon_Rapidos"));
		Rapidos->Concurrency.MaxCount = 3;
		Rapidos->Concurrency.bLimitToOwner = false;
		Rapidos->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;

		UQuibarBancoSonidos* Banco = ObtenerOCrear<UQuibarBancoSonidos>(TEXT("DA_BancoSonidos"));
		Banco->ClaseMusica = Musica;
		Banco->ClaseSFX = SFX;
		Banco->ClaseUI = UI;
		Banco->MezclaBase = Mezcla;
		Banco->ConcurrenciaRapidos = Rapidos;

		// Única música existente hasta tener los CC0: Sledge como pista del nivel 1.
		if (USoundBase* Sledge = LoadObject<USoundBase>(nullptr, TEXT("/Game/Sound/Sledge.Sledge")))
		{
			FQuibarEntradaPista& P = Banco->Musica.FindOrAdd(EQuibarMusica::Nivel1);
			if (!P.Sonido)
			{
				P.Sonido = Sledge;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("Quibar.Audio.CrearAssets: listos SC_Musica/SC_SFX/SC_UI, SM_QuibarBase, SCon_Rapidos, DA_BancoSonidos en %s (falta guardar)."), *Carpeta);
	}

	/** "SFX_Pina" -> Pina, "UI_CuentaYa" -> Cuenta_Ya, "JNG_Victoria" -> JingleVictoria, "SFX_Paso_2" -> Paso. */
	bool SonidoDeArchivo(const FString& Base, EQuibarSonido& Salida)
	{
		FString Nombre = Base;
		if (Nombre.StartsWith(TEXT("SFX_"))) { Nombre.RightChopInline(4); }
		else if (Nombre.StartsWith(TEXT("JNG_"))) { Nombre = TEXT("Jingle") + Nombre.RightChop(4); }
		else if (Nombre.StartsWith(TEXT("UI_Cuenta"))) { Nombre = TEXT("Cuenta_") + Nombre.RightChop(9); }
		int32 Guion;
		if (Nombre.FindLastChar(TEXT('_'), Guion) && Nombre.Mid(Guion + 1).IsNumeric())
		{
			Nombre.LeftInline(Guion);
		}
		const UEnum* E = StaticEnum<EQuibarSonido>();
		for (int32 i = 0; i < E->NumEnums() - 1; ++i)
		{
			if (E->GetNameStringByIndex(i).Equals(Nombre, ESearchCase::IgnoreCase))
			{
				Salida = static_cast<EQuibarSonido>(E->GetValueByIndex(i));
				return true;
			}
		}
		return false;
	}

	template <typename TEnum>
	bool EnumDeNombre(const FString& Nombre, TEnum& Salida)
	{
		const UEnum* E = StaticEnum<TEnum>();
		for (int32 i = 0; i < E->NumEnums() - 1; ++i)
		{
			if (E->GetNameStringByIndex(i).Equals(Nombre, ESearchCase::IgnoreCase))
			{
				Salida = static_cast<TEnum>(E->GetValueByIndex(i));
				return true;
			}
		}
		return false;
	}

	/** Valores iniciales de mezcla para un efecto que entra por primera vez al banco (luego se ajustan a mano). */
	void ValoresIniciales(EQuibarSonido S, FQuibarEntradaSonido& E)
	{
		switch (S)
		{
		case EQuibarSonido::Pina: E.bEscalonado = true; E.bRapido = true; E.VariacionTono = 0.f; E.Volumen = 0.8f; break;
		case EQuibarSonido::Basura: E.bRapido = true; E.Volumen = 0.9f; break;
		case EQuibarSonido::Paso: E.bRapido = true; E.Volumen = 0.35f; E.VariacionTono = 0.08f; break;
		case EQuibarSonido::Aterrizaje: E.Volumen = 0.5f; break;
		case EQuibarSonido::TicTac: E.Volumen = 0.7f; E.VariacionTono = 0.f; break;
		case EQuibarSonido::TiroBasura:
		case EQuibarSonido::BasuraEnTarro: E.bRapido = true; break;
		case EQuibarSonido::JingleVictoria:
		case EQuibarSonido::JingleCansado:
		case EQuibarSonido::JingleRecord:
		case EQuibarSonido::JingleTriste:
		case EQuibarSonido::JinglePulgar:
		case EQuibarSonido::JingleFiesta: E.VariacionTono = 0.f; break;
		case EQuibarSonido::Ramita: E.bEscalonado = true; E.bRapido = true; E.VariacionTono = 0.f; E.Volumen = 0.9f; break;
		case EQuibarSonido::Brazada: E.bRapido = true; E.Volumen = 0.35f; E.VariacionTono = 0.1f; break;
		case EQuibarSonido::Burbujas:
		case EQuibarSonido::Chapuzon:
		case EQuibarSonido::Corte:
		case EQuibarSonido::Pinchos:
		case EQuibarSonido::RamitaVuela:
		case EQuibarSonido::NidoArmar: E.bRapido = true; break;
		case EQuibarSonido::Crujido: E.Volumen = 0.7f; break;
		default: break;
		}
		if ((S >= EQuibarSonido::UI_Mover && S <= EQuibarSonido::Cuenta_Ya) || S == EQuibarSonido::UI_Borrar)
		{
			E.Volumen = 0.8f;
			E.VariacionTono = 0.f;
		}
	}

	/**
	 * Importa SourceArt/Audio/{Musica,Ambiente,SFX,UI}/*.wav a /Game/Quibar/Audio/<carpeta> y los asigna en DA_BancoSonidos
	 * por nombre (MUS_Nivel1 -> Musica.Nivel1, AMB_Rio -> Ambientes.Rio, AMB_Pajaros -> Ambientes.Bosque, SFX_Paso_N -> variantes).
	 * Reimportar reemplaza el audio pero conserva los volúmenes ya ajustados en el banco.
	 */
	void Importar()
	{
		Crear();
		UQuibarBancoSonidos* Banco = LoadObject<UQuibarBancoSonidos>(nullptr, TEXT("/Game/Quibar/Audio/DA_BancoSonidos.DA_BancoSonidos"));
		if (!Banco)
		{
			return;
		}
		IAssetTools& Herramientas = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		const FString Origen = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("SourceArt/Audio"));
		const TCHAR* Carpetas[] = { TEXT("Musica"), TEXT("Ambiente"), TEXT("SFX"), TEXT("UI") };

		TMap<EQuibarSonido, TArray<USoundBase*>> Tomas;
		int32 Importados = 0;
		for (const TCHAR* Sub : Carpetas)
		{
			TArray<FString> Archivos;
			IFileManager::Get().FindFiles(Archivos, *(Origen / Sub / TEXT("*.wav")), true, false);
			Archivos.Sort();
			for (const FString& Archivo : Archivos)
			{
				UAssetImportTask* Tarea = NewObject<UAssetImportTask>();
				Tarea->Filename = Origen / Sub / Archivo;
				Tarea->DestinationPath = Carpeta + Sub;
				Tarea->DestinationName = FPaths::GetBaseFilename(Archivo);
				Tarea->bAutomated = true;
				Tarea->bReplaceExisting = true;
				Tarea->bSave = false;
				Herramientas.ImportAssetTasks({ Tarea });

				USoundWave* Onda = Tarea->GetObjects().Num() > 0 ? Cast<USoundWave>(Tarea->GetObjects()[0]) : nullptr;
				if (!Onda)
				{
					UE_LOG(LogTemp, Warning, TEXT("Quibar.Audio.Importar: no se pudo importar %s"), *Tarea->Filename);
					continue;
				}
				++Importados;
				const FString Base = FPaths::GetBaseFilename(Archivo);
				const bool bBucle = FCString::Strcmp(Sub, TEXT("Musica")) == 0 || FCString::Strcmp(Sub, TEXT("Ambiente")) == 0;
				Onda->Modify();
				Onda->bLooping = bBucle;
				Onda->MarkPackageDirty();

				EQuibarMusica M;
				EQuibarAmbiente A;
				EQuibarSonido S;
				if (Base.StartsWith(TEXT("MUS_")) && EnumDeNombre(Base.RightChop(4), M))
				{
					Banco->Musica.FindOrAdd(M).Sonido = Onda;
				}
				else if (Base.StartsWith(TEXT("AMB_")))
				{
					const FString N = Base.RightChop(4);
					if (N.Equals(TEXT("Pajaros"), ESearchCase::IgnoreCase)) { A = EQuibarAmbiente::Bosque; }
					else if (N.Equals(TEXT("Noche"), ESearchCase::IgnoreCase)) { A = EQuibarAmbiente::BosqueNoche; }
					else if (!EnumDeNombre(N, A)) { continue; }
					FQuibarEntradaPista& P = Banco->Ambientes.FindOrAdd(A);
					const bool bNueva = !P.Sonido;
					P.Sonido = Onda;
					if (bNueva) { P.Volumen = 0.35f; }
				}
				else if (SonidoDeArchivo(Base, S))
				{
					Tomas.FindOrAdd(S).Add(Onda);
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("Quibar.Audio.Importar: %s no corresponde a ningún evento"), *Base);
				}
			}
		}
		for (const TPair<EQuibarSonido, TArray<USoundBase*>>& T : Tomas)
		{
			const bool bNueva = !Banco->Sonidos.Contains(T.Key);
			FQuibarEntradaSonido& E = Banco->Sonidos.FindOrAdd(T.Key);
			if (bNueva) { ValoresIniciales(T.Key, E); }
			E.Sonido = T.Value[0];
			E.Variantes.Reset();
			for (int32 i = 1; i < T.Value.Num(); ++i) { E.Variantes.Add(T.Value[i]); }
		}
		Banco->Modify();
		Banco->MarkPackageDirty();
		UE_LOG(LogTemp, Log, TEXT("Quibar.Audio.Importar: %d WAV importados, %d efectos en el banco (falta guardar)."), Importados, Banco->Sonidos.Num());
	}

	static FAutoConsoleCommand GCmdImportar(TEXT("Quibar.Audio.Importar"),
		TEXT("Importa SourceArt/Audio/{Musica,Ambiente,SFX,UI}/*.wav a /Game/Quibar/Audio y los asigna en DA_BancoSonidos (solo editor)."),
		FConsoleCommandDelegate::CreateStatic(&Importar));

	static FAutoConsoleCommand GCmdCrear(TEXT("Quibar.Audio.CrearAssets"),
		TEXT("Crea o actualiza SoundClasses, SoundMix, concurrencia y DA_BancoSonidos en /Game/Quibar/Audio (solo editor)."),
		FConsoleCommandDelegate::CreateStatic(&Crear));
}

#endif
