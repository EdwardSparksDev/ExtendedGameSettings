#pragma once

#include "CoreMinimal.h"
#include "EgsAccessibilityTypes.generated.h"


UENUM(BlueprintType)
enum class EColorBlindMode : uint8
{
	None,
	Deuteranope,
	Protanope,
	Tritanope
};


USTRUCT(BlueprintType)
struct FEgsAccessibilitySettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Audio Settings")
	EColorBlindMode ColorBlindMode = EColorBlindMode::None;

	UPROPERTY(BlueprintReadWrite, Category = "Audio Settings")
	int32 ColorBlindStrength = 0;
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FColorBlindModeNotify, EColorBlindMode, ColorBlindMode);