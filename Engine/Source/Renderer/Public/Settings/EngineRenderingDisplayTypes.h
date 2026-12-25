// Tone-mapping and exposure values shared by the display settings and the per-viewport overrides.

#pragma once

#include <cstdint>

enum class EngineToneMapper : std::uint8_t
{
	Reinhard,
	AcesApprox,
	AcesFilmic,
};

enum class EngineExposureMode : std::uint8_t
{
	Manual,
	Automatic,
};

enum class EngineExposureMeteringMethod : std::uint8_t
{
	Histogram,
	DownsamplePyramid,
};

struct EngineExposureSettings final
{
	EngineExposureMode Mode = EngineExposureMode::Automatic;
	EngineExposureMeteringMethod MeteringMethod = EngineExposureMeteringMethod::Histogram;
	float ManualExposure = 1.0f;
	float Compensation = 0.0f;
	float TargetLuminance = 0.18f;
	float Minimum = 0.000001f;
	float Maximum = 65536.0f;
	float AdaptationSpeedUp = 3.0f;
	float AdaptationSpeedDown = 1.0f;

	bool operator==(const EngineExposureSettings&) const noexcept = default;
};
