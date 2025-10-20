// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/EgsGraphicsTypes.h"
#include "QualityPreset.generated.h"

class UExtendedGameSettingsSubsystem;


// Class used to store/set graphics settings preset values.
UCLASS(BlueprintType)
class EXTENDEDGAMESETTINGS_API UQualityPreset : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Preset")
	FName PresetName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EViewDistanceMode ViewDistance;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode AntiAliasingQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode PostProcessingQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode ShadowsQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode GlobalIlluminationQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode ReflectionsQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode TexturesQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode EffectsQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode FoliageQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode ShadingQuality;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Graphics Settings")
	EEngineScalabilityMode LandscapeQuality;


	// Sets the QualityPreset's settings into the ExtendedGameSettingsSubsystem.
	void ApplyQualityPreset(UExtendedGameSettingsSubsystem *Subsystem);

	// Returns if the QualityPreset's settings are currently set into the ExtendedGameSettingsSubsystem.
	// @Returns True if the QualityPreset's settings are currently set into the ExtendedGameSettingsSubsystem. False otherwise.
	bool IsActiveQualityPreset(UExtendedGameSettingsSubsystem *Subsystem);
};
