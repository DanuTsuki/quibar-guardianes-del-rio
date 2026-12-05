// Fill out your copyright notice in the Description page of Project Settings.

#include "AI_Unreal_Test.h"
#include "Modules/ModuleManager.h"
#include "QuibarDispositivo.h"
#include "QuibarMandos.h"

class FAI_Unreal_TestModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override { QuibarMandos::Registrar(); QuibarDispositivo::Registrar(); }
	virtual void ShutdownModule() override { QuibarDispositivo::Quitar(); QuibarMandos::Quitar(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE( FAI_Unreal_TestModule, AI_Unreal_Test, "AI_Unreal_Test" );
