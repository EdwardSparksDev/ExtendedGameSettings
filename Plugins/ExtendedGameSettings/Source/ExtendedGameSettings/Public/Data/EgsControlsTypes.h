#pragma once

#include "CoreMinimal.h"
#include "EgsControlsTypes.generated.h"


USTRUCT(BlueprintType)
struct FEgsControlsSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Controls Settings")
	float MouseHorizontalSensitivity = 1.f;

	UPROPERTY(BlueprintReadWrite, Category = "Controls Settings")
	float MouseVerticalSensitivity = 1.f;

	UPROPERTY(BlueprintReadWrite, Category = "Controls Settings")
	bool bInvertMouseY = false;
};