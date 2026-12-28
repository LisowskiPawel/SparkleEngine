// Exposure defaults and the values a viewport can override.

#pragma once

#include <cstdint>

enum class EngineExposureMode : std::uint8_t
{
	Manual,
	Automatic,
};

// EV100 is the exposure value of a camera at ISO 100: about 15 in full sun, 8 in a lit room and 0 by street light.
struct EngineExposureSettings final
{
	EngineExposureMode Mode = EngineExposureMode::Automatic;
	float ManualEv100 = 13.0f;
	float Compensation = 0.0f;
	float TargetLuminance = 0.18f;
	float MinimumEv100 = -10.0f;
	float MaximumEv100 = 20.0f;
	float AdaptationSpeedUp = 3.0f;
	float AdaptationSpeedDown = 1.0f;

	bool operator==(const EngineExposureSettings&) const noexcept = default;
};

struct ViewportExposureOverrides final
{
	EngineExposureSettings Values;
	bool bOverrideMode = false;
	bool bOverrideManualEv100 = false;
	bool bOverrideCompensation = false;
	bool bOverrideTargetLuminance = false;
	bool bOverrideMinimumEv100 = false;
	bool bOverrideMaximumEv100 = false;
	bool bOverrideAdaptationSpeedUp = false;
	bool bOverrideAdaptationSpeedDown = false;

	bool operator==(const ViewportExposureOverrides&) const noexcept = default;
};
