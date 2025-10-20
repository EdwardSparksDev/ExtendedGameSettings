// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EgsFunctionLibrary.generated.h"

class UExtendedGameSettingsSubsystem;
enum class EDisplayMode : uint8;


// This library contains all functions exposed by the ExtendedGameSettingsSubsystem.
UCLASS(meta = (DisplayName = "Extended Game Settings Library"))
class EXTENDEDGAMESETTINGS_API UEgsFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

#pragma region Graphics Settings

#pragma region Display Mode
	// Retrieves the current DisplayMode setting value.
	// WARNING: Returns even unapplied values, which may differ from saved ones.
	// @return The currently stored DisplayMode value.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Extended Game Settings|Graphics Settings|Display Mode",
		meta = (WorldContext = "WorldContextObject"))
	static EDisplayMode GetDisplayMode(UObject *WorldContextObject);

	// Sets a new DisplayMode value without applying it.
	// @param NewDisplayMode The new DisplayMode value to be set.
	UFUNCTION(BlueprintCallable, Category = "Extended Game Settings|Graphics Settings|Display Mode",
		meta = (WorldContext = "WorldContextObject"))
	static void SetDisplayMode(UObject *WorldContextObject, UPARAM(DisplayName = "Display Mode") EDisplayMode NewDisplayMode);
#pragma endregion

#pragma endregion



protected:

#pragma region Subsystem
	static UExtendedGameSettingsSubsystem *GetExtendedGameSettingsSubsystem(UObject *WorldContextObject);
#pragma endregion
};
