#pragma once

#include "CoreMinimal.h"
#include "EgsAudioTypes.generated.h"


USTRUCT(BlueprintType)
struct FAudioVolumeConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	FName AudioVolumeID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings", meta = (ClampMin = "0"))
	float BaseVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings", meta = (ClampMin = "0"))
	FVector2D VolumeRange = FVector2D(0.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio Settings")
	bool bDisplayInMenu = true;
};


USTRUCT(BlueprintType)
struct FEgsAudioSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Audio Settings")
	TMap<FName, float> AudioVolumesValues;

	UPROPERTY(BlueprintReadWrite, Category = "Audio Settings")
	bool bMuteOnFocusLoss = true;
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAudioVolumeNotify, FName, AudioVolumeID, float, Value);