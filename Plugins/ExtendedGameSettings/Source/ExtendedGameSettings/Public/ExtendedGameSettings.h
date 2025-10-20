// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FExtendedGameSettingsModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;

	virtual void ShutdownModule() override;


private:

#if WITH_EDITOR
	void OnEditorInitialized(double Duration);

	void InitializeDisplayMode();
#endif
};
