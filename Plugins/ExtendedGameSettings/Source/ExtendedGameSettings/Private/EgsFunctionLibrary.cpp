// Fill out your copyright notice in the Description page of Project Settings.

#include "EgsFunctionLibrary.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "ExtendedGameSettingsSubsystem.h"


#pragma region Subsystem
/// <summary>
/// Wrapper function to return a reference to the ExtendedGameSettingsSubsystem.
/// </summary>
/// <param name="WorldContextObject">Reference to the object calling the function.</param>
/// <returns>Reference to the ExtendedGameSettingsSubsystem.</returns>
UExtendedGameSettingsSubsystem *UEgsFunctionLibrary::GetExtendedGameSettingsSubsystem(UObject *WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	// Get the world from the context object.
	UWorld *World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// Get the GameInstance and then the Subsystem.
	UGameInstance *GameInstance = World->GetGameInstance();
	if (!GameInstance)
	{
		return nullptr;
	}

	return GameInstance->GetSubsystem<UExtendedGameSettingsSubsystem>();
}
#pragma endregion


#pragma region Graphics Settings

#pragma region Display Mode
/// <summary>
/// Retrieves the current DisplayMode setting value.
/// WARNING: This will also return unapplied settings, which may differ from saved ones.
/// </summary>
/// <param name="WorldContextObject">Reference to the object calling the function.</param>
/// <returns>The current stored DisplayMode value.</returns>
EDisplayMode UEgsFunctionLibrary::GetDisplayMode(UObject *WorldContextObject)
{
	UExtendedGameSettingsSubsystem *Subsystem = GetExtendedGameSettingsSubsystem(WorldContextObject);
	if (IsValid(Subsystem))
	{
		return Subsystem->GetDisplayMode();
	}

	return EDisplayMode::Fullscreen;
}


/// <summary>
/// Sets a new DisplayMode value in the ExtendedGameSettingsSubsystem if it differs from the saved one.
/// </summary>
/// <param name="WorldContextObject">Reference to the object calling the function.</param>
/// <param name="NewDisplayMode">The new DisplayMode value to set.</param>
void UEgsFunctionLibrary::SetDisplayMode(UObject *WorldContextObject, EDisplayMode NewDisplayMode)
{
	UExtendedGameSettingsSubsystem *Subsystem = GetExtendedGameSettingsSubsystem(WorldContextObject);
	if (IsValid(Subsystem))
	{
		Subsystem->SetDisplayMode(NewDisplayMode);
	}
}
#pragma endregion

#pragma endregion