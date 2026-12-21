// Fill out your copyright notice in the Description page of Project Settings.

using System.IO;
using UnrealBuildTool;

public class AI_Unreal_Test : ModuleRules
{
	public AI_Unreal_Test(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore" });

		PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription", "ApplicationCore", "InputDevice", "Json" });

		// Contenidos editables por el personal (datos curiosos + imágenes): se copian al build empaquetado tal cual,
		// fuera del .pak, para que se puedan cambiar sin recompilar. Ver QuibarDatosCuriosos y Contenidos/LEEME.txt.
		string Contenidos = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Contenidos"));
		if (Directory.Exists(Contenidos))
		{
			foreach (string Archivo in Directory.GetFiles(Contenidos, "*", SearchOption.AllDirectories))
			{
				if (Path.GetFileName(Archivo) == "registro_contenidos.txt") continue;
				string Relativo = Archivo.Substring(Contenidos.Length).TrimStart('\\', '/').Replace('\\', '/');
				RuntimeDependencies.Add("$(ProjectDir)/Contenidos/" + Relativo, StagedFileType.NonUFS);
			}
		}

		// Scripts de apoyo del kiosco (arranque que reabre el juego, respaldo y guía para el personal): viajan con el juego.
		string Kiosco = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "Kiosco"));
		if (Directory.Exists(Kiosco))
		{
			foreach (string Archivo in Directory.GetFiles(Kiosco, "*", SearchOption.AllDirectories))
			{
				string Relativo = Archivo.Substring(Kiosco.Length).TrimStart('\\', '/').Replace('\\', '/');
				RuntimeDependencies.Add("$(ProjectDir)/Kiosco/" + Relativo, StagedFileType.NonUFS);
			}
		}

		// Solo editor: Quibar.Audio.Importar (importa los WAV de SourceArt/Audio). Ver QuibarAudioEditor.cpp.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetTools" });
		}

		// SDL3 (licencia zlib): lee PS4, PS5 y otros mandos que no son XInput. Ver QuibarMandos.
		string Sdl = Path.Combine(ModuleDirectory, "..", "ThirdParty", "SDL3Quibar");
		PrivateIncludePaths.Add(Path.Combine(Sdl, "include"));
		PublicAdditionalLibraries.Add(Path.Combine(Sdl, "lib", "Win64", "SDL3.lib"));
		PublicDelayLoadDLLs.Add("SDL3.dll");
		RuntimeDependencies.Add("$(ProjectDir)/Binaries/Win64/SDL3.dll", Path.Combine(Sdl, "lib", "Win64", "SDL3.dll"));

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
