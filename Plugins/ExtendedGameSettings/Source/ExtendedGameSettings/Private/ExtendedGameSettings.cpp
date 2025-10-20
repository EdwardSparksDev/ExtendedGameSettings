// Copyright Epic Games, Inc. All Rights Reserved.

#include "ExtendedGameSettings.h"
#include "Editor/EgsLogging.h"
#include "GeneralProjectSettings.h"


DEFINE_LOG_CATEGORY(ExtendedGameSettings);


#define LOCTEXT_NAMESPACE "FExtendedGameSettingsModule"

void FExtendedGameSettingsModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module

#if WITH_EDITOR
	FEditorDelegates::OnEditorInitialized.AddRaw(this, &FExtendedGameSettingsModule::OnEditorInitialized);
#endif
}


void FExtendedGameSettingsModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}


#if WITH_EDITOR
void FExtendedGameSettingsModule::OnEditorInitialized(double Duration)
{
	InitializeDisplayMode();
}


void FExtendedGameSettingsModule::InitializeDisplayMode()
{
	if (!GEngine)
	{
		UE_LOG(ExtendedGameSettings, Error, TEXT("[ExtendedGameSettings] InitializeDisplayMode(): error with GEngine initialization!"));
		return;
	}

	FString Section = TEXT("/Script/EngineSettings.GeneralProjectSettings");
	FString AllowWindowResizeKey = TEXT("bAllowWindowResize");
	FString AllowMaximizeKey = TEXT("bAllowMaximize");
	bool bAllowWindowResize;
	bool bAllowMaximize;

	GConfig->GetBool(*Section, *AllowWindowResizeKey, bAllowWindowResize, GGameIni);
	GConfig->GetBool(*Section, *AllowMaximizeKey, bAllowMaximize, GGameIni);

	if (bAllowWindowResize || bAllowMaximize)
	{
		UGeneralProjectSettings *ProjectSettings = GetMutableDefault<UGeneralProjectSettings>();
		if (!ProjectSettings)
		{
			UE_LOG(ExtendedGameSettings, Error, TEXT("[ExtendedGameSettings] InitializeDisplayMode(): could not retrieve GeneralProjectSettings!"));
			return;
		}

		if (bAllowWindowResize)
		{
			ProjectSettings->bAllowWindowResize = false;
			UE_LOG(ExtendedGameSettings, Log, TEXT("Forced bAllowWindowResize to false."));
		}
		if (bAllowMaximize)
		{
			ProjectSettings->bAllowMaximize = false;
			UE_LOG(ExtendedGameSettings, Log, TEXT("Forced bAllowMaximize to false."));
		}

		ProjectSettings->SaveConfig();
		ProjectSettings->TryUpdateDefaultConfigFile(GGameIni);
	}
}
#endif

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FExtendedGameSettingsModule, ExtendedGameSettings)