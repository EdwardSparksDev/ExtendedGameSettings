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
		UE_LOG(LogExtendedGameSettings, Warning, TEXT("%s: ControlPanel is invalid. Couldn't check if the setting was enabled."), TEXT(FuncName)); \
	} \
	else if (!(Condition)) \
	{ \
		UE_LOG(LogExtendedGameSettings, Warning, TEXT("%s: Setting is disabled, returning an uninitialized value..."), TEXT(FuncName)); \
	}
#endif
#pragma endregion


const FString UExtendedGameSettingsSubsystem::SaveSlotName = TEXT("EgsSettings");
const FString UExtendedGameSettingsSubsystem::ControlPanelPath = TEXT("/ExtendedGameSettings/Data/DA_EgsControlPanel.DA_EgsControlPanel");


void UExtendedGameSettingsSubsystem::Initialize(FSubsystemCollectionBase &Collection)
{
	Super::Initialize(Collection);

	InitializeSettings();
}


#pragma region Subsystem
void UExtendedGameSettingsSubsystem::InitializeSettings()
{
	InitializeSubsystem();

	if (IsSubsystemInitialized())
	{
		if (GIsEditor && ControlPanel->bDisableSettingsInEditor)
		{
			return;
		}

		// Load settings and forcefully apply them for the first time.
		ValidateAndTransferSettings(ESettingsTransferMode::SaveToSubsystem);

		ApplySettings(false, true);

		// Prepare to call the PostInitializeSettings() function next frame.
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UExtendedGameSettingsSubsystem::PostInitializeSettings);

#if !UE_BUILD_SHIPPING
		UE_LOG(LogExtendedGameSettings, Log, TEXT("Settings initialization completed. Waiting for post initialization..."));
	}
	else
	{
		UE_LOG(LogExtendedGameSettings, Error, TEXT("Settings initialization failed!"));
#endif
	}
}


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


void UExtendedGameSettingsSubsystem::PostInitializeSettings()
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	InitializeAudioVolumesSoundMix();

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All settings applied!"));
#endif
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("SaveData successfully loaded from disk!"));
	}
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("New SaveData instance created, attempting to save..."));
#endif

	SaveSettingsToDisk();
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("All settings have been saved!"));
#endif
	}
	else
	{
		// Log an error if the save data is null.
		HandleSaveError(ESaveError::SaveDataStoreError);
	}
}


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
		CurrentControlsSettings = SaveData->ControlsSettings;
		CurrentGraphicsSettings = SaveData->GraphicsSettings;
		CurrentAccessibilitySettings = SaveData->AccessibilitySettings;

		// Calculate QualityPreset at runtime. Scalability settings need to already be loaded.
		UpdateSelectedQualityPreset(false);
		break;

	case ESettingsTransferMode::SubsystemToSave:
		SaveData->AudioSettings = CurrentAudioSettings;
		SaveData->ControlsSettings = CurrentControlsSettings;
		SaveData->GraphicsSettings = CurrentGraphicsSettings;
		SaveData->AccessibilitySettings = CurrentAccessibilitySettings;
		break;
	}
}


bool UExtendedGameSettingsSubsystem::IsSubsystemInitialized() const
{
	if (!SaveData)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(LogExtendedGameSettings, Error, TEXT("SaveData is nullptr!"));
#endif
		return false;
	}

	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(LogExtendedGameSettings, Error, TEXT("ControlPanel is nullptr!"));
#endif
		return false;
	}

	return true;
}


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
	UE_LOG(LogExtendedGameSettings, Error, TEXT("%s"), *ErrorMessage);

#endif
}


UEgsControlPanel *UExtendedGameSettingsSubsystem::GetControlPanel() const
{
	return ControlPanel;
}


void UExtendedGameSettingsSubsystem::ApplySettings(bool bAutoSave, bool bForceApply)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	if (GIsEditor && ControlPanel->bDisableSettingsInEditor)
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


void UExtendedGameSettingsSubsystem::ForceApplySettings()
{
	// Audio Settings.
	ApplyMuteOnFocusLoss();

	// Controls Settings.
	ApplyMouseHorizontalSensitivity();
	ApplyMouseVerticalSensitivity();
	ApplyInvertMouseY();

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


bool UExtendedGameSettingsSubsystem::HasUnappliedSettings() const
{
	return OnApplySettings.IsBound();
}


void UExtendedGameSettingsSubsystem::DiscardChanges()
{
	DiscardAudioChanges();
	DiscardControlsChanges();
	DiscardGraphicsChanges();
	DiscardAccessibilityChanges();

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All settings changes have been discarded."));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All audio settings changes have been discarded."));
#endif
}


void UExtendedGameSettingsSubsystem::DiscardControlsChanges()
{
	SetMouseHorizontalSensitivity(SaveData->ControlsSettings.MouseHorizontalSensitivity);
	SetMouseVerticalSensitivity(SaveData->ControlsSettings.MouseVerticalSensitivity);
	SetInvertMouseY(SaveData->ControlsSettings.bInvertMouseY);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All controls settings changes have been discarded."));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All graphics settings changes have been discarded."));
#endif
}


void UExtendedGameSettingsSubsystem::DiscardAccessibilityChanges()
{
	SetColorBlindMode(SaveData->AccessibilitySettings.ColorBlindMode);
	SetColorBlindStrength(SaveData->AccessibilitySettings.ColorBlindStrength);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("All accessibility settings changes have been discarded."));
#endif
}


void UExtendedGameSettingsSubsystem::RestoreDefaults()
{
	RestoreAudioDefaults();
	RestoreControlsDefaults();
	RestoreGraphicsDefaults();
	RestoreAccessibilityDefaults();
}


void UExtendedGameSettingsSubsystem::RestoreAudioDefaults()
{
	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING

		UE_LOG(LogExtendedGameSettings, Error, TEXT("RestoreAudioDefaults(): attempted to access ControlPanel while pointer is nullptr!"));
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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Restored audio defaults."));
#endif
}


void UExtendedGameSettingsSubsystem::RestoreControlsDefaults()
{
	FEgsControlsSettings DefaultControlsSettings;

	SetMouseHorizontalSensitivity(DefaultControlsSettings.MouseHorizontalSensitivity);
	SetMouseVerticalSensitivity(DefaultControlsSettings.MouseVerticalSensitivity);
	SetInvertMouseY(DefaultControlsSettings.bInvertMouseY);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Restored controls defaults."));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Restored graphics defaults."));
#endif
}


void UExtendedGameSettingsSubsystem::RestoreAccessibilityDefaults()
{
	FEgsAccessibilitySettings DefaultAccessibilitySettings;

	SetColorBlindMode(DefaultAccessibilitySettings.ColorBlindMode);
	SetColorBlindStrength(DefaultAccessibilitySettings.ColorBlindStrength);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Restored accessibility defaults."));
#endif
}
#pragma endregion


#pragma region Audio Settings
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
			UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying AudioVolume (%s): %f..."), *Pair.Key.ToString(), Pair.Value);
#endif

			USoundClass *SoundClass = ControlPanel->GetAudioVolumeSoundClass(Pair.Key);
			UGameplayStatics::SetSoundMixClassOverride(this, AudioVolumesSoundMix, SoundClass, Pair.Value);
		}
	}
}


float UExtendedGameSettingsSubsystem::GetAudioVolume(FName AudioVolumeID) const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetAudioVolume()", ControlPanel->bAudioVolumes);
#endif

	const float *AudioVolumeValue = CurrentAudioSettings.AudioVolumesValues.Find(AudioVolumeID);
	return AudioVolumeValue ? *AudioVolumeValue : -1.f;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set AudioVolume (%s): %f."), *AudioVolumeID.ToString(), *AudioVolumeValue);
#endif

	OnAudioVolumeChanged.Broadcast(AudioVolumeID, Value);

	// Update ApplyAudioVolumes() function binding to the OnApplySettings delegate.
	float *SavedAudioVolumeValue = SaveData->AudioSettings.AudioVolumesValues.Find(AudioVolumeID);
	if (SavedAudioVolumeValue)
	{
		bool bSubscribe = !FMath::IsNearlyEqual(*AudioVolumeValue, *SavedAudioVolumeValue, FloatErrorTolerance);
		UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyAudioVolumes, bSubscribe);

#if !UE_BUILD_SHIPPING
		UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyAudioVolumes() %s the OnApplySettings."),
			(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
	}
}


void UExtendedGameSettingsSubsystem::ApplyAudioVolumes()
{
	// Don't apply AudioVolumes if setting is disabled.
	if (!ControlPanel->bAudioVolumes)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying AudioVolumes..."));
#endif
}


bool UExtendedGameSettingsSubsystem::GetMuteOnFocusLoss() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetMuteOnFocusLoss()", ControlPanel->bMuteOnFocusLoss);
#endif

	return CurrentAudioSettings.bMuteOnFocusLoss;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set MuteOnFocusLoss: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnMuteOnFocusLossChanged.Broadcast(bEnable);

	// Update ApplyMuteOnFocusLoss() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentAudioSettings.bMuteOnFocusLoss != SaveData->AudioSettings.bMuteOnFocusLoss;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyMuteOnFocusLoss, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyMuteOnFocusLoss() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyMuteOnFocusLoss()
{
	// Don't apply DisplayMuteOnFocusLoss if setting is disabled.
	if (!ControlPanel->bMuteOnFocusLoss)
	{
		return;
	}

	FApp::SetUnfocusedVolumeMultiplier(CurrentAudioSettings.bMuteOnFocusLoss ? 0.0f : 1.0f);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying MuteOnFocusLoss: %s..."), CurrentAudioSettings.bMuteOnFocusLoss ?
		TEXT("true") : TEXT("false"));
#endif

	OnMuteOnFocusLossApplied.Broadcast(CurrentAudioSettings.bMuteOnFocusLoss);
}
#pragma endregion


#pragma region Controls Settings
float UExtendedGameSettingsSubsystem::GetMouseHorizontalSensitivity() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetMouseHorizontalSensitivity()", ControlPanel->bMouseHorizontalSensitivity);
#endif

	return CurrentControlsSettings.MouseHorizontalSensitivity;
}


void UExtendedGameSettingsSubsystem::SetMouseHorizontalSensitivity(float Value)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set MouseHorizontalSensitivity if setting is disabled.
	if (!ControlPanel->bMouseHorizontalSensitivity)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentControlsSettings.MouseHorizontalSensitivity == Value)
	{
		return;
	}

	// Update the CurrentControlsSettings and send the notify.
	CurrentControlsSettings.MouseHorizontalSensitivity = Value;

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set MouseHorizontalSensitivity: %f."), Value);
#endif

	OnMouseHorizontalSensitivityChanged.Broadcast(Value);

	// Update ApplyMouseHorizontalSensitivity() function binding to the OnApplySettings delegate.
	bool bSubscribe = !FMath::IsNearlyEqual(CurrentControlsSettings.MouseHorizontalSensitivity, SaveData->ControlsSettings.MouseHorizontalSensitivity, FloatErrorTolerance);
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyMouseHorizontalSensitivity, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyMouseHorizontalSensitivity() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyMouseHorizontalSensitivity()
{
	// Don't apply MouseHorizontalSensitivity if setting is disabled.
	if (!ControlPanel->bMouseHorizontalSensitivity)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying MouseHorizontalSensitivity: %f..."), CurrentControlsSettings.MouseHorizontalSensitivity);
#endif

	// Notify OnMouseHorizontalSensitivityApplied.
	OnMouseHorizontalSensitivityApplied.Broadcast(CurrentControlsSettings.MouseHorizontalSensitivity);
}


float UExtendedGameSettingsSubsystem::GetMouseVerticalSensitivity() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetMouseVerticalSensitivity()", ControlPanel->bMouseVerticalSensitivity);
#endif

	return CurrentControlsSettings.MouseVerticalSensitivity;
}


void UExtendedGameSettingsSubsystem::SetMouseVerticalSensitivity(float Value)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set MouseVerticalSensitivity if setting is disabled.
	if (!ControlPanel->bMouseVerticalSensitivity)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentControlsSettings.MouseVerticalSensitivity == Value)
	{
		return;
	}

	// Update the CurrentControlsSettings and send the notify.
	CurrentControlsSettings.MouseVerticalSensitivity = Value;

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set MouseVerticalSensitivity: %f."), Value);
#endif

	OnMouseVerticalSensitivityChanged.Broadcast(Value);

	// Update ApplyMouseVerticalSensitivity() function binding to the OnApplySettings delegate.
	bool bSubscribe = !FMath::IsNearlyEqual(CurrentControlsSettings.MouseVerticalSensitivity, SaveData->ControlsSettings.MouseVerticalSensitivity, FloatErrorTolerance);
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyMouseVerticalSensitivity, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyMouseVerticalSensitivity() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyMouseVerticalSensitivity()
{
	// Don't apply MouseVerticalSensitivity if setting is disabled.
	if (!ControlPanel->bMouseVerticalSensitivity)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying MouseVerticalSensitivity: %f..."), CurrentControlsSettings.MouseVerticalSensitivity);
#endif

	// Notify OnMouseVerticalSensitivityApplied.
	OnMouseVerticalSensitivityApplied.Broadcast(CurrentControlsSettings.MouseVerticalSensitivity);
}


bool UExtendedGameSettingsSubsystem::GetInvertMouseY() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetInvertMouseY()", ControlPanel->bInvertMouseY);
#endif

	return CurrentControlsSettings.bInvertMouseY;
}


void UExtendedGameSettingsSubsystem::SetInvertMouseY(bool bEnable)
{
	if (!IsSubsystemInitialized())
	{
		return;
	}

	// Don't set InvertMouseY if setting is disabled.
	if (!ControlPanel->bInvertMouseY)
	{
		return;
	}

	// Avoid setting a value already set.
	if (CurrentControlsSettings.bInvertMouseY == bEnable)
	{
		return;
	}

	// Update the CurrentControlsSettings and send the notify.
	CurrentControlsSettings.bInvertMouseY = bEnable;

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set InvertMouseY: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnInvertMouseYChanged.Broadcast(bEnable);

	// Update ApplyVSync() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentControlsSettings.bInvertMouseY != SaveData->ControlsSettings.bInvertMouseY;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyInvertMouseY, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyInvertMouseY() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyInvertMouseY()
{
	// Don't apply ApplyInvertMouseY if setting is disabled.
	if (!ControlPanel->bInvertMouseY)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying InvertMouseY: %s..."), CurrentControlsSettings.bInvertMouseY ? TEXT("true") : TEXT("false"));
#endif

	// Notify OnInvertMouseYApplied.
	OnInvertMouseYApplied.Broadcast(CurrentControlsSettings.bInvertMouseY);
}
#pragma endregion


#pragma region Graphics Settings
EDisplayMode UExtendedGameSettingsSubsystem::GetDisplayMode() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetDisplayMode()", ControlPanel->bDisplayMode);
#endif

	return CurrentGraphicsSettings.DisplayMode;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set DisplayMode: %s."), *UEnum::GetValueAsString(NewDisplayMode));
#endif

	OnDisplayModeChanged.Broadcast(NewDisplayMode);

	// Update ApplyDisplayMode() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.DisplayMode != SaveData->GraphicsSettings.DisplayMode;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyDisplayMode, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyDisplayMode() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying DisplayMode: %s..."), *UEnum::GetValueAsString(DisplayMode));
#endif

	// Notify OnDisplayModeApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyDisplayMode);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyDisplayMode()
{
	OnDisplayModeApplied.Broadcast(CurrentGraphicsSettings.DisplayMode);
}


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


FIntPoint UExtendedGameSettingsSubsystem::GetScreenResolution() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetScreenResolution()", ControlPanel->bScreenResolution);
#endif

	return CurrentGraphicsSettings.ScreenResolution;
}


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
			UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ScreenResolution: %dx%d."),
				NewScreenResolution.X, NewScreenResolution.Y);
#endif

			OnScreenResolutionChanged.Broadcast(NewScreenResolution.X, NewScreenResolution.Y);

			// Update ApplyScreenResolution() function binding to the OnApplySettings delegate.
			bool bSubscribe = CurrentGraphicsSettings.ScreenResolution != SaveData->GraphicsSettings.ScreenResolution;
			UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyScreenResolution, bSubscribe);

#if !UE_BUILD_SHIPPING
			UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyScreenResolution() %s the OnApplySettings."),
				(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

			return true;
		}
	}

	return false;
}


void UExtendedGameSettingsSubsystem::ApplyScreenResolution()
{
	// Don't apply ScreenResolution if setting is disabled.
	if (!ControlPanel->bScreenResolution)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetScreenResolution(CurrentGraphicsSettings.ScreenResolution);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ScreenResolution: %dx%d..."),
		CurrentGraphicsSettings.ScreenResolution.X, CurrentGraphicsSettings.ScreenResolution.Y);
#endif

	// Notify OnScreenResolutionApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyScreenResolution);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyScreenResolution()
{
	OnScreenResolutionApplied.Broadcast(CurrentGraphicsSettings.ScreenResolution.X, CurrentGraphicsSettings.ScreenResolution.Y);
}


bool UExtendedGameSettingsSubsystem::GetVSync() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetVSync()", ControlPanel->bVSync);
#endif

	return CurrentGraphicsSettings.bVSync;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set VSync: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnVSyncChanged.Broadcast(bEnable);

	// Update ApplyVSync() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.bVSync != SaveData->GraphicsSettings.bVSync;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyVSync, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyVSync() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyVSync()
{
	// Don't apply VSync if setting is disabled.
	if (!ControlPanel->bVSync)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetVSyncEnabled(CurrentGraphicsSettings.bVSync);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying VSync: %s..."), CurrentGraphicsSettings.bVSync ? TEXT("true") : TEXT("false"));
#endif

	// Notify OnVSyncApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyVSync);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyVSync()
{
	OnVSyncApplied.Broadcast(CurrentGraphicsSettings.bVSync);
}


int UExtendedGameSettingsSubsystem::GetFrameRateLimit() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetFrameRateLimit()", ControlPanel->bFrameRateLimit);
#endif

	return CurrentGraphicsSettings.FrameRateLimit;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set FrameRateLimit: %d."), NewFrameRateLimit);
#endif

	OnFrameRateLimitChanged.Broadcast(NewFrameRateLimit);

	// Update ApplyFrameRateLimit() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.FrameRateLimit != SaveData->GraphicsSettings.FrameRateLimit;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyFrameRateLimit, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyFrameRateLimit() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyFrameRateLimit()
{
	// Don't apply FrameRateLimit if setting is disabled.
	if (!ControlPanel->bFrameRateLimit)
	{
		return;
	}

	UGameUserSettings::GetGameUserSettings()->SetFrameRateLimit(static_cast<float>(CurrentGraphicsSettings.FrameRateLimit));

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying FrameRateLimit: %d..."), CurrentGraphicsSettings.FrameRateLimit);
#endif

	// Notify OnFrameRateLimitApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyFrameRateLimit);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyFrameRateLimit()
{
	OnFrameRateLimitApplied.Broadcast(CurrentGraphicsSettings.FrameRateLimit);
}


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


float UExtendedGameSettingsSubsystem::GetGamma() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetGamma()", ControlPanel->bGamma);
#endif

	return CurrentGraphicsSettings.Gamma;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set Gamma: %f."), Value);
#endif

	OnGammaChanged.Broadcast(Value);

	// Update ApplyGamma() function binding to the OnApplySettings delegate.
	bool bSubscribe = !FMath::IsNearlyEqual(CurrentGraphicsSettings.Gamma, SaveData->GraphicsSettings.Gamma, FloatErrorTolerance);
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyGamma, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyGamma() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


void UExtendedGameSettingsSubsystem::ApplyGamma()
{
	// Don't apply Gamma if setting is disabled.
	if (!ControlPanel->bGamma)
	{
		return;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying Gamma: %f..."), CurrentGraphicsSettings.Gamma);
#endif

	// Notify OnGammeApplied.
	OnGammaApplied.Broadcast(CurrentGraphicsSettings.Gamma);
}


bool UExtendedGameSettingsSubsystem::GetRayTracing() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetRayTracing()", ControlPanel->bRayTracing);
#endif

	return CurrentGraphicsSettings.bRayTracing;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set RayTracing: %s."), bEnable ? TEXT("true") : TEXT("false"));
#endif

	OnRayTracingChanged.Broadcast(bEnable);

	// Update ApplyRayTracing() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.bRayTracing != SaveData->GraphicsSettings.bRayTracing;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyRayTracing, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyRayTracing() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


bool UExtendedGameSettingsSubsystem::IsRayTracingSupported() const
{
	return GRHISupportsRayTracing;
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying RayTracing: %s..."), bRayTracing ? TEXT("true") : TEXT("false"));
#endif

		// Notify OnRayTracingApplied.
		OnRayTracingApplied.Broadcast(bRayTracing);
	}
#if !UE_BUILD_SHIPPING
	else
	{
		UE_LOG(LogExtendedGameSettings, Error, TEXT("RayTracing failed to apply!"));
	}
#endif
}


bool UExtendedGameSettingsSubsystem::IsValidQualityPresetIndex(int Index) const
{
	if (!ControlPanel)
	{
#if !UE_BUILD_SHIPPING
		UE_LOG(LogExtendedGameSettings, Error, TEXT("IsValidQualityPresetIndex(): attempted to access ControlPanel while pointer is nullptr!"));
#endif
		return false;
	}

	return Index == -1 || (!ControlPanel->QualityPresets.IsEmpty() && IsValid(ControlPanel->QualityPresets[Index])
		&& ControlPanel->QualityPresets.IsValidIndex(Index));
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set QualityPreset: %d."), Index);
#endif

		OnQualityPresetChanged.Broadcast(Index);

		return true;
	}

	return false;
}


void UExtendedGameSettingsSubsystem::GetAvailableQualityPresets(TArray<UQualityPreset *> &Presets)
{
	if (ControlPanel)
	{
		Presets = ControlPanel->QualityPresets;
	}

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Error, TEXT("GetAvailableQualityPresets(): attempted to access ControlPanel while pointer is nullptr!"));
#endif
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully updated QualityPreset: %d."), ActiveQualityPresetIndex);
#endif

		if (bSendNotify)
		{
			OnQualityPresetChanged.Broadcast(ActiveQualityPresetIndex);
		}
	}
}


EViewDistanceMode UExtendedGameSettingsSubsystem::GetViewDistance() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetViewDistance()", ControlPanel->bViewDistance);
#endif

	return CurrentGraphicsSettings.ViewDistance;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ViewDistance: %s."), *UEnum::GetValueAsString(NewViewDistance));
#endif

	OnViewDistanceChanged.Broadcast(NewViewDistance);

	// Update ApplyViewDistance() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ViewDistance != SaveData->GraphicsSettings.ViewDistance;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyViewDistance, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyViewDistance() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ViewDistance: %s..."), *UEnum::GetValueAsString(ViewDistance));
#endif

	// Notify OnViewDistanceApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyViewDistance);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyViewDistance()
{
	OnViewDistanceApplied.Broadcast(CurrentGraphicsSettings.ViewDistance);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetAntiAliasingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetAntiAliasingQuality()", ControlPanel->bAntiAliasingQuality);
#endif

	return CurrentGraphicsSettings.AntiAliasingQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set AntiAliasingQuality: %s."), *UEnum::GetValueAsString(NewAntiAliasingQuality));
#endif

	OnAntiAliasingQualityChanged.Broadcast(NewAntiAliasingQuality);

	// Update ApplyAntiAliasingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.AntiAliasingQuality != SaveData->GraphicsSettings.AntiAliasingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyAntiAliasingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyAntiAliasingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying AntiAliasingQuality: %s..."), *UEnum::GetValueAsString(AntiAliasingQuality));
#endif

	// Notify OnAntiAliasingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyAntiAliasingQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyAntiAliasingQuality()
{
	OnAntiAliasingQualityApplied.Broadcast(CurrentGraphicsSettings.AntiAliasingQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetPostProcessingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetPostProcessingQuality()", ControlPanel->bPostProcessingQuality);
#endif

	return CurrentGraphicsSettings.PostProcessingQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set PostProcessingQuality: %s."), *UEnum::GetValueAsString(NewPostProcessingQuality));
#endif

	OnPostProcessingQualityChanged.Broadcast(NewPostProcessingQuality);

	// Update ApplyPostProcessingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.PostProcessingQuality != SaveData->GraphicsSettings.PostProcessingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyPostProcessingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyPostProcessingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying PostProcessingQuality: %s..."), *UEnum::GetValueAsString(PostProcessingQuality));
#endif

	// Notify OnPostProcessingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyPostProcessingQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyPostProcessingQuality()
{
	OnPostProcessingQualityApplied.Broadcast(CurrentGraphicsSettings.PostProcessingQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetShadowsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetShadowsQuality()", ControlPanel->bShadowsQuality);
#endif

	return CurrentGraphicsSettings.ShadowsQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ShadowsQuality: %s."), *UEnum::GetValueAsString(NewShadowsQuality));
#endif

	OnShadowsQualityChanged.Broadcast(NewShadowsQuality);

	// Update ApplyShadowsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ShadowsQuality != SaveData->GraphicsSettings.ShadowsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyShadowsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyShadowsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ShadowsQuality: %s..."), *UEnum::GetValueAsString(ShadowsQuality));
#endif

	// Notify OnShadowsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyShadowsQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyShadowsQuality()
{
	OnShadowsQualityApplied.Broadcast(CurrentGraphicsSettings.ShadowsQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetGlobalIlluminationQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetGlobalIlluminationQuality()", ControlPanel->bGlobalIlluminationQuality);
#endif

	return CurrentGraphicsSettings.GlobalIlluminationQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set GlobalIlluminationQuality: %s."), *UEnum::GetValueAsString(NewGlobalIlluminationQuality));
#endif

	OnGlobalIlluminationQualityChanged.Broadcast(NewGlobalIlluminationQuality);

	// Update ApplyGlobalIlluminationQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.GlobalIlluminationQuality != SaveData->GraphicsSettings.GlobalIlluminationQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyGlobalIlluminationQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyGlobalIlluminationQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying GlobalIlluminationQuality: %s..."), *UEnum::GetValueAsString(GlobalIlluminationQuality));
#endif

	// Notify OnGlobalIlluminationQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyGlobalIlluminationQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyGlobalIlluminationQuality()
{
	OnGlobalIlluminationQualityApplied.Broadcast(CurrentGraphicsSettings.GlobalIlluminationQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetReflectionsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetReflectionsQuality()", ControlPanel->bReflectionsQuality);
#endif

	return CurrentGraphicsSettings.ReflectionsQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ReflectionsQuality: %s."), *UEnum::GetValueAsString(NewReflectionsQuality));
#endif

	OnReflectionsQualityChanged.Broadcast(NewReflectionsQuality);

	// Update ApplyReflectionsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ReflectionsQuality != SaveData->GraphicsSettings.ReflectionsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyReflectionsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyReflectionsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ReflectionsQuality: %s..."), *UEnum::GetValueAsString(ReflectionsQuality));
#endif

	// Notify OnReflectionsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyReflectionsQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyReflectionsQuality()
{
	OnReflectionsQualityApplied.Broadcast(CurrentGraphicsSettings.ReflectionsQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetTexturesQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetTexturesQuality()", ControlPanel->bTexturesQuality);
#endif

	return CurrentGraphicsSettings.TexturesQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set TexturesQuality: %s."), *UEnum::GetValueAsString(NewTexturesQuality));
#endif

	OnTexturesQualityChanged.Broadcast(NewTexturesQuality);

	// Update ApplyTexturesQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.TexturesQuality != SaveData->GraphicsSettings.TexturesQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyTexturesQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyTexturesQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying TexturesQuality: %s..."), *UEnum::GetValueAsString(TexturesQuality));
#endif

	// Notify OnTexturesQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyTexturesQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyTexturesQuality()
{
	OnTexturesQualityApplied.Broadcast(CurrentGraphicsSettings.TexturesQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetEffectsQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetEffectsQuality()", ControlPanel->bEffectsQuality);
#endif

	return CurrentGraphicsSettings.EffectsQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set EffectsQuality: %s."), *UEnum::GetValueAsString(NewEffectsQuality));
#endif

	OnEffectsQualityChanged.Broadcast(NewEffectsQuality);

	// Update ApplyEffectsQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.EffectsQuality != SaveData->GraphicsSettings.EffectsQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyEffectsQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyEffectsQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying EffectsQuality: %s..."), *UEnum::GetValueAsString(EffectsQuality));
#endif

	// Notify OnEffectsQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyEffectsQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyEffectsQuality()
{
	OnEffectsQualityApplied.Broadcast(CurrentGraphicsSettings.EffectsQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetFoliageQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetFoliageQuality()", ControlPanel->bFoliageQuality);
#endif

	return CurrentGraphicsSettings.FoliageQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set FoliageQuality: %s."), *UEnum::GetValueAsString(NewFoliageQuality));
#endif

	OnFoliageQualityChanged.Broadcast(NewFoliageQuality);

	// Update ApplyFoliageQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.FoliageQuality != SaveData->GraphicsSettings.FoliageQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyFoliageQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyFoliageQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying FoliageQuality: %s..."), *UEnum::GetValueAsString(FoliageQuality));
#endif

	// Notify OnFoliageQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyFoliageQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyFoliageQuality()
{
	OnFoliageQualityApplied.Broadcast(CurrentGraphicsSettings.FoliageQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetShadingQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetShadingQuality()", ControlPanel->bShadingQuality);
#endif

	return CurrentGraphicsSettings.ShadingQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ShadingQuality: %s."), *UEnum::GetValueAsString(NewShadingQuality));
#endif

	OnShadingQualityChanged.Broadcast(NewShadingQuality);

	// Update ApplyShadingQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.ShadingQuality != SaveData->GraphicsSettings.ShadingQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyShadingQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyShadingQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ShadingQuality: %s..."), *UEnum::GetValueAsString(ShadingQuality));
#endif

	// Notify OnShadingQualityApplied after applying GameUserSettings.
	OnApplyGameUserSettings.AddUniqueDynamic(this, &UExtendedGameSettingsSubsystem::NotifyApplyShadingQuality);

	bGameUserSettingsChanged = true;
}


void UExtendedGameSettingsSubsystem::NotifyApplyShadingQuality()
{
	OnShadingQualityApplied.Broadcast(CurrentGraphicsSettings.ShadingQuality);
}


EEngineScalabilityMode UExtendedGameSettingsSubsystem::GetLandscapeQuality() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetLandscapeQuality()", ControlPanel->bLandscapeQuality);
#endif

	return CurrentGraphicsSettings.LandscapeQuality;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set LandscapeQuality: %s."), *UEnum::GetValueAsString(NewLandscapeQuality));
#endif

	OnLandscapeQualityChanged.Broadcast(NewLandscapeQuality);

	// Update ApplyLandscapeQuality() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentGraphicsSettings.LandscapeQuality != SaveData->GraphicsSettings.LandscapeQuality;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyLandscapeQuality, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyLandscapeQuality() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif

	// Update currently selected QualityPreset if needed.
	if (bUpdateQualityPreset)
		UpdateSelectedQualityPreset();
}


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
		UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying LandscapeQuality: %s..."), *UEnum::GetValueAsString(LandscapeQuality));
#endif

		// Notify OnLandscapeQualityApplied.
		OnLandscapeQualityApplied.Broadcast(LandscapeQuality);
	}
#if !UE_BUILD_SHIPPING
	else
	{
		UE_LOG(LogExtendedGameSettings, Error, TEXT("LandscapeQuality failed to apply!"));
	}
#endif
}
#pragma endregion


#pragma region Accessibility Settings
EColorBlindMode UExtendedGameSettingsSubsystem::GetColorBlindMode() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetColorBlindMode()", ControlPanel->bColorBlindMode);
#endif

	return CurrentAccessibilitySettings.ColorBlindMode;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ColorBlindMode: %s."), *UEnum::GetValueAsString(NewColorBlindMode));
#endif

	OnColorBlindModeChanged.Broadcast(NewColorBlindMode);

	// Update ApplyColorBlindMode() function binding to the OnApplySettings delegate.
	bool bSubscribe = CurrentAccessibilitySettings.ColorBlindMode != SaveData->AccessibilitySettings.ColorBlindMode;
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyColorBlindMode, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyColorBlindMode() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ColorBlindMode: %s..."),
		*UEnum::GetValueAsString(CurrentAccessibilitySettings.ColorBlindMode));
#endif

	// Notify OnColorBlindModeApplied.
	OnColorBlindModeApplied.Broadcast(CurrentAccessibilitySettings.ColorBlindMode);
}


int32 UExtendedGameSettingsSubsystem::GetColorBlindStrength() const
{
#if !UE_BUILD_SHIPPING
	DEBUG_GETTER_WARNINGS("GetColorBlindStrength()", ControlPanel->bColorBlindStrength);
#endif

	return CurrentAccessibilitySettings.ColorBlindStrength;
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Successfully set ColorBlindStrength: %d."), Strength);
#endif

	OnColorBlindStrengthChanged.Broadcast(Strength);

	// Update ApplyColorBlindStrength() function binding to the OnApplySettings delegate.
	bool bSubscribe = !FMath::IsNearlyEqual(CurrentAccessibilitySettings.ColorBlindStrength, SaveData->AccessibilitySettings.ColorBlindStrength, FloatErrorTolerance);
	UPDATE_ON_APPLY_SETTINGS_DELEGATE(&UExtendedGameSettingsSubsystem::ApplyColorBlindStrength, bSubscribe);

#if !UE_BUILD_SHIPPING
	UE_LOG(LogExtendedGameSettings, Log, TEXT("ApplyColorBlindStrength() %s the OnApplySettings."),
		(bSubscribe ? TEXT("added to/updated in") : TEXT("removed from")));
#endif
}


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
	UE_LOG(LogExtendedGameSettings, Log, TEXT("Applying ColorBlindStrength: %d..."), CurrentAccessibilitySettings.ColorBlindStrength);
#endif

	// Notify OnColorBlindStrengthApplied.
	OnColorBlindStrengthApplied.Broadcast(CurrentAccessibilitySettings.ColorBlindStrength);
}
#pragma endregion