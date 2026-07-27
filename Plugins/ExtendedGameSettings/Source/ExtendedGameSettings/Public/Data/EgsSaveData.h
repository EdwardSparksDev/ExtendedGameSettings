// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Data/EgsAudioTypes.h"
#include "Data/EgsControlsTypes.h"
#include "Data/EgsGraphicsTypes.h"
#include "Data/EgsAccessibilityTypes.h"
#include "EgsSaveData.generated.h"


// Class containing all saved game settings.
UCLASS()
class EXTENDEDGAMESETTINGS_API UEgsSaveData : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadWrite, Category = "Audio Settings")
	FEgsAudioSettings AudioSettings;

	UPROPERTY(BlueprintReadWrite, Category = "Controls Settings")
	FEgsControlsSettings ControlsSettings;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	FEgsGraphicsSettings GraphicsSettings;

	UPROPERTY(BlueprintReadWrite, Category = "Accessibility Settings")
	FEgsAccessibilitySettings AccessibilitySettings;
};