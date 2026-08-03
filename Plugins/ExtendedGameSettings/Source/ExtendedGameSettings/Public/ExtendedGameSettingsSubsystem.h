// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/EgsAudioTypes.h"
#include "Data/EgsControlsTypes.h"
#include "Data/EgsGraphicsTypes.h"
#include "Data/EgsAccessibilityTypes.h"
#include "ExtendedGameSettingsSubsystem.generated.h"

class UEgsSaveData;
class UEgsControlPanel;


UENUM(BlueprintType)
enum class ESaveError : uint8
{
	SaveDataReadError,
	SaveDataCreationError,
	SaveDataWriteError,
	SaveDataStoreError
};


UENUM(BlueprintType)
enum class ESettingsTransferMode : uint8
{
	SaveToSubsystem,
	SubsystemToSave
};


// Multicast delegate to directly apply all subscribed settings.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FApplySettingsNotify);


UCLASS()
class EXTENDEDGAMESETTINGS_API UExtendedGameSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase &Collection) override;


#pragma region Subsystem
	// Returns the pointer to the EGSControlPanel.
	// @return The pointer to the EGSControlPanel.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	UEgsControlPanel *GetControlPanel() const;

	// Applies all unapplied settings and optionally auto-saves to disk or forcefully applies them.
	// @param bAutoSave If true, automatically saves settings to disk after applying them.
	// @param bForceApply If true, forces settings to apply even if no unapplied settings are found.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void ApplySettings(bool bAutoSave = false, bool bForceApply = false);

	// Returns if there are any unapplied settings.
	// @return True if there are unapplied settings, false otherwise.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	bool HasUnappliedSettings() const;

	// Restores unapplied settings to their applied value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void DiscardChanges();

	// Restores unapplied audio settings to their applied value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void DiscardAudioChanges();

	// Restores unapplied controls settings to their applied value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void DiscardControlsChanges();

	// Restores unapplied graphics settings to their applied value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void DiscardGraphicsChanges();

	// Restores unapplied accessibility settings to their applied value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void DiscardAccessibilityChanges();

	// Restores all default settings values without applying them.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void RestoreDefaults();

	// Restores audio default settings values without applying them.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void RestoreAudioDefaults();

	// Restores controls default settings values without applying them.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void RestoreControlsDefaults();

	// Restores graphics default settings values without applying them.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void RestoreGraphicsDefaults();

	// Restores accessibility default settings values without applying them.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings")
	void RestoreAccessibilityDefaults();
#pragma endregion


#pragma region Audio Settings
	// Retrieves the current AudioVolume setting value associated to the given ID.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @param AudioVolumeID The ID associated to the requested value.
	// @return The specified AudioVolume current volume. Returns -1 if the ID doesn't exist.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Audio Settings|Audio Volumes")
	float GetAudioVolume(FName AudioVolumeID) const;

	// Tries to set a new AudioVolume value (associated to the given ID) without applying it.
	// @param AudioVolumeID The ID associated to the value to be modified.
	// @param Value The new volume to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Audio Settings|Audio Volumes")
	void SetAudioVolume(FName AudioVolumeID, float Value);

	// Delegate for notifying when an AudioVolume value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Audio Settings|Audio Volumes")
	FAudioVolumeNotify OnAudioVolumeChanged;


	// Retrieves the current MuteOnFocusLoss setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored MuteOnFocusLoss value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Audio Settings|Mute On Focus Loss")
	bool GetMuteOnFocusLoss() const;

	// Enables/disables audio from being played while the game is unfocused.
	// @param bEnable Whether to enable or disable MuteOnFocusLoss.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Audio Settings|Mute On Focus Loss")
	void SetMuteOnFocusLoss(bool bEnable);

	// Delegate for notifying when MuteOnFocusLoss value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Audio Settings|Mute On Focus Loss")
	FBoolNotify OnMuteOnFocusLossChanged;

	// Delegate for notifying when a new MuteOnFocusLoss value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Audio Settings|Mute On Focus Loss")
	FBoolNotify OnMuteOnFocusLossApplied;
#pragma endregion


#pragma region Controls Settings
	// Retrieves the current MouseHorizontalSensitivity setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored MouseHorizontalSensitivity value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	float GetMouseHorizontalSensitivity() const;

	// Sets a new MouseHorizontalSensitivity without applying it.
	// @param Value The new MouseHorizontalSensitivity to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	void SetMouseHorizontalSensitivity(float Value);

	// Delegate for notifying when MouseHorizontalSensitivity value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	FFloatNotify OnMouseHorizontalSensitivityChanged;

	// Delegate for notifying when a new MouseHorizontalSensitivity value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	FFloatNotify OnMouseHorizontalSensitivityApplied;

	// Retrieves the current MouseVerticalSensitivity setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored MouseVerticalSensitivity value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	float GetMouseVerticalSensitivity() const;

	// Sets a new MouseVerticalSensitivity without applying it.
	// @param Value The new MouseVerticalSensitivity to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	void SetMouseVerticalSensitivity(float Value);

	// Delegate for notifying when MouseVerticalSensitivity value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	FFloatNotify OnMouseVerticalSensitivityChanged;

	// Delegate for notifying when a new MouseVerticalSensitivity value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Mouse Sensitivity")
	FFloatNotify OnMouseVerticalSensitivityApplied;


	// Retrieves the current InvertMouseY setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored InvertMouseY value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Invert Mouse Y")
	bool GetInvertMouseY() const;

	// Sets a new InvertMouseY without applying it.
	// @param bEnable The new InvertMouseY to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Controls Settings|Invert Mouse Y")
	void SetInvertMouseY(bool bEnable);

	// Delegate for notifying when InvertMouseY value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Invert Mouse Y")
	FBoolNotify OnInvertMouseYChanged;

	// Delegate for notifying when a new InvertMouseY value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Controls Settings|Invert Mouse Y")
	FBoolNotify OnInvertMouseYApplied;
#pragma endregion


#pragma region Graphics Settings
	// Retrieves the current DisplayMode setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored DisplayMode value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Display Mode")
	EDisplayMode GetDisplayMode() const;

	// Sets a new DisplayMode value without applying it.
	// @param NewDisplayMode The new DisplayMode value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Display Mode")
	void SetDisplayMode(UPARAM(DisplayName = "Display Mode") EDisplayMode NewDisplayMode);

	// Delegate for notifying when DisplayMode value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Display Mode")
	FDisplayModeNotify OnDisplayModeChanged;

	// Delegate for notifying when a new DisplayMode value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Display Mode")
	FDisplayModeNotify OnDisplayModeApplied;


	// Retrieves the current ScreenResolution setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ScreenResolution value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Screen Resolution")
	FIntPoint GetScreenResolution() const;

	// Attempts to set a new ScreenResolution value without applying it.
	// If the specified ScreenResolution is not supported by the system, the function will fail and return false.
	// WARNING: ScreenResolution can't be changed while DisplayMode is in BorderlessWindow mode.
	// @param NewScreenResolution The new ScreenResolution value to be set.
	// @return True if the given ScreenResolution was successfully set; false if it is unsupported.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Screen Resolution")
	bool SetScreenResolution(UPARAM(DisplayName = "Screen Resolution") FIntPoint NewScreenResolution);

	// Delegate for notifying when ScreenResolution value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Screen Resolution")
	FScreenResolutionNotify OnScreenResolutionChanged;

	// Delegate for notifying when a new ScreenResolution value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Screen Resolution")
	FScreenResolutionNotify OnScreenResolutionApplied;


	// Retrieves the current VSync setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored VSync value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|VSync")
	bool GetVSync() const;

	// Enables/disables VSync without applying it.
	// @param bEnable Whether to enable or disable VSync.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|VSync")
	void SetVSync(bool bEnable);

	// Delegate for notifying when VSync value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|VSync")
	FBoolNotify OnVSyncChanged;

	// Delegate for notifying when a new VSync value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|VSync")
	FBoolNotify OnVSyncApplied;


	// Retrieves the current FrameRateLimit setting value. 
	// Returns 0 if no limit is applied.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored FrameRateLimit value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Frame Rate Limit")
	int GetFrameRateLimit() const;

	// Sets a new FrameRateLimit without applying it.
	// To remove any FrameRateLimit set its value to 0.
	// @param NewFrameRateLimit The new FrameRateLimit to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Frame Rate Limit")
	void SetFrameRateLimit(UPARAM(DisplayName = "Frame Rate Limit") int NewFrameRateLimit);

	// Delegate for notifying when FrameRateLimit value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Frame Rate Limit")
	FIntNotify OnFrameRateLimitChanged;

	// Delegate for notifying when a new FrameRateLimit value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Frame Rate Limit")
	FIntNotify OnFrameRateLimitApplied;


	// Retrieves the current Gamma setting value. 
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored Gamma value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Gamma")
	float GetGamma() const;

	// Sets a new Gamma value without applying it (changes will be immediately visible though).
	// @param NewFrameRateLimit The new FrameRateLimit to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Gamma")
	void SetGamma(float Value);

	// Delegate for notifying when Gamma value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Gamma")
	FFloatNotify OnGammaChanged;

	// Delegate for notifying when a new Gamma value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Gamma")
	FFloatNotify OnGammaApplied;


	// Retrieves the current RayTracing setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored RayTracing value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Ray Tracing")
	bool GetRayTracing() const;

	// Enables/disables RayTracing without applying it.
	// @param bEnable Whether to enable or disable RayTracing.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Ray Tracing")
	void SetRayTracing(bool bEnable);

	// Returns whether or not RayTracing is supported by the system.
	// @return True if RayTracing is supported by the system. False otherwise.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Ray Tracing")
	bool IsRayTracingSupported() const;

	// Delegate for notifying when RayTracing value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Ray Tracing")
	FBoolNotify OnRayTracingChanged;

	// Delegate for notifying when a new RayTracing value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Ray Tracing")
	FBoolNotify OnRayTracingApplied;


	// Returns the currently selected QualityPreset index, or -1 if no preset has been selected.
	// @return The index of the currently stored QualityPreset.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Quality Preset")
	int GetQualityPreset() const;

	// Attempts to select the QualityPreset at the given index.
	// If the specified index is invalid, the function will fail and return false.
	// @param Index The index of the QualityPreset to be set.
	// @return True if the QualityPreset was successfully set; false otherwise.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Quality Preset")
	bool SetQualityPreset(int Index);

	// Tries to retrieve all available QualityPresets setup in the ControlPanel data asset.
	// WARNING: will return an empty array if the ControlPanel is unavailable.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Extended Game Settings|Graphics Settings|Quality Preset")
	void GetAvailableQualityPresets(TArray<UQualityPreset *> &Presets);

	// Delegate for notifying when the selected QualityPreset changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Quality Preset")
	FIntNotify OnQualityPresetChanged;


	// Retrieves the current ViewDistance setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ViewDistance value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|View Distance")
	EViewDistanceMode GetViewDistance() const;

	// Sets a new ViewDistance value without applying it.
	// @param NewViewDistanceMode The new ViewDistance value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|View Distance",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetViewDistance(UPARAM(DisplayName = "View Distance") EViewDistanceMode NewViewDistance, bool bUpdateQualityPreset = true);

	// Delegate for notifying when ViewDistance value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|View Distance")
	FViewDistanceNotify OnViewDistanceChanged;

	// Delegate for notifying when a new ViewDistance value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|View Distance")
	FViewDistanceNotify OnViewDistanceApplied;


	// Retrieves the current AntiAliasingQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored AntiAliasingQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Anti-Aliasing Quality")
	EEngineScalabilityMode GetAntiAliasingQuality() const;

	// Sets a new AntiAliasingQuality value without applying it.
	// @param NewAntiAliasingQuality The new AntiAliasingQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Anti-Aliasing Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetAntiAliasingQuality(UPARAM(DisplayName = "Anti-Aliasing Quality") EEngineScalabilityMode NewAntiAliasingQuality,
		bool bUpdateQualityPreset = true);

	// Delegate for notifying when AntiAliasingQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Anti-Aliasing Quality")
	FEngineScalabilityNotify OnAntiAliasingQualityChanged;

	// Delegate for notifying when a new AntiAliasingQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Anti-Aliasing Quality")
	FEngineScalabilityNotify OnAntiAliasingQualityApplied;


	// Retrieves the current PostProcessingQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored PostProcessingQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Post Processing Quality")
	EEngineScalabilityMode GetPostProcessingQuality() const;

	// Sets a new PostProcessingQuality value without applying it.
	// @param NewPostProcessingQuality The new PostProcessingQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Post Processing Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetPostProcessingQuality(UPARAM(DisplayName = "Post Processing Quality") EEngineScalabilityMode NewPostProcessingQuality,
		bool bUpdateQualityPreset = true);

	// Delegate for notifying when PostProcessingQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Post Processing Quality")
	FEngineScalabilityNotify OnPostProcessingQualityChanged;

	// Delegate for notifying when a new PostProcessingQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Post Processing Quality")
	FEngineScalabilityNotify OnPostProcessingQualityApplied;


	// Retrieves the current ShadowsQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ShadowsQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Shadows Quality")
	EEngineScalabilityMode GetShadowsQuality() const;

	// Sets a new ShadowsQuality value without applying it.
	// @param NewShadowsQuality The new ShadowsQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Shadows Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetShadowsQuality(UPARAM(DisplayName = "Shadows Quality") EEngineScalabilityMode NewShadowsQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when ShadowsQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Shadows Quality")
	FEngineScalabilityNotify OnShadowsQualityChanged;

	// Delegate for notifying when a new ShadowsQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Shadows Quality")
	FEngineScalabilityNotify OnShadowsQualityApplied;


	// Retrieves the current GlobalIlluminationQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored GlobalIlluminationQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Global Illumination Quality")
	EEngineScalabilityMode GetGlobalIlluminationQuality() const;

	// Sets a new GlobalIlluminationQuality value without applying it.
	// @param NewGlobalIlluminationQuality The new GlobalIlluminationQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Global Illumination Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetGlobalIlluminationQuality(UPARAM(DisplayName = "Global Illumination Quality") EEngineScalabilityMode NewGlobalIlluminationQuality,
		bool bUpdateQualityPreset = true);

	// Delegate for notifying when GlobalIlluminationQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Global Illumination Quality")
	FEngineScalabilityNotify OnGlobalIlluminationQualityChanged;

	// Delegate for notifying when a new GlobalIlluminationQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Global Illumination Quality")
	FEngineScalabilityNotify OnGlobalIlluminationQualityApplied;


	// Retrieves the current ReflectionsQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ReflectionsQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Reflections Quality")
	EEngineScalabilityMode GetReflectionsQuality() const;

	// Sets a new ReflectionsQuality value without applying it.
	// @param NewReflectionsQuality The new ReflectionsQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Reflections Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetReflectionsQuality(UPARAM(DisplayName = "Reflections Quality") EEngineScalabilityMode NewReflectionsQuality,
		bool bUpdateQualityPreset = true);

	// Delegate for notifying when ReflectionsQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Reflections Quality")
	FEngineScalabilityNotify OnReflectionsQualityChanged;

	// Delegate for notifying when a new ReflectionsQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Reflections Quality")
	FEngineScalabilityNotify OnReflectionsQualityApplied;


	// Retrieves the current TexturesQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored TexturesQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Textures Quality")
	EEngineScalabilityMode GetTexturesQuality() const;

	// Sets a new TexturesQuality value without applying it.
	// @param NewTexturesQuality The new TexturesQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Textures Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetTexturesQuality(UPARAM(DisplayName = "Textures Quality") EEngineScalabilityMode NewTexturesQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when TexturesQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Textures Quality")
	FEngineScalabilityNotify OnTexturesQualityChanged;

	// Delegate for notifying when a new TexturesQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Textures Quality")
	FEngineScalabilityNotify OnTexturesQualityApplied;


	// Retrieves the current EffectsQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored EffectsQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Effects Quality")
	EEngineScalabilityMode GetEffectsQuality() const;

	// Sets a new EffectsQuality value without applying it.
	// @param NewEffectsQuality The new EffectsQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Effects Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetEffectsQuality(UPARAM(DisplayName = "Effects Quality") EEngineScalabilityMode NewEffectsQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when EffectsQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Effects Quality")
	FEngineScalabilityNotify OnEffectsQualityChanged;

	// Delegate for notifying when a new EffectsQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Effects Quality")
	FEngineScalabilityNotify OnEffectsQualityApplied;


	// Retrieves the current FoliageQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored FoliageQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Foliage Quality")
	EEngineScalabilityMode GetFoliageQuality() const;

	// Sets a new FoliageQuality value without applying it.
	// @param NewFoliageQuality The new FoliageQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Foliage Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetFoliageQuality(UPARAM(DisplayName = "Foliage Quality") EEngineScalabilityMode NewFoliageQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when FoliageQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Foliage Quality")
	FEngineScalabilityNotify OnFoliageQualityChanged;

	// Delegate for notifying when a new FoliageQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Foliage Quality")
	FEngineScalabilityNotify OnFoliageQualityApplied;


	// Retrieves the current ShadingQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ShadingQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Shading Quality")
	EEngineScalabilityMode GetShadingQuality() const;

	// Sets a new ShadingQuality value without applying it.
	// @param NewShadingQuality The new ShadingQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Shading Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetShadingQuality(UPARAM(DisplayName = "Shading Quality") EEngineScalabilityMode NewShadingQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when ShadingQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Shading Quality")
	FEngineScalabilityNotify OnShadingQualityChanged;

	// Delegate for notifying when a new ShadingQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Shading Quality")
	FEngineScalabilityNotify OnShadingQualityApplied;


	// Retrieves the current LandscapeQuality setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored LandscapeQuality value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Landscape Quality")
	EEngineScalabilityMode GetLandscapeQuality() const;

	// Sets a new LandscapeQuality value without applying it.
	// @param NewLandscapeQuality The new LandscapeQuality value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Landscape Quality",
		meta = (InternalUseParam = "bUpdateQualityPreset"))
	void SetLandscapeQuality(UPARAM(DisplayName = "Landscape Quality") EEngineScalabilityMode NewLandscapeQuality, bool bUpdateQualityPreset = true);

	// Delegate for notifying when LandscapeQuality value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Landscape Quality")
	FEngineScalabilityNotify OnLandscapeQualityChanged;

	// Delegate for notifying when a new LandscapeQuality value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Graphics Settings|Landscape Quality")
	FEngineScalabilityNotify OnLandscapeQualityApplied;
#pragma endregion


#pragma region Accessibility Settings
	// Retrieves the current ColorBlindMode setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ColorBlindMode value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Mode")
	EColorBlindMode GetColorBlindMode() const;

	// Sets a new ColorBlindMode value without applying it.
	// @param NewColorBlindMode The new ColorBlindMode value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Mode")
	void SetColorBlindMode(UPARAM(DisplayName = "Color Blind Mode") EColorBlindMode NewColorBlindMode);

	// Delegate for notifying when ColorBlindMode value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Mode")
	FColorBlindModeNotify OnColorBlindModeChanged;

	// Delegate for notifying when a new ColorBlindMode value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Mode")
	FColorBlindModeNotify OnColorBlindModeApplied;


	// Retrieves the current ColorBlindStrength setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored ColorBlindStrength value.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Strength")
	int32 GetColorBlindStrength() const;

	// Sets a new ColorBlindStrength value without applying it.
	// @param Strength The new ColorBlindStrength value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Strength")
	void SetColorBlindStrength(int32 Strength);

	// Delegate for notifying when ColorBlindStrength value changes.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Strength")
	FIntNotify OnColorBlindStrengthChanged;

	// Delegate for notifying when a new ColorBlindStrength value gets applied.
	UPROPERTY(BlueprintAssignable, Category = "Extended Game Settings|Accessibility Settings|Color Blind Strength")
	FIntNotify OnColorBlindStrengthApplied;
#pragma endregion



protected:

#pragma region Subsystem
	static constexpr float FloatErrorTolerance = 0.0001f;

	// Static support variables.
	static const FString SaveSlotName;
	static constexpr int32 SaveSlotIndex = 0;
	static const FString ControlPanelPath;

	// Stores all saved and applied settings.
	UPROPERTY()
	UEgsSaveData *SaveData = nullptr;

	// Contains all game settings configurations set by the user. Gets loaded during initialization.
	UPROPERTY()
	UEgsControlPanel *ControlPanel = nullptr;

	// Settings holder structs.
	FEgsAudioSettings CurrentAudioSettings;
	FEgsControlsSettings CurrentControlsSettings;
	FEgsGraphicsSettings CurrentGraphicsSettings;
	FEgsAccessibilitySettings CurrentAccessibilitySettings;

	// QualityPreset needs to be calculated at runtime, hence why is not saved and included in UEgsSaveData.
	int CurrentQualityPreset = -1;

	// Multicast delegates to store all unapplied settings' Apply functions.
	FApplySettingsNotify OnApplySettings;
	FApplySettingsNotify OnApplyGameUserSettings;

	// Tracks if any settings from Unreal's GameUserSettings has been edited.
	bool bGameUserSettingsChanged = false;


	void InitializeSettings();
	void InitializeSubsystem();
	void PostInitializeSettings();

	void LoadSettingsFromDisk();
	void CreateAndSaveNewSettingsData();
	void SaveSettingsToDisk();
	void ValidateAndTransferSettings(ESettingsTransferMode TransferMode);
	bool IsSubsystemInitialized() const;
	void HandleSaveError(ESaveError ErrorCode);

	void ForceApplySettings();
#pragma endregion


#pragma region Audio Settings
	void InitializeAudioVolumes();

	void InitializeAudioVolumesSoundMix();

	UFUNCTION()
	void ApplyAudioVolumes();


	UFUNCTION()
	void ApplyMuteOnFocusLoss();
#pragma endregion


#pragma region Controls Settings
	UFUNCTION()
	void ApplyMouseHorizontalSensitivity();

	UFUNCTION()
	void ApplyMouseVerticalSensitivity();


	UFUNCTION()
	void ApplyInvertMouseY();
#pragma endregion


#pragma region Graphics Settings
	UFUNCTION()
	void ApplyDisplayMode();

	UFUNCTION()
	void NotifyApplyDisplayMode();


	void InitializeScreenResolution();

	UFUNCTION()
	void ApplyScreenResolution();

	UFUNCTION()
	void NotifyApplyScreenResolution();


	UFUNCTION()
	void ApplyVSync();

	UFUNCTION()
	void NotifyApplyVSync();


	UFUNCTION()
	void ApplyFrameRateLimit();

	UFUNCTION()
	void NotifyApplyFrameRateLimit();


	void InitializeGamma();

	UFUNCTION()
	void ApplyGamma();


	UFUNCTION()
	void ApplyRayTracing();


	bool IsValidQualityPresetIndex(int Index) const;

	void UpdateSelectedQualityPreset(bool bSendNotify = true);


	UFUNCTION()
	void ApplyViewDistance();

	UFUNCTION()
	void NotifyApplyViewDistance();


	UFUNCTION()
	void ApplyAntiAliasingQuality();

	UFUNCTION()
	void NotifyApplyAntiAliasingQuality();


	UFUNCTION()
	void ApplyPostProcessingQuality();

	UFUNCTION()
	void NotifyApplyPostProcessingQuality();


	UFUNCTION()
	void ApplyShadowsQuality();

	UFUNCTION()
	void NotifyApplyShadowsQuality();


	UFUNCTION()
	void ApplyGlobalIlluminationQuality();

	UFUNCTION()
	void NotifyApplyGlobalIlluminationQuality();


	UFUNCTION()
	void ApplyReflectionsQuality();

	UFUNCTION()
	void NotifyApplyReflectionsQuality();


	UFUNCTION()
	void ApplyTexturesQuality();

	UFUNCTION()
	void NotifyApplyTexturesQuality();


	UFUNCTION()
	void ApplyEffectsQuality();

	UFUNCTION()
	void NotifyApplyEffectsQuality();


	UFUNCTION()
	void ApplyFoliageQuality();

	UFUNCTION()
	void NotifyApplyFoliageQuality();


	UFUNCTION()
	void ApplyShadingQuality();

	UFUNCTION()
	void NotifyApplyShadingQuality();


	UFUNCTION()
	void ApplyLandscapeQuality();
#pragma endregion


#pragma region Accessibility Settings
	UFUNCTION()
	void ApplyColorBlindMode();


	UFUNCTION()
	void ApplyColorBlindStrength();
#pragma endregion
};