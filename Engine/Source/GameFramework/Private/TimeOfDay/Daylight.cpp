// The light that the sun, the full moon and the sky give a level at a solar hour.

#include "TimeOfDay/Daylight.h"

#include <algorithm>
#include <cmath>

// The brightness of the sun, the moon and a clear sky follows Janiczek and DeYoung 1987, "Computer Programs for Sun and Moon
// Illuminance", USNO Circular 171, which measurements back from full day to full night.

// Lux outside the atmosphere on a surface facing the light.
static constexpr float kSunIlluminance = 133775.0f;
static constexpr float kFullMoonIlluminance = 0.418f;
static constexpr float kStarIlluminance = 0.0005f;

struct SkyPosition final
{
	float AzimuthRadians;
	float ElevationRadians;
};

// The sun over Paris (48.86 N) on 18 September, when day and night are about equally long.
static SkyPosition ComputeSunPosition(float solarHour) noexcept
{
	const float latitude = DirectX::XMConvertToRadians(48.86f);
	const float declination = DirectX::XMConvertToRadians(1.56f);

	// The angle from +X toward +Z that north lies at, an authored value (Docs/Implementation/TimeOfDay.md, Place and date).
	const float north = DirectX::XMConvertToRadians(114.5f);

	const float hourAngle = (solarHour - 12.0f) * DirectX::XM_PI / 12.0f;
	const float towardEquator = std::cos(declination) * std::cos(hourAngle);
	const float up = std::sin(latitude) * std::sin(declination) + std::cos(latitude) * towardEquator;
	const float northward = std::cos(latitude) * std::sin(declination) - std::sin(latitude) * towardEquator;
	const float eastward = -std::cos(declination) * std::sin(hourAngle);
	SkyPosition sunPosition = {.AzimuthRadians = north - std::atan2(eastward, northward), .ElevationRadians = std::asin(up)};
	return sunPosition;
}

// How much more air than straight up the light crosses. It stays finite below the horizon, where it dims the light away.
static float ComputeAirMass(float elevation) noexcept
{
	constexpr float earthRadius = 753.66156f;
	const float angle = std::asin(earthRadius * std::cos(elevation) / (earthRadius + 1.0f));
	const auto airMass = earthRadius * (std::cos(angle) - std::sin(elevation)) + std::cos(angle);
	return airMass;
}

static float ComputeDirectIlluminance(float illuminance, float elevation) noexcept
{
	const auto directIlluminance = illuminance * std::exp(-0.21f * ComputeAirMass(elevation));
	return directIlluminance;
}

static float ComputeClearSkyIlluminance(float illuminance, float elevation) noexcept
{
	const float scattered = 0.0289f * std::exp(-0.042f * ComputeAirMass(elevation));
	const auto clearSkyIlluminance = illuminance * scattered * (1.0f + (elevation + DirectX::XM_PIDIV2) * std::sin(elevation));
	return clearSkyIlluminance;
}

// The IES daylight model for a partly cloudy sky. Clouds make it brighter than a clear one while the sun is up.
static float ComputePartlyCloudySkyIlluminance(float elevation) noexcept
{
	const auto partlyCloudySkyIlluminance = 300.0f + 45000.0f * std::sin(elevation);
	return partlyCloudySkyIlluminance;
}

// What the atmosphere lets through of white light, brightest component one, with the optical depths of Hillaire 2020, "A
// Scalable and Production Ready Sky and Atmosphere Rendering Technique".
static DirectX::XMFLOAT3 ComputeTransmittedColor(float elevation) noexcept
{
	constexpr DirectX::XMFLOAT3 opticalDepth{0.0615f, 0.1420f, 0.2714f};
	const float airMass = ComputeAirMass(elevation);
	DirectX::XMFLOAT3 transmittedColor = {1.0f, std::exp((opticalDepth.x - opticalDepth.y) * airMass), std::exp((opticalDepth.x - opticalDepth.z) * airMass)};
	return transmittedColor;
}

static DirectX::XMFLOAT3 GetWorldLightDirection(const SkyPosition& position) noexcept
{
	const float horizontal = std::cos(position.ElevationRadians);
	DirectX::XMFLOAT3 lightDirection = {-std::cos(position.AzimuthRadians) * horizontal, -std::sin(position.ElevationRadians), -std::sin(position.AzimuthRadians) * horizontal};
	return lightDirection;
}

Daylight ComputeDaylight(float solarHour) noexcept
{
	const SkyPosition sun = ComputeSunPosition(solarHour);
	const SkyPosition moon{.AzimuthRadians = sun.AzimuthRadians + DirectX::XM_PI, .ElevationRadians = -sun.ElevationRadians};

	const float sunlight = ComputeDirectIlluminance(kSunIlluminance, sun.ElevationRadians);
	const float moonlight = ComputeDirectIlluminance(kFullMoonIlluminance, moon.ElevationRadians);
	const float clearSky = ComputeClearSkyIlluminance(kSunIlluminance, sun.ElevationRadians);
	const auto skyIlluminance = ComputePartlyCloudySkyIlluminance(sun.ElevationRadians);
	const float daySky = std::max(clearSky, skyIlluminance);
	const float nightSky = ComputeClearSkyIlluminance(kFullMoonIlluminance, moon.ElevationRadians) + kStarIlluminance;

	const SkyPosition& light = sunlight > moonlight ? sun : moon;
	Daylight daylight = {
		.SunAzimuthRadians = sun.AzimuthRadians,
		.SkyIlluminance = daySky + nightSky,
		.WorldLightDirection = GetWorldLightDirection(light),
		.LightIlluminance = std::max(sunlight, moonlight),
		.LightColor = ComputeTransmittedColor(light.ElevationRadians)};
	return daylight;
}
