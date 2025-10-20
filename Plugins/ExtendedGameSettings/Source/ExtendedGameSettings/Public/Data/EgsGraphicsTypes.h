#pragma once

#include "CoreMinimal.h"
#include "EgsGraphicsTypes.generated.h"


UENUM(BlueprintType)
enum class EDisplayMode : uint8
{
	Fullscreen,
	Borderless_Window,
	Windowed
};


UENUM(BlueprintType)
enum class EViewDistanceMode : uint8
{
	Near,
	Medium,
	Far,
	Epic,
	Cinematic
};


UENUM(BlueprintType)
enum class EEngineScalabilityMode : uint8
{
	Low,
	Medium,
	High,
	Epic,
	Cinematic
};


USTRUCT(BlueprintType)
struct FEgsGraphicsSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EDisplayMode DisplayMode = EDisplayMode::Fullscreen;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	FIntPoint ScreenResolution = FIntPoint(0, 0);

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	bool bVSync = false;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	int FrameRateLimit = 0;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	float Gamma = 2.2f;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	bool bRayTracing = false;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EViewDistanceMode ViewDistance = EViewDistanceMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode AntiAliasingQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode PostProcessingQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode ShadowsQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode GlobalIlluminationQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode ReflectionsQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode TexturesQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode EffectsQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode FoliageQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode ShadingQuality = EEngineScalabilityMode::Epic;

	UPROPERTY(BlueprintReadWrite, Category = "Graphics Settings")
	EEngineScalabilityMode LandscapeQuality = EEngineScalabilityMode::Epic;
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDisplayModeNotify, EDisplayMode, DisplayMode);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FScreenResolutionNotify, int32, Width, int32, Height);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBoolNotify, bool, bEnable);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FIntNotify, int32, Value);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FFloatNotify, float, Value);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FViewDistanceNotify, EViewDistanceMode, ViewDistanceMode);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEngineScalabilityNotify, EEngineScalabilityMode, EngineScalabilityMode);