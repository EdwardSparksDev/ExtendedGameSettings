// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/EgsControlPanel.h"


#pragma region Engine
#if WITH_EDITOR
void UEgsControlPanel::PostEditChangeProperty(FPropertyChangedEvent &PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FName PropertyName = (PropertyChangedEvent.Property != nullptr) ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	FName MemberPropertyName = (PropertyChangedEvent.MemberProperty != nullptr) ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UEgsControlPanel, AudioVolumes) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(FAudioVolumeConfig, AudioVolumeID))
	{
		FilterAudioVolumesIdDuplicates();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(FAudioVolumeConfig, BaseVolume) ||
		(MemberPropertyName == GET_MEMBER_NAME_CHECKED(UEgsControlPanel, AudioVolumes) &&
			(PropertyName == GET_MEMBER_NAME_CHECKED(FVector2D, X) ||
				PropertyName == GET_MEMBER_NAME_CHECKED(FVector2D, Y))))
	{
		FilterAudioVolumes();
	}
}
#endif


void UEgsControlPanel::BeginPlay()
{
	FilterInvalidAudioVolumes();

	FilterStandardFramerates();
	FilterQualityPresets();
}
#pragma endregion


#pragma region Settings

#pragma region Audio Settings

#pragma region Audio Volumes
/// <summary>
/// Checks if the given id exists in the set up AudioVolumes.
/// </summary>
/// <param name="AudioVolumeID">The AudioVolumeID to check.</param>
/// <returns>True if the given id exists in the set up AudioVolumes.</returns>
bool UEgsControlPanel::GetAudioVolumeConfig(FName AudioVolumeID, FAudioVolumeConfig &Config)
{
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : AudioVolumes)
	{
		if (Pair.Value.AudioVolumeID == AudioVolumeID)
		{
			Config = Pair.Value;
			return true;
		}
	}

	return false;
}


/// <summary>
/// Returns the SoundClass associated to the given AudioVolumeID (if present).
/// </summary>
/// <param name="AudioVolumeID">The AudioVolumeID to be retrieved.</param>
/// <returns>The SoundClass associated to the given AudioVolumeID if present. Otherwise returns nullptr.</returns>
USoundClass *UEgsControlPanel::GetAudioVolumeSoundClass(FName AudioVolumeID)
{
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : AudioVolumes)
	{
		if (Pair.Value.AudioVolumeID == AudioVolumeID)
		{
			return Pair.Key;
		}
	}

	return nullptr;
}
#pragma endregion

#pragma endregion

#pragma endregion


#pragma region Filters

#pragma region Audio Settings
/// <summary>
/// Prevents the creation of duplicates between the AudioVolumes IDs.
/// </summary>
void UEgsControlPanel::FilterAudioVolumesIdDuplicates()
{
	if (AudioVolumes.IsEmpty())
	{
		return;
	}

	TSet<FString> UniqueIDs;

	// Check for duplicated names and add a numeric suffix.
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : AudioVolumes)
	{
		FString BaseID = Pair.Value.AudioVolumeID.ToString().TrimStartAndEnd();
		if (BaseID.IsEmpty())
		{
			BaseID = TEXT("None");
		}

		FString CurrentID = BaseID;
		int32 Suffix = 1;

		int32 SpaceIndex;
		CurrentID.FindLastChar(' ', SpaceIndex);
		while (UniqueIDs.Contains(CurrentID))
		{
			FString CurrentIDPrefix = CurrentID.Left(SpaceIndex);
			FString CurrentIDSuffix = CurrentID.RightChop(SpaceIndex + 1);
			if (CurrentIDSuffix.IsNumeric())
			{
				CurrentID = FString::Printf(TEXT("%s %d"), CurrentIDSuffix.IsNumeric() ? *CurrentIDPrefix : *BaseID, Suffix++);
			}
		}

		UniqueIDs.Add(CurrentID);
		Pair.Value.AudioVolumeID = FName(*CurrentID);
	}
}


/// <summary>
/// Prevents invalid audio volume values.
/// </summary>
void UEgsControlPanel::FilterAudioVolumes()
{
	for (TPair<USoundClass *, FAudioVolumeConfig> &Pair : AudioVolumes)
	{
		if (Pair.Value.VolumeRange.X > Pair.Value.VolumeRange.Y)
		{
			Pair.Value.VolumeRange.X = Pair.Value.VolumeRange.Y;
		}

		Pair.Value.BaseVolume = FMath::Clamp(Pair.Value.BaseVolume, Pair.Value.VolumeRange.X, Pair.Value.VolumeRange.Y);
	}
}


/// <summary>
/// Removes a possible invalid AudioVolume that has been left to nullptr.
/// </summary>
void UEgsControlPanel::FilterInvalidAudioVolumes()
{
	if (AudioVolumes.IsEmpty())
	{
		return;
	}

	AudioVolumes.Remove(nullptr);
}
#pragma endregion


#pragma region Graphics Settings
/// <summary>
/// Removes invalid frame rates (value < 1 and duplicates) and sorts them in ascending order.
/// </summary>
void UEgsControlPanel::FilterStandardFramerates()
{
	// Remove values < 1.
	StandardFrameRates.RemoveAll([](int Value)
		{
			return Value < 1;
		});

	// Sort the array first, then remove duplicates.
	StandardFrameRates.Sort();

	// Finally remove duplicates.
	for (int I = 0; I < StandardFrameRates.Num() - 1; I++)
	{
		if (StandardFrameRates[I] == StandardFrameRates[I + 1])
		{
			StandardFrameRates.RemoveAt(I);
			I--;
		}
	}
}


/// <summary>
/// Removes invalid QualityPreset instances (nullptr and duplicates).
/// </summary>
void UEgsControlPanel::FilterQualityPresets()
{
	const UQualityPreset *CurrentPreset;
	for (int I = 0; I < QualityPresets.Num(); I++)
	{
		CurrentPreset = QualityPresets[I];

		// Remove invalid instances.
		if (!IsValid(CurrentPreset))
		{
			QualityPresets.RemoveAt(I);
			I--;
		}
		else
		{
			// Check for duplicates.
			for (int J = I + 1; J < QualityPresets.Num(); J++)
			{
				// Remove duplicates.
				if (QualityPresets[J] == CurrentPreset)
				{
					QualityPresets.RemoveAt(J);
					J--;
				}
			}
		}
	}
}
#pragma endregion

#pragma endregion