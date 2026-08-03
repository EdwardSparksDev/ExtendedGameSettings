// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Data/QualityPreset.h"
#include "Data/EgsAudioTypes.h"
#include "EgsControlPanel.generated.h"

class USoundMix;


// Class containing game settings configurations.
UCLASS(BlueprintType)
class EXTENDEDGAMESETTINGS_API UEgsControlPanel : public UDataAsset
{
	GENERATED_BODY()

public:

#pragma region General Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "General Settings")
	bool bDisableSettingsInEditor = true;
#pragma endregion


#pragma region Enabled Panels
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Panels")
	bool bDisplayAudioPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Panels")
	bool bDisplayControlsPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Panels")
	bool bDisplayGraphicsPanel = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Panels")
	bool bDisplayAccessibilityPanel = true;
#pragma endregion


#pragma region Enabled Settings

#pragma region Audio Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Audio")
	bool bAudioVolumes = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Audio")
	bool bMuteOnFocusLoss = true;
#pragma endregion


#pragma region Controls Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Controls")
	bool bMouseHorizontalSensitivity = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Controls")
	bool bMouseVerticalSensitivity = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Controls")
	bool bInvertMouseY = true;
#pragma endregion


#pragma region Graphics Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bDisplayMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bScreenResolution = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bVSync = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bFrameRateLimit = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bGamma = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bRayTracing = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bQualityPreset = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bViewDistance = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bAntiAliasingQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bPostProcessingQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bShadowsQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bGlobalIlluminationQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bReflectionsQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bTexturesQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bEffectsQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bFoliageQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bShadingQuality = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Graphics")
	bool bLandscapeQuality = true;
#pragma endregion


#pragma region Accessibility Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Accessibility")
	bool bColorBlindMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enabled Settings|Accessibility")
	bool bColorBlindStrength = true;
#pragma endregion

#pragma endregion


#pragma region Configuration

#pragma region Audio Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration|Audio")
	USoundMix *AudioVolumesSoundMix;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration|Audio")
	TMap<USoundClass *, FAudioVolumeConfig> AudioVolumes;
#pragma endregion


#pragma region Graphics Settings
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration|Graphics")
	TArray<int> StandardFrameRates;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration|Graphics", meta = (ClampMin = "0"))
	FVector2D GammaRange = FVector2D(1.5f, 2.9f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Configuration|Graphics")
	TArray<UQualityPreset *> QualityPresets;
#pragma endregion

#pragma endregion


#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent &PropertyChangedEvent) override;
#endif

	void BeginPlay();


	// Tries to retrieve the AudioVolumeConfig associated to the given ID.
	// @param AudioVolumeID The ID associated to the requested config.
	// @param Config The requested AudioVolumeConfig.
	// @return True if the config has been found, false otherwise.
	UFUNCTION(BlueprintCallable, Category = "Configuration")
	bool GetAudioVolumeConfig(FName AudioVolumeID, FAudioVolumeConfig &Config);

	// Tries to retrieve the SoundClass associated to the given ID.
	// @param AudioVolumeID The ID associated to the requested SoundClass.
	// @return The SoundClass associated to the given ID. Returns nullptr if the ID doesn't exist.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Configuration")
	USoundClass *GetAudioVolumeSoundClass(FName AudioVolumeID);


protected:

	void FilterAudioVolumesIdDuplicates();
	void FilterAudioVolumes();
	void FilterInvalidAudioVolumes();

	void FilterStandardFramerates();
	void FilterQualityPresets();
};