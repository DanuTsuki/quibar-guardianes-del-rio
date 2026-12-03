// Fill out your copyright notice in the Description page of Project Settings.

using System.IO;
using UnrealBuildTool;

public class AI_Unreal_Test : ModuleRules
{
	public AI_Unreal_Test(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore" });

		PrivateDependencyModuleNames.AddRange(new string[] { "MeshDescription", "StaticMeshDescription", "ApplicationCore", "InputDevice" });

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
