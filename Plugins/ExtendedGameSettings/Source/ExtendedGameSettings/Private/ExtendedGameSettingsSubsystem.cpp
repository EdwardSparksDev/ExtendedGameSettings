// Fill out your copyright notice in the Description page of Project Settings.

#include "ExtendedGameSettingsSubsystem.h"
#include "Editor/EgsLogging.h"
#include "Data/EgsSaveData.h"
#include "Data/EgsControlPanel.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "RHI.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "GeneralProjectSettings.h"
#include "Misc/App.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/Engine.h"


#pragma region Macros
// Macro used to update settings' bindings to the OnApplySettings delegate.
#define UPDATE_ON_APPLY_SETTINGS_DELEGATE(Func, Condition) \
    if (Condition) \
    { \
        OnApplySettings.AddUniqueDynamic(this, Func); \
    } \
    else \
    { \
        OnApplySettings.RemoveDynamic(this, Func); \
    }


// Macro used purely for debugging settings' Getter functions.
#if !UE_BUILD_SHIPPING
#define DEBUG_GETTER_WARNINGS(FuncName, Condition) \
	if (!ControlPanel) \
	{ \
		UE_LOG(ExtendedGameSettings, Warning, TEXT("%s: ControlPanel is invalid. Couldn't check if the setting was enabled."), TEXT(FuncName)); \
	} \
	else if (!(Condition)) \
	{ \
		UE_LOG(ExtendedGameSettings, Warning, TEXT("%s: Setting is disabled, returning an uninitialized value..."), TEXT(FuncName)); \
	}
#endif
#pragma endregion


#pragma region Variables
const FString UExtendedGameSettingsSubsystem::SaveSlotName = TEXT("EgsSettings");
const FString UExtendedGameSettingsSubsystem::ControlPanelPath = TEXT("/ExtendedGameSettings/Data/DA_EgsControlPanel.DA_EgsControlPanel");
#pragma endregion


#pragma region Engine
void UExtendedGameSettingsSubsystem::Initialize(FSubsystemCollectionBase &Collection)
{
	Super::Initialize(Collection);

	InitializeSettings();
}
#pragma endregion


#pragma region Subsystem

#pragma region Initialization
/// <summary>
/// Loads game settings and forcefully applies them for the first time.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeSettings()
{
	InitializeSubsystem();

	if (IsSubsystemInitialized())
	{
		// Load settings and forcefully apply them for the first time.
		ValidateAndTransferSettings(ESettingsTransferMode::SaveToSubsystem);
		ApplySettings(false, true);

		// Prepare to call the PostInitializeSettings() function next frame.
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UExtendedGameSettingsSubsystem::PostInitializeSettings);

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("Settings initialization completed. Waiting for post initialization..."));
	}
	else
	{
		UE_LOG(ExtendedGameSettings, Error, TEXT("Settings initialization failed!"));
#endif
	}
}


/// <summary>
/// Initializes subsystem by loading SaveData and the ControlPanel.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeSubsystem()
{
	// Retrieve SaveData.
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, SaveSlotIndex))
	{
		LoadSettingsFromDisk();
	}
	else
	{
		CreateAndSaveNewSettingsData();
	}

	// Load and initialize ControlPanel.
	ControlPanel = LoadObject<UEgsControlPanel>(nullptr, *ControlPanelPath);
	if (IsValid(ControlPanel))
	{
		ControlPanel->BeginPlay();
	}
}


/// <summary>
/// This function is called one frame after the initialization of the subsystem. 
/// It provides an opportunity to perform any post-initialization tasks that should occur
/// after all other initialization steps have been completed.
/// </summary>
void UExtendedGameSettingsSubsystem::PostInitializeSettings()
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	InitializeAudioVolumesSoundMix();

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("All settings applied!"));
#endif
}


/// <summary>
/// Loads game settings from disk. If the save data is invalid, a new default instance is created and saved.
/// </summary>
void UExtendedGameSettingsSubsystem::LoadSettingsFromDisk()
{
	SaveData = Cast<UEgsSaveData>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, SaveSlotIndex));

	// If the save data is invalid, log the error and create a new save data instance.
	if (!SaveData)
	{
		HandleSaveError(ESaveError::SaveDataReadError);
		CreateAndSaveNewSettingsData();
	}
#if !UE_BUILD_SHIPPING
	else
	{
		UE_LOG(ExtendedGameSettings, Log, TEXT("SaveData successfully loaded from disk!"));
	}
#endif
}


/// <summary>
/// Creates a new instance of game settings save data and writes it to disk. 
/// Handles errors that occur during the creation or saving process.
/// </summary>
void UExtendedGameSettingsSubsystem::CreateAndSaveNewSettingsData()
{
	USaveGame *SaveGame = UGameplayStatics::CreateSaveGameObject(UEgsSaveData::StaticClass());
	SaveData = Cast<UEgsSaveData>(SaveGame);

	// If the save data creation fails, log the error and stop execution.
	if (!SaveData)
	{
		HandleSaveError(ESaveError::SaveDataCreationError);
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("New SaveData instance created, attempting to save..."));
#endif

	SaveSettingsToDisk();
}


/// <summary>
/// Saves the current game settings save data to disk. 
/// Logs an error if the save operation fails or if the save data is invalid.
/// </summary>
void UExtendedGameSettingsSubsystem::SaveSettingsToDisk()
{
	if (SaveData)
	{
		// Attempt to save the data to disk and log an error if it fails.
		if (!UGameplayStatics::SaveGameToSlot(SaveData, SaveSlotName, SaveSlotIndex))
		{
			HandleSaveError(ESaveError::SaveDataWriteError);
		}

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("All settings have been saved!"));
#endif
	}
	else
	{
		// Log an error if the save data is null.
		HandleSaveError(ESaveError::SaveDataStoreError);
	}
}


/// <summary>
/// Validates the loaded save data and transfers game settings from the save data to the subsystem (or the other way around).
/// Logs an error if the save data is invalid.
/// </summary>
/// <param name="TransferMode">Specifies the direction of settings transfer: SaveToSubsystem or SubsystemToSave.</param>
void UExtendedGameSettingsSubsystem::ValidateAndTransferSettings(ESettingsTransferMode TransferMode)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Settings transfer code implementation goes from here
	switch (TransferMode)
	{
	case ESettingsTransferMode::SaveToSubsystem:

		InitializeAudioVolumes();

		// Check required since each user may have a different default screen resolution.
		InitializeScreenResolution();

		// Gamma needs to be applied without passing through SetGamma() (otherwise it will detect changes during initialization).
		InitializeGamma();

		CurrentAudioSettings = SaveData->AudioSettings;
		CurrentGraphicsSettings = SaveData->GraphicsSettings;
		CurrentAccessibilitySettings = SaveData->AccessibilitySettings;

		// Calculate QualityPreset at runtime. Scalability settings need to already be loaded.
		UpdateSelectedQualityPreset(false);
		break;

	case ESettingsTransferMode::SubsystemToSave:
		SaveData->AudioSettings = CurrentAudioSettings;
		SaveData->GraphicsSettings = CurrentGraphicsSettings;
		SaveData->AccessibilitySettings = CurrentAccessibilitySettings;
		break;
	}
}


/// <summary>
/// Checks whether the SaveData object is valid (non-null).
/// Logs a warning if SaveData is invalid.
/// </summary>
/// <returns>True if SaveData is valid, otherwise false.</returns>
bool UExtendedGameSettingsSubsystem::IsSubsystemInitialized() const
{
	if (!SaveData)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Error, TEXT("SaveData is nullptr!"));
#endif
		return false;
	}

	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Error, TEXT("ControlPanel is nullptr!"));
#endif
		return false;
	}

	return true;
}


/// <summary>
/// Handles errors that occur during save data operations by logging error details.
/// This function only logs errors in non-shipping builds.
/// </summary>
/// <param name="ErrorCode">The specific error code representing the type of error encountered.</param>
void UExtendedGameSettingsSubsystem::HandleSaveError(ESaveError ErrorCode)
{
#if !UE_BUILD_SHIPPING

	FString ErrorMessage;

	// Determine the appropriate error message based on the error code.
	switch (ErrorCode)
	{
	case ESaveError::SaveDataReadError:
		ErrorMessage = "LoadSettingsFromDisk(): Save data read error - invalid cast detected!";
		break;

	case ESaveError::SaveDataCreationError:
		ErrorMessage = "CreateAndSaveNewSettingsData(): Save data creation error!";
		break;

	case ESaveError::SaveDataWriteError:
		ErrorMessage = "SaveSettingsToDisk(): Save data failed to save to disk!";
		break;

	case ESaveError::SaveDataStoreError:
		ErrorMessage = "SaveSettingsToDisk(): Attempted to save a null save data pointer!";
		break;
	}

	// Log the error message.
	UE_LOG(ExtendedGameSettings, Error, TEXT("%s"), *ErrorMessage);

#endif
}
#pragma endregion


#pragma region Core Functions
/// <summary>
/// Returns the pointer to the EGSControlPanel.
/// </summary>
UEgsControlPanel *UExtendedGameSettingsSubsystem::GetControlPanel() const
{
	return ControlPanel;
}


/// <summary>
/// Applies all unapplied settings. Optionally auto-saves settings to disk or forcefully applies them.
/// </summary>
/// <param name="bAutoSave">Whether to automatically save settings to disk after applying them.</param>
/// <param name="bForceApply">If true, forces the application of settings even if there are no unapplied settings.</param>
void UExtendedGameSettingsSubsystem::ApplySettings(bool bAutoSave, bool bForceApply)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// If settings aren't forcefully applied and there are no unapplied settings, stop the execution.
	if (!bForceApply && !HasUnappliedSettings())
	{
		return;
	}

	if (bForceApply)
	{
		// Forcefully apply all settings, even if there's no changes.
		ForceApplySettings();
	}
	else
	{
		// Apply all unapplied settings by broadcasting the OnApplySettings, clearing it afterwards.
		OnApplySettings.Broadcast();
		OnApplySettings.Clear();
	}

	// If Unreal's GameUserSettings have changed, apply them.
	if (bGameUserSettingsChanged)
	{
		UGameUserSettings::GetGameUserSettings()->ApplySettings(false);
		bGameUserSettingsChanged = false;

		OnApplyGameUserSettings.Broadcast();
		OnApplyGameUserSettings.Clear();
	}

	// Transfer the updated settings from the subsystem to the save data.
	ValidateAndTransferSettings(ESettingsTransferMode::SubsystemToSave);

	// If auto-save is enabled, save the settings to disk.
	if (bAutoSave)
	{
		SaveSettingsToDisk();
	}
}


/// <summary>
/// Forcefully applies each setting by calling its Apply function.
/// </summary>
void UExtendedGameSettingsSubsystem::ForceApplySettings()
{
	// Audio Settings.
	ApplyMuteOnFocusLoss();

	// Graphics Settings.
	ApplyDisplayMode();
	ApplyScreenResolution();
	ApplyVSync();
	ApplyFrameRateLimit();
	ApplyGamma();

	ApplyRayTracing();

	ApplyViewDistance();
	ApplyAntiAliasingQuality();
	ApplyPostProcessingQuality();
	ApplyShadowsQuality();
	ApplyGlobalIlluminationQuality();
	ApplyReflectionsQuality();
	ApplyTexturesQuality();
	ApplyEffectsQuality();
	ApplyFoliageQuality();
	ApplyShadingQuality();
	ApplyLandscapeQuality();

	// Accessibility Settings.
	ApplyColorBlindMode();
	ApplyColorBlindStrength();
}


/// <summary>
/// Checks if there are any unapplied settings by inspecting the OnApplySettings.
/// </summary>
/// <returns>True if there are unapplied settings, false otherwise.</returns>
bool UExtendedGameSettingsSubsystem::HasUnappliedSettings() const
{
	return OnApplySettings.IsBound();
}


/// <summary>
/// Restores unapplied settings to their applied value.
/// </summary>
void UExtendedGameSettingsSubsystem::DiscardChanges()
{
	DiscardAudioChanges();
	DiscardGraphicsChanges();
	DiscardAccessibilityChanges();

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("All settings changes have been discarded."));
#endif
}


/// <summary>
/// Restores unapplied audio settings to their applied value.
/// </summary>
void UExtendedGameSettingsSubsystem::DiscardAudioChanges()
{
	// Discard AudioVolumes by reloading all previous values from save.
	TMap<FName, float> &SavedAudioVolumes = SaveData->AudioSettings.AudioVolumesValues;
	for (TPair<FName, float> Pair : SavedAudioVolumes)
	{
		SetAudioVolume(Pair.Key, Pair.Value);
	}

	SetMuteOnFocusLoss(SaveData->AudioSettings.bMuteOnFocusLoss);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("All audio settings changes have been discarded."));
#endif
}


/// <summary>
/// Restores unapplied graphics settings to their applied value.
/// </summary>
void UExtendedGameSettingsSubsystem::DiscardGraphicsChanges()
{
	SetDisplayMode(SaveData->GraphicsSettings.DisplayMode);
	SetScreenResolution(SaveData->GraphicsSettings.ScreenResolution);
	SetVSync(SaveData->GraphicsSettings.bVSync);
	SetFrameRateLimit(SaveData->GraphicsSettings.FrameRateLimit);
	SetGamma(SaveData->GraphicsSettings.Gamma);

	SetRayTracing(SaveData->GraphicsSettings.bRayTracing);

	SetViewDistance(SaveData->GraphicsSettings.ViewDistance);
	SetAntiAliasingQuality(SaveData->GraphicsSettings.AntiAliasingQuality);
	SetPostProcessingQuality(SaveData->GraphicsSettings.PostProcessingQuality);
	SetShadowsQuality(SaveData->GraphicsSettings.ShadowsQuality);
	SetGlobalIlluminationQuality(SaveData->GraphicsSettings.GlobalIlluminationQuality);
	SetReflectionsQuality(SaveData->GraphicsSettings.ReflectionsQuality);
	SetTexturesQuality(SaveData->GraphicsSettings.TexturesQuality);
	SetEffectsQuality(SaveData->GraphicsSettings.EffectsQuality);
	SetFoliageQuality(SaveData->GraphicsSettings.FoliageQuality);
	SetShadingQuality(SaveData->GraphicsSettings.ShadingQuality);
	SetLandscapeQuality(SaveData->GraphicsSettings.LandscapeQuality);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("All graphics settings changes have been discarded."));
#endif
}


/// <summary>
/// Restores unapplied graphics settings to their applied value.
/// </summary>
void UExtendedGameSettingsSubsystem::DiscardAccessibilityChanges()
{
	SetColorBlindMode(SaveData->AccessibilitySettings.ColorBlindMode);
	SetColorBlindStrength(SaveData->AccessibilitySettings.ColorBlindStrength);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("All accessibility settings changes have been discarded."));
#endif
}


/// <summary>
/// Restores all default settings values without applying them.
/// </summary>
void UExtendedGameSettingsSubsystem::RestoreDefaults()
{
	RestoreAudioDefaults();
	RestoreGraphicsDefaults();
	RestoreAccessibilityDefaults();
}


/// <summary>
/// Restores audio default settings values without applying them.
/// </summary>
void UExtendedGameSettingsSubsystem::RestoreAudioDefaults()
{
	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING

		UE_LOG(ExtendedGameSettings, Error, TEXT("RestoreAudioDefaults(): attempted to access ControlPanel while pointer is nullptr!"));
#endif
		return;
	}

	FEgsAudioSettings DefaultAudioSettings;

	// Restore AudioVolumes from the ControlPanel.
	TMap<USoundClass *, FAudioVolumeConfig> &AudioVolumes = ControlPanel->AudioVolumes;
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : AudioVolumes)
	{
		SetAudioVolume(Pair.Value.AudioVolumeID, Pair.Value.BaseVolume);
	}

	SetMuteOnFocusLoss(DefaultAudioSettings.bMuteOnFocusLoss);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Restored audio defaults."));
#endif
}


/// <summary>
/// Restores graphics default settings values without applying them.
/// </summary>
void UExtendedGameSettingsSubsystem::RestoreGraphicsDefaults()
{
	FEgsGraphicsSettings DefaultGraphicsSettings;

	SetDisplayMode(DefaultGraphicsSettings.DisplayMode);

	DefaultGraphicsSettings.ScreenResolution = UGameUserSettings::GetGameUserSettings()->GetDesktopResolution();
	SetScreenResolution(DefaultGraphicsSettings.ScreenResolution);

	SetVSync(DefaultGraphicsSettings.bVSync);
	SetFrameRateLimit(DefaultGraphicsSettings.FrameRateLimit);
	SetGamma(DefaultGraphicsSettings.Gamma);

	SetRayTracing(DefaultGraphicsSettings.bRayTracing);

	SetViewDistance(DefaultGraphicsSettings.ViewDistance);
	SetAntiAliasingQuality(DefaultGraphicsSettings.AntiAliasingQuality);
	SetPostProcessingQuality(DefaultGraphicsSettings.PostProcessingQuality);
	SetShadowsQuality(DefaultGraphicsSettings.ShadowsQuality);
	SetGlobalIlluminationQuality(DefaultGraphicsSettings.GlobalIlluminationQuality);
	SetReflectionsQuality(DefaultGraphicsSettings.ReflectionsQuality);
	SetTexturesQuality(DefaultGraphicsSettings.TexturesQuality);
	SetEffectsQuality(DefaultGraphicsSettings.EffectsQuality);
	SetFoliageQuality(DefaultGraphicsSettings.FoliageQuality);
	SetShadingQuality(DefaultGraphicsSettings.ShadingQuality);
	SetLandscapeQuality(DefaultGraphicsSettings.LandscapeQuality);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Restored graphics defaults."));
#endif
}


/// <summary>
/// Restores accessibility default settings values without applying them.
/// </summary>
void UExtendedGameSettingsSubsystem::RestoreAccessibilityDefaults()
{
	FEgsAccessibilitySettings DefaultAccessibilitySettings;

	SetColorBlindMode(DefaultAccessibilitySettings.ColorBlindMode);
	SetColorBlindStrength(DefaultAccessibilitySettings.ColorBlindStrength);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Restored accessibility defaults."));
#endif
}
#pragma endregion

#pragma endregion


#pragma region Audio Settings

#pragma region Audio Volumes
/// <summary>
/// Initializes AudioVolumes by loading the ones stored on disk and comparing them with the ones in the ControlPanel.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeAudioVolumes()
{
	// The sole caller of this function (ValidateAndTransferSettings()) already has all necessary subsystem initialization checks.

	if (!ControlPanel->bAudioVolumes)
	{
		return;
	}

	TMap<FName, float> ActiveAudioVolumes;

	// Filter saved AudioVolumes values that are not set up in the ControlPanel.
	TMap<FName, float> &SavedAudioVolumesValues = SaveData->AudioSettings.AudioVolumesValues;
	FAudioVolumeConfig AudioVolumeConfig;
	for (TPair<FName, float> &Pair : SavedAudioVolumesValues)
	{
		if (ControlPanel->GetAudioVolumeConfig(Pair.Key, AudioVolumeConfig))
		{
			// Clamp volumes in their allowed range.
			ActiveAudioVolumes.Add(TPair<FName, float>(Pair.Key,
				FMath::Clamp(Pair.Value, AudioVolumeConfig.VolumeRange.X, AudioVolumeConfig.VolumeRange.Y)));
		}
	}

	// Add all remaining new ControlPanel AudioVolumes.
	TMap<USoundClass *, FAudioVolumeConfig> &ControlPanelAudioVolumes = ControlPanel->AudioVolumes;
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : ControlPanelAudioVolumes)
	{
		if (!ActiveAudioVolumes.Contains(Pair.Value.AudioVolumeID))
		{
			ActiveAudioVolumes.Add(TPair<FName, float>(Pair.Value.AudioVolumeID, Pair.Value.BaseVolume));
		}
	}

	SaveData->AudioSettings.AudioVolumesValues = ActiveAudioVolumes;
}


/// <summary>
/// Initializes the AudioVolumesSoundMix by pushing it and applying all the AudioVolumes SoundClasses overrides to it.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeAudioVolumesSoundMix()
{
	USoundMix *AudioVolumesSoundMix = ControlPanel->AudioVolumesSoundMix;
	if (AudioVolumesSoundMix)
	{
		// Push the sound mix into the stack.
		UGameplayStatics::PushSoundMixModifier(this, AudioVolumesSoundMix);

		// Apply all sound classes volumes values to the sound mix.
		for (TPair<FName, float> Pair : CurrentAudioSettings.AudioVolumesValues)
		{
#if !UE_BUILD_SHIPPING
			UE_LOG(ExtendedGameSettings, Log, TEXT("Applying AudioVolume (%s): %f..."), *Pair.Key.ToString(), Pair.Value);
#endif

			USoundClass *SoundClass = ControlPanel->GetAudioVolumeSoundClass(Pair.Key);
			UGameplayStatics::SetSoundMixClassOverride(this, AudioVolumesSoundMix, SoundClass, Pair.Value);
		}
	}
}


/// <summary>
/// Retrieves the current specified AudioVolume value associated to the given ID.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <param name = "AudioVolumeID">The ID associated to the requested value.</param>
/// <returns>The specified AudioVolume current volume. Returns -1 if the ID doesn't exist.</returns>
float UExtendedGameSettingsSubsystem::GetAudioVolume(FName AudioVolumeID) const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetAudioVolume()", ControlPanel->bAudioVolumes);
#endif

	const float *AudioVolumeValue = CurrentAudioSettings.AudioVolumesValues.Find(AudioVolumeID);
	return AudioVolumeValue ? *AudioVolumeValue : -1.f;
}


/// <summary>
/// Sets a new AudioVolume value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// By setting the volume, the changes immediately take place, but are not fully applied (you can still discard them).
/// </summary>
/// <param name="AudioVolumeID">The ID associated to the value to be modified.</param>
/// <param name="Value">The new volume to be set.</param>
void UExtendedGameSettingsSubsystem::SetAudioVolume(FName AudioVolumeID, float Value)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set AudioVolume if setting is disabled.
	if (!ControlPanel->bAudioVolumes)
	{
		return;
	}

	// Avoid setting a value to an AudioVolumeID that doesn't exist or that has already been set.
	float *AudioVolumeValue = CurrentAudioSettings.AudioVolumesValues.Find(AudioVolumeID);

	if (!AudioVolumeValue || *AudioVolumeValue == Value)
	{
		return;
	}

	// Check if the SoundClass associated with the given AudioVolumeID exists.
	USoundClass *AudioVolumeSoundClass = ControlPanel->GetAudioVolumeSoundClass(AudioVolumeID);
	if (!AudioVolumeSoundClass)
	{
		return;
	}

	// Update the AudioVolume value, apply the volume override and send the notify.
	*AudioVolumeValue = FMath::Clamp(Value, 0, FLT_MAX);
	UGameplayStatics::SetSoundMixClassOverride(this, ControlPanel->AudioVolumesSoundMix, AudioVolumeSoundClass, *AudioVolumeValue, 1.f, 0.f);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set AudioVolume (%s): %f."), *AudioVolumeID.ToString(), *AudioVolumeValue);
#endif

	OnAudioVolumeChanged.Broadcast(AudioVolumeID, Value);

	// Update ApplyAudioVolumes() function binding to the OnApplySettings delegate.
	float *SavedAudioVolumeValue = SaveData->AudioSettings.AudioVolumesValues.Find(AudioVolumeID);
	if (SavedAudioVolumeValue)
	{
		bool bSubscribe = *AudioVolumeValue != *SavedAudioVolumeValue;
		UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyAudioVolumes, bSubscribe);

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyAudioVolumes() %s the OnApplySettings."),
			(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
	}
}


/// <summary>
/// AudioVolumes don't get applied, but only changed, and this function is only required by the OnApplySettings delegate to track 
/// if any of the AudioVolumes have unapplied changes to discard them if needed.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyAudioVolumes()
{
	// Don't apply AudioVolumes if setting is disabled.
	if (!ControlPanel->bAudioVolumes)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying AudioVolumes..."));
#endif
}
#pragma endregion


#pragma region Mute On Focus Loss
/// <summary>
/// Retrieves the current MuteOnFocusLoss setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored MuteOnFocusLoss value.</returns>
bool UExtendedGameSettingsSubsystem::GetMuteOnFocusLoss() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetMuteOnFocusLoss()", ControlPanel->bMuteOnFocusLoss);
#endif

	return CurrentAudioSettings.bMuteOnFocusLoss;
}


/// <summary>
/// Sets a new MuteOnFocusLoss value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="bEnable">Whether to enable or disable MuteOnFocusLoss.</param>
void UExtendedGameSettingsSubsystem::SetMuteOnFocusLoss(bool bEnable)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set MuteOnFocusLoss if setting is disabled.
	if (!ControlPanel->bMuteOnFocusLoss)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentAudioSettings.bMuteOnFocusLoss == bEnable)
	{
		return;
	}

	// Update the CurrentAudioSettings and send the notify.
	CurrentAudioSettings.bMuteOnFocusLoss = bEnable;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set MuteOnFocusLoss: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnMuteOnFocusLossChanged.Broadcast(bEnable);

	// Update ApplyMuteOnFocusLoss() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentAudioSettings.bMuteOnFocusLoss != SaveData->AudioSettings.bMuteOnFocusLoss;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyMuteOnFocusLoss, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyMuteOnFocusLoss() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Enables/disables MuteOnFocusLoss in the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyMuteOnFocusLoss()
{
	// Don't apply DisplayMuteOnFocusLoss if setting is disabled.
	if (!ControlPanel->bMuteOnFocusLoss)
	{
		return;
	}

	FApp::SetUnfocusedVolumeMultiplier(CurrentAudioSettings.bMuteOnFocusLoss ? 0.0f : 1.0f);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying MuteOnFocusLoss: %s..."), CurrentAudioSettings.bMuteOnFocusLoss ?
		TEXT("true") : TEXT("false"));
#endif

	OnMuteOnFocusLossApplied.Broadcast(CurrentAudioSettings.bMuteOnFocusLoss);
}
#pragma endregion

#pragma endregion


#pragma region Graphics Settings

#pragma region Display Mode
/// <summary>
/// Retrieves the current DisplayMode setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The current stored DisplayMode value.</returns>
EDisplayMode UExtendedGameSettingsSubsystem::GetDisplayMode() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetDisplayMode()", ControlPanel->bDisplayMode);
#endif

	return CurrentGraphicsSettings.DisplayMode;
}


/// <summary>
/// Sets a new DisplayMode value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewDisplayMode">The new DisplayMode value to set.</param>
void UExtendedGameSettingsSubsystem::SetDisplayMode(EDisplayMode NewDisplayMode)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set DisplayMode if setting is disabled.
	if (!ControlPanel->bDisplayMode)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.DisplayMode == NewDisplayMode)
	{
		return;
	}

	// Set ScreenResolution to desktop resolution when switching to BorderlessWindow.
	if (NewDisplayMode == EDisplayMode::Borderless_Window)
	{
		SetScreenResolution(UGameUserSettings::GetGameUserSettings()->GetDesktopResolution());
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.DisplayMode = NewDisplayMode;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set DisplayMode: %s."), *UEnum::GetValueAsString(NewDisplayMode));
#endif

	OnDisplayModeChanged.Broadcast(NewDisplayMode);

	// Update ApplyDisplayMode() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.DisplayMode != SaveData->GraphicsSettings.DisplayMode;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyDisplayMode, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyDisplayMode() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Applies current DisplayMode to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyDisplayMode()
{
	// Don't apply DisplayMode if setting is disabled.
	if (!ControlPanel->bDisplayMode)
	{
		return;
	}

	EDisplayMode DisplayMode = CurrentGraphicsSettings.DisplayMode;

	switch (DisplayMode)
	{
	case EDisplayMode::Fullscreen:
		UGameUserSettings::GetGameUserSettings()->SetFullscreenMode(EWindowMode::Fullscreen);
		break;

	case EDisplayMode::Borderless_Window:
		UGameUserSettings::GetGameUserSettings()->SetFullscreenMode(EWindowMode::WindowedFullscreen);
		break;

	case EDisplayMode::Windowed:
		UGameUserSettings::GetGameUserSettings()->SetFullscreenMode(EWindowMode::Windowed);
		break;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying DisplayMode: %s..."), *UEnum::GetValueAsString(DisplayMode));
#endif

	// Notify OnDisplayModeApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyDisplayMode);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnDisplayModeApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyDisplayMode()
{
	OnDisplayModeApplied.Broadcast(CurrentGraphicsSettings.DisplayMode);
}
#pragma endregion


#pragma region Screen Resolution
/// <summary>
/// Initializes the selected ScreenResolution for the game.
/// This function checks if the saved ScreenResolution is supported. If it is unsupported or invalid, 
/// the resolution is reset to the system's desktop resolution.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeScreenResolution()
{
	// The sole caller of this function (ValidateAndTransferSettings()) already has all necessary subsystem initialization checks.

	// Don't initialize ScreenResolution if setting is disabled.
	if (!ControlPanel->bScreenResolution)
	{
		return;
	}

	TArray<FIntPoint> SupportedResolutions;
	if (UKismetSystemLibrary::GetSupportedFullscreenResolutions(SupportedResolutions))
	{
		// If the saved screen resolution is supported, nothing needs to be done.
		if (SupportedResolutions.Contains(SaveData->GraphicsSettings.ScreenResolution))
		{
			return;
		}
	}

	// Set the screen resolution to the desktop resolution to be safe.
	SaveData->GraphicsSettings.ScreenResolution = UGameUserSettings::GetGameUserSettings()->GetDesktopResolution();
}


/// <summary>
/// Retrieves the current ScreenResolution setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ScreenResolution value.</returns>
FIntPoint UExtendedGameSettingsSubsystem::GetScreenResolution() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetScreenResolution()", ControlPanel->bScreenResolution);
#endif

	return CurrentGraphicsSettings.ScreenResolution;
}


/// <summary>
/// Sets a new ScreenResolution value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// WARNING: ScreenResolution can't be changed while DisplayMode is in BorderlessWindow mode.
/// </summary>
/// <param name="NewScreenResolution">The new ScreenResolution value to set.</param>
bool UExtendedGameSettingsSubsystem::SetScreenResolution(FIntPoint NewScreenResolution)
{
	if (!IsSubsystemInitialized())
	{
		return false;
	}

	// Don't set ScreenResolution if setting is disabled.
	if (!ControlPanel->bScreenResolution)
	{
		return false;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.ScreenResolution == NewScreenResolution)
	{
		return false;
	}

	// Resolution can't be changed while DisplayMode is using the desktop resolution.
	if (CurrentGraphicsSettings.DisplayMode == EDisplayMode::Borderless_Window)
	{
		return false;
	}

	// Attempt to retrieve all supported resolutions.
	TArray<FIntPoint> SupportedResolutions;
	if (UKismetSystemLibrary::GetSupportedFullscreenResolutions(SupportedResolutions))
	{
		// Apply the NewScreenResolution only if it's between the supported ones.
		if (SupportedResolutions.Contains(NewScreenResolution))
		{
			CurrentGraphicsSettings.ScreenResolution = NewScreenResolution;

#if !UE_BUILD_SHIPPING
			UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ScreenResolution: %dx%d."),
				NewScreenResolution.X, NewScreenResolution.Y);
#endif

			OnScreenResolutionChanged.Broadcast(NewScreenResolution.X, NewScreenResolution.Y);

			// Update ApplyScreenResolution() function binding to the OnApplySettings delegate.
			bool bSubscribe = CurrentGraphicsSettings.ScreenResolution != SaveData->GraphicsSettings.ScreenResolution;
			UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyScreenResolution, bSubscribe);

#if !UE_BUILD_SHIPPING
			UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyScreenResolution() %s the OnApplySettings."),
				(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

			return true;
		}
	}

	return false;
}


/// <summary>
/// Applies current ScreenResolution to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyScreenResolution()
{
	// Don't apply ScreenResolution if setting is disabled.
	if (!ControlPanel->bScreenResolution)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetScreenResolution(CurrentGraphicsSettings.ScreenResolution);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ScreenResolution: %dx%d..."),
		CurrentGraphicsSettings.ScreenResolution.X, CurrentGraphicsSettings.ScreenResolution.Y);
#endif

	// Notify OnScreenResolutionApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyScreenResolution);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnScreenResolutionApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyScreenResolution()
{
	OnScreenResolutionApplied.Broadcast(CurrentGraphicsSettings.ScreenResolution.X, CurrentGraphicsSettings.ScreenResolution.Y);
}
#pragma endregion


#pragma region VSync
/// <summary>
/// Retrieves the current VSync setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored VSync value.</returns>
bool UExtendedGameSettingsSubsystem::GetVSync() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetVSync()", ControlPanel->bVSync);
#endif

	return CurrentGraphicsSettings.bVSync;
}


/// <summary>
/// Sets a new VSync value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="bEnable">Whether to enable or disable VSync.</param>
void UExtendedGameSettingsSubsystem::SetVSync(bool bEnable)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set VSync if setting is disabled.
	if (!ControlPanel->bVSync)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.bVSync == bEnable)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.bVSync = bEnable;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set VSync: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnVSyncChanged.Broadcast(bEnable);

	// Update ApplyVSync() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.bVSync != SaveData->GraphicsSettings.bVSync;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyVSync, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyVSync() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Enables/disables VSync in the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyVSync()
{
	// Don't apply VSync if setting is disabled.
	if (!ControlPanel->bVSync)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetVSyncEnabled(CurrentGraphicsSettings.bVSync);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying VSync: %s..."), CurrentGraphicsSettings.bVSync ? TEXT("true") : TEXT("false"));
#endif

	// Notify OnVSyncApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyVSync);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnVSyncApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyVSync()
{
	OnVSyncApplied.Broadcast(CurrentGraphicsSettings.bVSync);
}
#pragma endregion


#pragma region Frame Rate Limit
/// <summary>
/// Retrieves the current FrameRateLimit setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored FrameRateLimit value.</returns>
int UExtendedGameSettingsSubsystem::GetFrameRateLimit() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetFrameRateLimit()", ControlPanel->bFrameRateLimit);
#endif

	return CurrentGraphicsSettings.FrameRateLimit;
}


/// <summary>
/// Sets a new FrameRateLimit value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewFrameRateLimit">The new FrameRateLimit value to set.</param>
void UExtendedGameSettingsSubsystem::SetFrameRateLimit(int NewFrameRateLimit)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set FrameRateLimit if setting is disabled.
	if (!ControlPanel->bFrameRateLimit)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.FrameRateLimit == NewFrameRateLimit)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.FrameRateLimit = NewFrameRateLimit;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set FrameRateLimit: %d."), NewFrameRateLimit);
#endif

	OnFrameRateLimitChanged.Broadcast(NewFrameRateLimit);

	// Update ApplyFrameRateLimit() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.FrameRateLimit != SaveData->GraphicsSettings.FrameRateLimit;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyFrameRateLimit, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyFrameRateLimit() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Applies current FrameRateLimit to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyFrameRateLimit()
{
	// Don't apply FrameRateLimit if setting is disabled.
	if (!ControlPanel->bFrameRateLimit)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetFrameRateLimit(static_cast<float>(CurrentGraphicsSettings.FrameRateLimit));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying FrameRateLimit: %d..."), CurrentGraphicsSettings.FrameRateLimit);
#endif

	// Notify OnFrameRateLimitApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyFrameRateLimit);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnFrameRateLimitApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyFrameRateLimit()
{
	OnFrameRateLimitApplied.Broadcast(CurrentGraphicsSettings.FrameRateLimit);
}
#pragma endregion


#pragma region Gamma
/// <summary>
/// Initializes Gamma by initialy applying its saved value without triggering settings changes/notifies.
/// </summary>
void UExtendedGameSettingsSubsystem::InitializeGamma()
{
	// The sole caller of this function (ValidateAndTransferSettings()) already has all necessary subsystem initialization checks.

	if (!ControlPanel->bGamma)
	{
		return;
	}

	if (GEngine)
	{
		GEngine->DisplayGamma = SaveData->GraphicsSettings.Gamma;
	}
}


/// <summary>
/// Retrieves the current Gamma setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored Gamma value.</returns>
float UExtendedGameSettingsSubsystem::GetGamma() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetGamma()", ControlPanel->bGamma);
#endif

	return CurrentGraphicsSettings.Gamma;
}


/// <summary>
/// Sets a new Gamma value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="Value">The new Gamma value to set.</param>
void UExtendedGameSettingsSubsystem::SetGamma(float Value)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set Gamma if setting is disabled.
	if (!ControlPanel->bGamma)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.Gamma == Value)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.Gamma = Value;
	if (GEngine)
	{
		GEngine->DisplayGamma = Value;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set Gamma: %f."), Value);
#endif

	OnGammaChanged.Broadcast(Value);

	// Update ApplyGamma() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.Gamma != SaveData->GraphicsSettings.Gamma;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyGamma, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyGamma() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Gamma values get immediately applied in the SetGamma() function. This function is simply needed by the subsystem to detect unapplied changes.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyGamma()
{
	// Don't apply Gamma if setting is disabled.
	if (!ControlPanel->bGamma)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying Gamma: %f..."), CurrentGraphicsSettings.Gamma);
#endif
}
#pragma endregion


#pragma region Ray Tracing
/// <summary>
/// Retrieves the current RayTracing setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored RayTracing value.</returns>
bool UExtendedGameSettingsSubsystem::GetRayTracing() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetRayTracing()", ControlPanel->bRayTracing);
#endif

	return CurrentGraphicsSettings.bRayTracing;
}


/// <summary>
/// Sets a new RayTracing value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="bEnable">Whether to enable or disable RayTracing.</param>
void UExtendedGameSettingsSubsystem::SetRayTracing(bool bEnable)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set RayTracing if setting is disabled or unsupported.
	if (!IsRayTracingSupported() || !ControlPanel->bRayTracing)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.bRayTracing == bEnable)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.bRayTracing = bEnable;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set RayTracing: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnRayTracingChanged.Broadcast(bEnable);

	// Update ApplyRayTracing() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.bRayTracing != SaveData->GraphicsSettings.bRayTracing;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyRayTracing, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyRayTracing() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Returns whether or not RayTracing is supported by the system.
/// </summary>
/// <returns>True if RayTracing is supported by the system. False otherwise.</returns>
bool UExtendedGameSettingsSubsystem::IsRayTracingSupported() const
{
	return GRHISupportsRayTracing;
}


/// <summary>
/// Enables/disables RayTracing in the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyRayTracing()
{
	// Don't apply RayTracing if setting is disabled or unsupported.
	if (!IsRayTracingSupported() || !ControlPanel->bRayTracing)
	{
		return;
	}

	bool bRayTracing = CurrentGraphicsSettings.bRayTracing;
	UWorld *World = GetWorld();

	if (World)
	{
		// Calculate RayTracing console commands and run them as console commands.
		const FString RayTracingEffectsCommand = FString::Printf(TEXT("r.RayTracing.ForceAllRayTracingEffects %d"), bRayTracing ? -1 : 0);
		const FString LumenRayTracingCommand = FString::Printf(TEXT("r.Lumen.HardwareRayTracing %d"), bRayTracing ? 1 : 0);

		UKismetSystemLibrary::ExecuteConsoleCommand(World, RayTracingEffectsCommand);
		UKismetSystemLibrary::ExecuteConsoleCommand(World, LumenRayTracingCommand);

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("Applying RayTracing: %s..."), bRayTracing ? TEXT("true") : TEXT("false"));
#endif

		// Notify OnRayTracingApplied.
		OnRayTracingApplied.Broadcast(bRayTracing);
	}
#if !UE_BUILD_SHIPPING
	else
	{
		UE_LOG(ExtendedGameSettings, Error, TEXT("RayTracing failed to apply!"));
	}
#endif
}
#pragma endregion


#pragma region Quality Preset
/// <summary>
/// Determines whether the specified index is a valid QualityPreset index.
/// Ensures the ControlPanel is not null and verifies if the index exists within the available QualityPresets.
/// </summary>
/// <param name="Index">The index of the QualityPreset to validate.</param>
/// <returns>True if the index is valid; false otherwhise.</returns>
bool UExtendedGameSettingsSubsystem::IsValidQualityPresetIndex(int Index) const
{
	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Error, TEXT("IsValidQualityPresetIndex(): attempted to access ControlPanel while pointer is nullptr!"));
#endif
		return false;
	}

	return Index == -1 || (!ControlPanel->QualityPresets.IsEmpty() && IsValid(ControlPanel->QualityPresets[Index])
		&& ControlPanel->QualityPresets.IsValidIndex(Index));
}


/// <summary>
/// Tries to retrieve the currently active QualityPreset index.
/// Validates the index before returning it. If the index is invalid, returns -1.
/// </summary>
/// <returns>The index of the current QualityPreset. If no preset has been selected or is invalid it returns -1.</returns>
int UExtendedGameSettingsSubsystem::GetQualityPreset() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetQualityPreset()", ControlPanel->bQualityPreset);
#endif

	if (IsValidQualityPresetIndex(CurrentQualityPreset))
	{
		return CurrentQualityPreset;
	}

	return -1;
}


/// <summary>
/// Tries to set the QualityPreset at the specified index. 
/// The specified index must be of a valid QualityPreset setup in the ControlPanel.
/// </summary>
/// <param name="Index">The index of the QualityPreset to set.</param>
/// <returns>True if the preset was successfully set; false otherwise.</returns>
bool UExtendedGameSettingsSubsystem::SetQualityPreset(int Index)
{
	// Don't set QualityPreset if setting is disabled.
	if (!ControlPanel->bQualityPreset)
	{
		return false;
	}

	if (IsValidQualityPresetIndex(Index) && CurrentQualityPreset != Index)
	{
		// Update QualityPreset.
		CurrentQualityPreset = Index;

		if (Index >= 0)
		{
			ControlPanel->QualityPresets[Index]->ApplyQualityPreset(this);
		}

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set QualityPreset: %d."), Index);
#endif

		OnQualityPresetChanged.Broadcast(Index);

		return true;
	}

	return false;
}


/// <summary>
/// Returns the all available QualityPresets setup in the ControlPanel.
/// If the ControlPanel is invalid it doesn't do anything.
/// </summary>
/// <returns>Reference to all available QualityPresets</returns>
void UExtendedGameSettingsSubsystem::GetAvailableQualityPresets(TArray<UQualityPreset *> &Presets)
{
	if (ControlPanel)
	{
		Presets = ControlPanel->QualityPresets;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Error, TEXT("GetAvailableQualityPresets(): attempted to access ControlPanel while pointer is nullptr!"));
#endif
}


/// <summary>
/// Updates the selected QualityPreset based on other settings changes.
/// </summary>
/// <param name="bSendNotify">Whether or not the OnQualityPresetChanged delegate needs to be called on successful setting update.</param>
void UExtendedGameSettingsSubsystem::UpdateSelectedQualityPreset(bool bSendNotify)
{
	// No initialization checks are needed since all function callers already have them.

	// Don't update QualityPreset if setting is disabled.
	if (!ControlPanel->bQualityPreset)
	{
		return;
	}

	// Only update if there's available quality presets.
	TArray<UQualityPreset *> &AvailableQualityPresets = ControlPanel->QualityPresets;
	if (AvailableQualityPresets.IsEmpty())
	{
		return;
	}

	// Check if there's a matching quality preset.
	int ActiveQualityPresetIndex = -1;
	for (int Index = 0; Index < AvailableQualityPresets.Num(); Index++)
	{
		if (IsValid(AvailableQualityPresets[Index]) && AvailableQualityPresets[Index]->IsActiveQualityPreset(this))
		{
			ActiveQualityPresetIndex = Index;
			break;
		}
	}

	// Update selected QualityPreset.
	if (CurrentQualityPreset != ActiveQualityPresetIndex)
	{
		CurrentQualityPreset = ActiveQualityPresetIndex;

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully updated QualityPreset: %d."), ActiveQualityPresetIndex);
#endif

		if (bSendNotify)
		{
			OnQualityPresetChanged.Broadcast(ActiveQualityPresetIndex);
		}
	}
}
#pragma endregion


#pragma region View Distance
/// <summary>
/// Retrieves the current ViewDistance setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ViewDistance value.</returns>
EViewDistanceMode UExtendedGameSettingsSubsystem::GetViewDistance() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetViewDistance()", ControlPanel->bViewDistance);
#endif

	return CurrentGraphicsSettings.ViewDistance;
}


/// <summary>
/// Sets a new ViewDistance value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewViewDistance">The new ViewDistance value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetViewDistance(EViewDistanceMode NewViewDistance, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ViewDistance if setting is disabled.
	if (!ControlPanel->bViewDistance)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.ViewDistance == NewViewDistance)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.ViewDistance = NewViewDistance;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ViewDistance: %s."), *UEnum::GetValueAsString(NewViewDistance));
#endif

	OnViewDistanceChanged.Broadcast(NewViewDistance);

	// Update ApplyViewDistance() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ViewDistance != SaveData->GraphicsSettings.ViewDistance;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyViewDistance, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyViewDistance() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current ViewDistance range to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyViewDistance()
{
	// Don't apply ViewDistance if setting is disabled.
	if (!ControlPanel->bViewDistance)
	{
		return;
	}

	EViewDistanceMode ViewDistance = CurrentGraphicsSettings.ViewDistance;
	UGameUserSettings::GetGameUserSettings()->SetViewDistanceQuality(static_cast<int>(ViewDistance));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ViewDistance: %s..."), *UEnum::GetValueAsString(ViewDistance));
#endif

	// Notify OnViewDistanceApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyViewDistance);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnViewDistanceApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyViewDistance()
{
	OnViewDistanceApplied.Broadcast(CurrentGraphicsSettings.ViewDistance);
}
#pragma endregion


#pragma region Anti-Aliasing Quality
/// <summary>
/// Retrieves the current AntiAliasingQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored AntiAliasingQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetAntiAliasingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetAntiAliasingQuality()", ControlPanel->bAntiAliasingQuality);
#endif

	return CurrentGraphicsSettings.AntiAliasingQuality;
}


/// <summary>
/// Sets a new AntiAliasingQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewAntiAliasingQuality">The new AntiAliasingQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetAntiAliasingQuality(EEngineScalabilityMode NewAntiAliasingQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set AntiAliasingQuality if setting is disabled.
	if (!ControlPanel->bAntiAliasingQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.AntiAliasingQuality == NewAntiAliasingQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.AntiAliasingQuality = NewAntiAliasingQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set AntiAliasingQuality: %s."), *UEnum::GetValueAsString(NewAntiAliasingQuality));
#endif

	OnAntiAliasingQualityChanged.Broadcast(NewAntiAliasingQuality);

	// Update ApplyAntiAliasingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.AntiAliasingQuality != SaveData->GraphicsSettings.AntiAliasingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyAntiAliasingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyAntiAliasingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current AntiAliasingQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyAntiAliasingQuality()
{
	// Don't apply AntiAliasingQuality if setting is disabled.
	if (!ControlPanel->bAntiAliasingQuality)
	{
		return;
	}

	EEngineScalabilityMode AntiAliasingQuality = CurrentGraphicsSettings.AntiAliasingQuality;
	UGameUserSettings::GetGameUserSettings()->SetAntiAliasingQuality(static_cast<int>(AntiAliasingQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying AntiAliasingQuality: %s..."), *UEnum::GetValueAsString(AntiAliasingQuality));
#endif

	// Notify OnAntiAliasingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyAntiAliasingQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnAntiAliasingQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyAntiAliasingQuality()
{
	OnAntiAliasingQualityApplied.Broadcast(CurrentGraphicsSettings.AntiAliasingQuality);
}
#pragma endregion


#pragma region Post Processing Quality
/// <summary>
/// Retrieves the current PostProcessingQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored PostProcessingQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetPostProcessingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetPostProcessingQuality()", ControlPanel->bPostProcessingQuality);
#endif

	return CurrentGraphicsSettings.PostProcessingQuality;
}


/// <summary>
/// Sets a new PostProcessingQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewPostProcessingQuality">The new PostProcessingQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetPostProcessingQuality(EEngineScalabilityMode NewPostProcessingQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set PostProcessingQuality if setting is disabled.
	if (!ControlPanel->bPostProcessingQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.PostProcessingQuality == NewPostProcessingQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.PostProcessingQuality = NewPostProcessingQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set PostProcessingQuality: %s."), *UEnum::GetValueAsString(NewPostProcessingQuality));
#endif

	OnPostProcessingQualityChanged.Broadcast(NewPostProcessingQuality);

	// Update ApplyPostProcessingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.PostProcessingQuality != SaveData->GraphicsSettings.PostProcessingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyPostProcessingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyPostProcessingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current PostProcessingQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyPostProcessingQuality()
{
	// Don't apply PostProcessingQuality if setting is disabled.
	if (!ControlPanel->bPostProcessingQuality)
	{
		return;
	}

	EEngineScalabilityMode PostProcessingQuality = CurrentGraphicsSettings.PostProcessingQuality;
	UGameUserSettings::GetGameUserSettings()->SetPostProcessingQuality(static_cast<int>(PostProcessingQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying PostProcessingQuality: %s..."), *UEnum::GetValueAsString(PostProcessingQuality));
#endif

	// Notify OnPostProcessingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyPostProcessingQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnPostProcessingQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyPostProcessingQuality()
{
	OnPostProcessingQualityApplied.Broadcast(CurrentGraphicsSettings.PostProcessingQuality);
}
#pragma endregion


#pragma region Shadows Quality
/// <summary>
/// Retrieves the current ShadowsQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ShadowsQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetShadowsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetShadowsQuality()", ControlPanel->bShadowsQuality);
#endif

	return CurrentGraphicsSettings.ShadowsQuality;
}


/// <summary>
/// Sets a new ShadowsQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewShadowsQuality">The new ShadowsQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetShadowsQuality(EEngineScalabilityMode NewShadowsQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ShadowsQuality if setting is disabled.
	if (!ControlPanel->bShadowsQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.ShadowsQuality == NewShadowsQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.ShadowsQuality = NewShadowsQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ShadowsQuality: %s."), *UEnum::GetValueAsString(NewShadowsQuality));
#endif

	OnShadowsQualityChanged.Broadcast(NewShadowsQuality);

	// Update ApplyShadowsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ShadowsQuality != SaveData->GraphicsSettings.ShadowsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyShadowsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyShadowsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current ShadowsQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyShadowsQuality()
{
	// Don't apply ShadowsQuality if setting is disabled.
	if (!ControlPanel->bShadowsQuality)
	{
		return;
	}

	EEngineScalabilityMode ShadowsQuality = CurrentGraphicsSettings.ShadowsQuality;
	UGameUserSettings::GetGameUserSettings()->SetShadowQuality(static_cast<int>(ShadowsQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ShadowsQuality: %s..."), *UEnum::GetValueAsString(ShadowsQuality));
#endif

	// Notify OnShadowsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyShadowsQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnShadowsQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyShadowsQuality()
{
	OnShadowsQualityApplied.Broadcast(CurrentGraphicsSettings.ShadowsQuality);
}
#pragma endregion


#pragma region Global Illumination Quality
/// <summary>
/// Retrieves the current GlobalIlluminationQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored GlobalIlluminationQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetGlobalIlluminationQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetGlobalIlluminationQuality()", ControlPanel->bGlobalIlluminationQuality);
#endif

	return CurrentGraphicsSettings.GlobalIlluminationQuality;
}


/// <summary>
/// Sets a new GlobalIlluminationQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewGlobalIlluminationQuality">The new GlobalIlluminationQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetGlobalIlluminationQuality(EEngineScalabilityMode NewGlobalIlluminationQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set GlobalIlluminationQuality if setting is disabled.
	if (!ControlPanel->bGlobalIlluminationQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.GlobalIlluminationQuality == NewGlobalIlluminationQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.GlobalIlluminationQuality = NewGlobalIlluminationQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set GlobalIlluminationQuality: %s."), *UEnum::GetValueAsString(NewGlobalIlluminationQuality));
#endif

	OnGlobalIlluminationQualityChanged.Broadcast(NewGlobalIlluminationQuality);

	// Update ApplyGlobalIlluminationQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.GlobalIlluminationQuality != SaveData->GraphicsSettings.GlobalIlluminationQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyGlobalIlluminationQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyGlobalIlluminationQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current GlobalIlluminationQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyGlobalIlluminationQuality()
{
	// Don't apply GlobalIlluminationQuality if setting is disabled.
	if (!ControlPanel->bGlobalIlluminationQuality)
	{
		return;
	}

	EEngineScalabilityMode GlobalIlluminationQuality = CurrentGraphicsSettings.GlobalIlluminationQuality;
	UGameUserSettings::GetGameUserSettings()->SetGlobalIlluminationQuality(static_cast<int>(GlobalIlluminationQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying GlobalIlluminationQuality: %s..."), *UEnum::GetValueAsString(GlobalIlluminationQuality));
#endif

	// Notify OnGlobalIlluminationQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyGlobalIlluminationQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnGlobalIlluminationQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyGlobalIlluminationQuality()
{
	OnGlobalIlluminationQualityApplied.Broadcast(CurrentGraphicsSettings.GlobalIlluminationQuality);
}
#pragma endregion


#pragma region Reflections Quality
/// <summary>
/// Retrieves the current ReflectionsQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ReflectionsQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetReflectionsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetReflectionsQuality()", ControlPanel->bReflectionsQuality);
#endif

	return CurrentGraphicsSettings.ReflectionsQuality;
}


/// <summary>
/// Sets a new ReflectionsQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewReflectionsQuality">The new ReflectionsQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetReflectionsQuality(EEngineScalabilityMode NewReflectionsQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ReflectionsQuality if setting is disabled.
	if (!ControlPanel->bReflectionsQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.ReflectionsQuality == NewReflectionsQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.ReflectionsQuality = NewReflectionsQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ReflectionsQuality: %s."), *UEnum::GetValueAsString(NewReflectionsQuality));
#endif

	OnReflectionsQualityChanged.Broadcast(NewReflectionsQuality);

	// Update ApplyReflectionsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ReflectionsQuality != SaveData->GraphicsSettings.ReflectionsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyReflectionsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyReflectionsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current ReflectionsQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyReflectionsQuality()
{
	// Don't apply ReflectionsQuality if setting is disabled.
	if (!ControlPanel->bReflectionsQuality)
	{
		return;
	}

	EEngineScalabilityMode ReflectionsQuality = CurrentGraphicsSettings.ReflectionsQuality;
	UGameUserSettings::GetGameUserSettings()->SetReflectionQuality(static_cast<int>(ReflectionsQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ReflectionsQuality: %s..."), *UEnum::GetValueAsString(ReflectionsQuality));
#endif

	// Notify OnReflectionsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyReflectionsQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnReflectionsQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyReflectionsQuality()
{
	OnReflectionsQualityApplied.Broadcast(CurrentGraphicsSettings.ReflectionsQuality);
}
#pragma endregion


#pragma region Textures Quality
/// <summary>
/// Retrieves the current TexturesQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored TexturesQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetTexturesQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetTexturesQuality()", ControlPanel->bTexturesQuality);
#endif

	return CurrentGraphicsSettings.TexturesQuality;
}


/// <summary>
/// Sets a new TexturesQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewTexturesQuality">The new TexturesQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetTexturesQuality(EEngineScalabilityMode NewTexturesQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set TexturesQuality if setting is disabled.
	if (!ControlPanel->bTexturesQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.TexturesQuality == NewTexturesQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.TexturesQuality = NewTexturesQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set TexturesQuality: %s."), *UEnum::GetValueAsString(NewTexturesQuality));
#endif

	OnTexturesQualityChanged.Broadcast(NewTexturesQuality);

	// Update ApplyTexturesQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.TexturesQuality != SaveData->GraphicsSettings.TexturesQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyTexturesQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyTexturesQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current TexturesQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyTexturesQuality()
{
	// Don't apply TexturesQuality if setting is disabled.
	if (!ControlPanel->bTexturesQuality)
	{
		return;
	}

	EEngineScalabilityMode TexturesQuality = CurrentGraphicsSettings.TexturesQuality;
	UGameUserSettings::GetGameUserSettings()->SetTextureQuality(static_cast<int>(TexturesQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying TexturesQuality: %s..."), *UEnum::GetValueAsString(TexturesQuality));
#endif

	// Notify OnTexturesQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyTexturesQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnTexturesQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyTexturesQuality()
{
	OnTexturesQualityApplied.Broadcast(CurrentGraphicsSettings.TexturesQuality);
}
#pragma endregion


#pragma region Effects Quality
/// <summary>
/// Retrieves the current EffectsQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored EffectsQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetEffectsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetEffectsQuality()", ControlPanel->bEffectsQuality);
#endif

	return CurrentGraphicsSettings.EffectsQuality;
}


/// <summary>
/// Sets a new EffectsQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewEffectsQuality">The new EffectsQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetEffectsQuality(EEngineScalabilityMode NewEffectsQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set EffectsQuality if setting is disabled.
	if (!ControlPanel->bEffectsQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.EffectsQuality == NewEffectsQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.EffectsQuality = NewEffectsQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set EffectsQuality: %s."), *UEnum::GetValueAsString(NewEffectsQuality));
#endif

	OnEffectsQualityChanged.Broadcast(NewEffectsQuality);

	// Update ApplyEffectsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.EffectsQuality != SaveData->GraphicsSettings.EffectsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyEffectsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyEffectsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current EffectsQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyEffectsQuality()
{
	// Don't apply EffectsQuality if setting is disabled.
	if (!ControlPanel->bEffectsQuality)
	{
		return;
	}

	EEngineScalabilityMode EffectsQuality = CurrentGraphicsSettings.EffectsQuality;
	UGameUserSettings::GetGameUserSettings()->SetVisualEffectQuality(static_cast<int>(EffectsQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying EffectsQuality: %s..."), *UEnum::GetValueAsString(EffectsQuality));
#endif

	// Notify OnEffectsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyEffectsQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnEffectsQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyEffectsQuality()
{
	OnEffectsQualityApplied.Broadcast(CurrentGraphicsSettings.EffectsQuality);
}
#pragma endregion


#pragma region Foliage Quality
/// <summary>
/// Retrieves the current FoliageQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored FoliageQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetFoliageQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetFoliageQuality()", ControlPanel->bFoliageQuality);
#endif

	return CurrentGraphicsSettings.FoliageQuality;
}


/// <summary>
/// Sets a new FoliageQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewFoliageQuality">The new FoliageQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetFoliageQuality(EEngineScalabilityMode NewFoliageQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set FoliageQuality if setting is disabled.
	if (!ControlPanel->bFoliageQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.FoliageQuality == NewFoliageQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.FoliageQuality = NewFoliageQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set FoliageQuality: %s."), *UEnum::GetValueAsString(NewFoliageQuality));
#endif

	OnFoliageQualityChanged.Broadcast(NewFoliageQuality);

	// Update ApplyFoliageQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.FoliageQuality != SaveData->GraphicsSettings.FoliageQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyFoliageQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyFoliageQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current FoliageQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyFoliageQuality()
{
	// Don't apply FoliageQuality if setting is disabled.
	if (!ControlPanel->bFoliageQuality)
	{
		return;
	}

	EEngineScalabilityMode FoliageQuality = CurrentGraphicsSettings.FoliageQuality;
	UGameUserSettings::GetGameUserSettings()->SetFoliageQuality(static_cast<int>(FoliageQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying FoliageQuality: %s..."), *UEnum::GetValueAsString(FoliageQuality));
#endif

	// Notify OnFoliageQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyFoliageQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnFoliageQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyFoliageQuality()
{
	OnFoliageQualityApplied.Broadcast(CurrentGraphicsSettings.FoliageQuality);
}
#pragma endregion


#pragma region Shading Quality
/// <summary>
/// Retrieves the current ShadingQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ShadingQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetShadingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetShadingQuality()", ControlPanel->bShadingQuality);
#endif

	return CurrentGraphicsSettings.ShadingQuality;
}


/// <summary>
/// Sets a new ShadingQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewShadingQuality">The new ShadingQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetShadingQuality(EEngineScalabilityMode NewShadingQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ShadingQuality if setting is disabled.
	if (!ControlPanel->bShadingQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.ShadingQuality == NewShadingQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.ShadingQuality = NewShadingQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ShadingQuality: %s."), *UEnum::GetValueAsString(NewShadingQuality));
#endif

	OnShadingQualityChanged.Broadcast(NewShadingQuality);

	// Update ApplyShadingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ShadingQuality != SaveData->GraphicsSettings.ShadingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyShadingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyShadingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current ShadingQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyShadingQuality()
{
	// Don't apply ShadingQuality if setting is disabled.
	if (!ControlPanel->bShadingQuality)
	{
		return;
	}

	EEngineScalabilityMode ShadingQuality = CurrentGraphicsSettings.ShadingQuality;
	UGameUserSettings::GetGameUserSettings()->SetShadingQuality(static_cast<int>(ShadingQuality));

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ShadingQuality: %s..."), *UEnum::GetValueAsString(ShadingQuality));
#endif

	// Notify OnShadingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyShadingQuality);

	bGameUserSettingsChanged = true;
}


/// <summary>
/// Broadcast the OnShadingQualityApplied delegate once GameUserSettings have been properly applied.
/// This method is only required for settings that are built upon the already existing UGameUserSettings class.
/// </summary>
void UExtendedGameSettingsSubsystem::NotifyApplyShadingQuality()
{
	OnShadingQualityApplied.Broadcast(CurrentGraphicsSettings.ShadingQuality);
}
#pragma endregion


#pragma region Landscape Quality
/// <summary>
/// Retrieves the current LandscapeQuality setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored LandscapeQuality value.</returns>
EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetLandscapeQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetLandscapeQuality()", ControlPanel->bLandscapeQuality);
#endif

	return CurrentGraphicsSettings.LandscapeQuality;
}


/// <summary>
/// Sets a new LandscapeQuality value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewLandscapeQuality">The new LandscapeQuality value to set.</param>
/// <param name="bUpdateQualityPreset">If the currently selected QualityPreset needs to be updated.</param>
void UExtendedGameSettingsSubsystem::SetLandscapeQuality(EEngineScalabilityMode NewLandscapeQuality, bool bUpdateQualityPreset)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set LandscapeQuality if setting is disabled.
	if (!ControlPanel->bLandscapeQuality)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentGraphicsSettings.LandscapeQuality == NewLandscapeQuality)
	{
		return;
	}

	// Update the CurrentGraphicsSettings and send the notify.
	CurrentGraphicsSettings.LandscapeQuality = NewLandscapeQuality;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set LandscapeQuality: %s."), *UEnum::GetValueAsString(NewLandscapeQuality));
#endif

	OnLandscapeQualityChanged.Broadcast(NewLandscapeQuality);

	// Update ApplyLandscapeQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.LandscapeQuality != SaveData->GraphicsSettings.LandscapeQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyLandscapeQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyLandscapeQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


/// <summary>
/// Applies current LandscapeQuality to the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyLandscapeQuality()
{
	// Don't apply LandscapeQuality if setting is disabled.
	if (!ControlPanel->bLandscapeQuality)
	{
		return;
	}

	EEngineScalabilityMode LandscapeQuality = CurrentGraphicsSettings.LandscapeQuality;
	UWorld *World = GetWorld();

	if (World)
	{
		// Run LandscapeQuality console command.
		const FString LandscapeQualityCommand = FString::Printf(TEXT("sg.LandscapeQuality %d"), LandscapeQuality);
		UKismetSystemLibrary::ExecuteConsoleCommand(World, LandscapeQualityCommand);

#if !UE_BUILD_SHIPPING
		UE_LOG(ExtendedGameSettings, Log, TEXT("Applying LandscapeQuality: %s..."), *UEnum::GetValueAsString(LandscapeQuality));
#endif

		// Notify OnLandscapeQualityApplied.
		OnLandscapeQualityApplied.Broadcast(LandscapeQuality);
	}
#if !UE_BUILD_SHIPPING
	else
	{
		UE_LOG(ExtendedGameSettings, Error, TEXT("LandscapeQuality failed to apply!"));
	}
#endif
}
#pragma endregion

#pragma endregion


#pragma region Accessibility Settings

#pragma region Color Blind Mode
/// <summary>
/// Retrieves the current ColorBlindMode setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ColorBlindMode value.</returns>
EColorBlindMode UExtendedGameSettingsSubsystem::GetColorBlindMode() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetColorBlindMode()", ControlPanel->bColorBlindMode);
#endif

	return CurrentAccessibilitySettings.ColorBlindMode;
}


/// <summary>
/// Sets a new ColorBlindMode value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewColorBlindMode">The new ColorBlindMode value to set.</param>
void UExtendedGameSettingsSubsystem::SetColorBlindMode(EColorBlindMode NewColorBlindMode)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ColorBlindMode if setting is disabled.
	if (!ControlPanel->bColorBlindMode)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentAccessibilitySettings.ColorBlindMode == NewColorBlindMode)
	{
		return;
	}

	// Update the CurrentAccessibilitySettings and send the notify.
	CurrentAccessibilitySettings.ColorBlindMode = NewColorBlindMode;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ColorBlindMode: %s."), *UEnum::GetValueAsString(NewColorBlindMode));
#endif

	OnColorBlindModeChanged.Broadcast(NewColorBlindMode);

	// Update ApplyColorBlindMode() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentAccessibilitySettings.ColorBlindMode != SaveData->AccessibilitySettings.ColorBlindMode;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyColorBlindMode, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyColorBlindMode() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Applies new ColorBlindMode values in the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyColorBlindMode()
{
	// Don't apply ColorBlindMode if setting is disabled.
	if (!ControlPanel->bColorBlindMode)
	{
		return;
	}

	FSlateApplication::Get().GetRenderer()->SetColorVisionDeficiencyType(
		(EColorVisionDeficiency)(int32)CurrentAccessibilitySettings.ColorBlindMode, CurrentAccessibilitySettings.ColorBlindStrength, true, false);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ColorBlindMode: %s..."),
		*UEnum::GetValueAsString(CurrentAccessibilitySettings.ColorBlindMode));
#endif

	// Notify OnColorBlindModeApplied.
	OnColorBlindModeApplied.Broadcast(CurrentAccessibilitySettings.ColorBlindMode);
}
#pragma endregion


#pragma region Color Blind Strength
/// <summary>
/// Retrieves the current ColorBlindStrength setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <returns>The currently stored ColorBlindStrength value.</returns>
int32 UExtendedGameSettingsSubsystem::GetColorBlindStrength() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetColorBlindStrength()", ControlPanel->bColorBlindStrength);
#endif

	return CurrentAccessibilitySettings.ColorBlindStrength;
}


/// <summary>
/// Sets a new ColorBlindStrength value in the ExtendedGameSettingsSubsystem if it differs from the current one.
/// </summary>
/// <param name="NewColorBlindStrength">The new ColorBlindStrength value to set.</param>
void UExtendedGameSettingsSubsystem::SetColorBlindStrength(int32 Strength)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set ColorBlindStrength if setting is disabled.
	if (!ControlPanel->bColorBlindStrength)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentAccessibilitySettings.ColorBlindStrength == Strength)
	{
		return;
	}

	// Update the CurrentAccessibilitySettings and send the notify.
	CurrentAccessibilitySettings.ColorBlindStrength = Strength;

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Successfully set ColorBlindStrength: %d."), Strength);
#endif

	OnColorBlindStrengthChanged.Broadcast(Strength);

	// Update ApplyColorBlindStrength() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentAccessibilitySettings.ColorBlindStrength != SaveData->AccessibilitySettings.ColorBlindStrength;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyColorBlindStrength, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("ApplyColorBlindStrength() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


/// <summary>
/// Applies new ColorBlindStrength values in the game.
/// WARNING: The function has not been exposed to blueprints because it is meant to only be called through 
/// the ApplySettings() function (hence why there's no Subsystem initialization checks in this function).
/// </summary>
void UExtendedGameSettingsSubsystem::ApplyColorBlindStrength()
{
	// Don't apply ColorBlindStrength if setting is disabled.
	if (!ControlPanel->bColorBlindStrength)
	{
		return;
	}

	FSlateApplication::Get().GetRenderer()->SetColorVisionDeficiencyType(
		(EColorVisionDeficiency)(int32)CurrentAccessibilitySettings.ColorBlindMode, CurrentAccessibilitySettings.ColorBlindStrength, true, false);

#if !UE_BUILD_SHIPPING
	UE_LOG(ExtendedGameSettings, Log, TEXT("Applying ColorBlindStrength: %d..."), CurrentAccessibilitySettings.ColorBlindStrength);
#endif

	// Notify OnColorBlindStrengthApplied.
	OnColorBlindStrengthApplied.Broadcast(CurrentAccessibilitySettings.ColorBlindStrength);
}
#pragma endregion

#pragma endregion