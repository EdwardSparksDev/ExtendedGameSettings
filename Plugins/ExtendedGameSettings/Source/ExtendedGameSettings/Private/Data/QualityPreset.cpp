// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/QualityPreset.h"
#include "ExtendedGameSettingsSubsystem.h"
#include "Data/EgsControlPanel.h"


/// <summary>
/// Applies the QualityPreset settings through the ExtendedGameSettingsSubsystem.
/// </summary>
/// <param name="Subsystem">The reference to the ExtendedGameSettingsSubsystem.</param>
void UQualityPreset::ApplyQualityPreset(UExtendedGameSettingsSubsystem *Subsystem)
{
	Subsystem->SetViewDistance(ViewDistance, false);
	Subsystem->SetAntiAliasingQuality(AntiAliasingQuality, false);
	Subsystem->SetPostProcessingQuality(PostProcessingQuality, false);
	Subsystem->SetShadowsQuality(ShadowsQuality, false);
	Subsystem->SetTexturesQuality(TexturesQuality, false);
	Subsystem->SetEffectsQuality(EffectsQuality, false);
	Subsystem->SetFoliageQuality(FoliageQuality, false);
	Subsystem->SetShadingQuality(ShadingQuality, false);
	Subsystem->SetGlobalIlluminationQuality(GlobalIlluminationQuality, false);
	Subsystem->SetReflectionsQuality(ReflectionsQuality, false);
	Subsystem->SetLandscapeQuality(LandscapeQuality, false);
}


/// <summary>
/// Checks if the current QualityPreset is active or not.
/// </summary>
/// <param name="Subsystem">The reference to the ExtendedGameSettingsSubsystem.</param>
/// <returns>True if the current QualityPreset is the active one. False otherwise.</returns>
bool UQualityPreset::IsActiveQualityPreset(UExtendedGameSettingsSubsystem *Subsystem)
{
	UEgsControlPanel *ControlPanel = Subsystem->GetControlPanel();
	if (!ControlPanel)
	{
		return false;
	}

	bool bIsActivePreset = ((ControlPanel->bViewDistance && ViewDistance == Subsystem->GetViewDistance()) || !ControlPanel->bViewDistance) &&
		((ControlPanel->bAntiAliasingQuality && AntiAliasingQuality == Subsystem->GetAntiAliasingQuality()) ||
			!ControlPanel->bAntiAliasingQuality) &&
		((ControlPanel->bPostProcessingQuality && PostProcessingQuality == Subsystem->GetPostProcessingQuality()) ||
			!ControlPanel->bPostProcessingQuality) &&
		((ControlPanel->bShadowsQuality && ShadowsQuality == Subsystem->GetShadowsQuality()) || !ControlPanel->bShadowsQuality) &&
		((ControlPanel->bTexturesQuality && TexturesQuality == Subsystem->GetTexturesQuality()) || !ControlPanel->bTexturesQuality) &&
		((ControlPanel->bEffectsQuality && EffectsQuality == Subsystem->GetEffectsQuality()) || !ControlPanel->bEffectsQuality) &&
		((ControlPanel->bFoliageQuality && FoliageQuality == Subsystem->GetFoliageQuality()) || !ControlPanel->bFoliageQuality) &&
		((ControlPanel->bShadingQuality && ShadingQuality == Subsystem->GetShadingQuality()) || !ControlPanel->bShadingQuality) &&
		((ControlPanel->bGlobalIlluminationQuality && GlobalIlluminationQuality == Subsystem->GetGlobalIlluminationQuality()) ||
			!ControlPanel->bGlobalIlluminationQuality) &&
		((ControlPanel->bReflectionsQuality && ReflectionsQuality == Subsystem->GetReflectionsQuality()) || !ControlPanel->bReflectionsQuality) &&
		((ControlPanel->bLandscapeQuality && LandscapeQuality == Subsystem->GetLandscapeQuality()) || !ControlPanel->bLandscapeQuality);

	return bIsActivePreset;
}