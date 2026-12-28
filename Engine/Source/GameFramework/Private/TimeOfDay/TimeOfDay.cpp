// Lights the level for an hour of the day by setting its sky and its sun or moon.

#include "GameFramework/Public/TimeOfDay/TimeOfDay.h"

#include "Core/Public/Diagnostics/Logger.h"
#include "GameFramework/Public/World/GameWorld.h"
#include "TimeOfDay/Daylight.h"
#include "TimeOfDay/TimeOfDaySettings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <span>
#include <utility>
#include <variant>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_timeOfDayLogger, "GameFramework.TimeOfDay");

static constexpr float kHoursPerDay = 24.0f;

struct SkyPhotograph final
{
	// When the sun, or the full moon opposite to it, stands as high as in the photograph.
	float Hour;
	const char* Texture;

	// Lux that the photograph gives level ground while a texel of value one is one candela per square metre.
	float Illuminance;
	// Where the unturned photograph has the sun: the angle from +X toward +Z.
	float SunAzimuthDegrees;
};

// In the order of their hours. Docs/Implementation/TimeOfDay.md records how each value was measured.
static constexpr std::array kSkies = std::to_array<SkyPhotograph>({
	{0.0f, "Sky/NightSkyHDRI003_4K_HDR.stex", 0.136f, 0.0f},
	{4.1f, "Sky/kloppenheim_02_puresky_4k.stex", 0.527f, 35.6f},
	{5.27f, "Sky/EveningSkyHDRI039B_4K_HDR.stex", 0.904f, 180.2f},
	{5.63f, "Sky/MorningSkyHDRI011B_4K_HDR.stex", 0.965f, 180.0f},
	{5.99f, "Sky/EveningSkyHDRI037B_4K_HDR.stex", 1.304f, 180.5f},
	{7.68f, "Sky/DaySkyHDRI012B_4K_HDR.stex", 0.346f, 179.4f},
	{9.58f, "Sky/DaySkyHDRI028B_4K_HDR.stex", 1.324f, 180.0f},
	{10.77f, "Sky/DaySkyHDRI057B_4K_HDR.stex", 1.065f, 179.8f},
	{12.0f, "Sky/DaySkyHDRI055B_4K_HDR.stex", 0.365f, 179.4f},
	{13.44f, "Sky/DaySkyHDRI006B_4K_HDR.stex", 0.969f, 175.2f},
	{14.64f, "Sky/DaySkyHDRI070B_4K_HDR.stex", 1.042f, 180.9f},
	{16.0f, "Sky/DaySkyHDRI048B_4K_HDR.stex", 0.943f, 179.9f},
	{17.12f, "Sky/EveningSkyHDRI048B_4K_HDR.stex", 0.647f, 180.4f},
	{17.81f, "Sky/EveningSkyHDRI005B_4K_HDR.stex", 0.33f, 178.3f},
	{18.42f, "Sky/EveningSkyHDRI007B_4K_HDR.stex", 0.641f, 183.6f},
	{18.73f, "Sky/EveningSkyHDRI017B_4K_HDR.stex", 0.821f, 180.0f},
	{19.55f, "Sky/qwantani_moonrise_puresky_4k.stex", 1.209f, 36.3f},
});

static float WrapHour(float hour) noexcept
{
	const float remainder = std::fmod(hour, kHoursPerDay);
	const auto wrapHour = remainder < 0.0f ? remainder + kHoursPerDay : remainder;
	return wrapHour;
}

static bool HasOwnSky(const std::optional<SceneSkyDesc>& sky)
{
	const auto isShown = [&sky](const SkyPhotograph& photograph)
	{
		const bool bMatches = sky->Image.TexturePath == photograph.Texture;
		return bMatches;
	};

	const bool bHasSkyTexture = sky && !sky->Image.TexturePath.empty();
	const bool bOwnSky = bHasSkyTexture && std::ranges::none_of(kSkies, isShown);
	return bOwnSky;
}

static bool CanLight(const GameWorld& world)
{
	const WorldReadView view = world.AcquireReadView();
	const std::optional<SceneSkyDesc>& sky = view.GetSkyEnvironment();
	const bool bHasLevel = view.GetActiveCamera() != nullptr;
	const bool bSkySwitchedOff = sky && !sky->bEnabled;
	const bool bSkyActive = bHasLevel && !bSkySwitchedOff;
	const bool bLight = bSkyActive && !HasOwnSky(sky);
	return bLight;
}

static SkyImage MakeSkyImage(const SkyPhotograph& photograph, float illuminance)
{
	SkyImage skyImage = {.Luminance = illuminance / photograph.Illuminance, .RotationRadians = -DirectX::XMConvertToRadians(photograph.SunAzimuthDegrees), .TexturePath = photograph.Texture};
	return skyImage;
}

// Fades from the photograph before the hour to the one after it, the way SetCubemapBlend of Unreal Engine's sky light moves
// between times of day. Each photograph gets its share of the sky's light, so the sum is what the hour calls for.
static SceneSkyDesc MakeSky(float hour, const Daylight& daylight)
{
	const auto next = std::ranges::upper_bound(kSkies, hour, {}, &SkyPhotograph::Hour);
	const bool bNextDay = next == kSkies.end();
	const SkyPhotograph& before = *std::prev(next);
	const SkyPhotograph& after = bNextDay ? kSkies.front() : *next;
	const std::size_t afterIndex = bNextDay ? 0 : static_cast<std::size_t>(std::distance(kSkies.begin(), next));
	const SkyPhotograph& upcoming = kSkies[(afterIndex + 1) % kSkies.size()];
	const float afterHour = bNextDay ? after.Hour + kHoursPerDay : after.Hour;
	const float afterShare = (hour - before.Hour) / (afterHour - before.Hour);

	SceneSkyDesc sky{.RotationRadians = daylight.SunAzimuthRadians};
	sky.Image = MakeSkyImage(before, daylight.SkyIlluminance * (1.0f - afterShare));
	sky.SecondImage = MakeSkyImage(after, daylight.SkyIlluminance * afterShare);
	sky.NextTexturePath = upcoming.Texture;
	return sky;
}

// The first directional light is the sun and the moon. A level without one gets it.
static WorldEditPayload MakeLightEdit(const GameWorld& world, const Daylight& daylight)
{
	const WorldReadView view = world.AcquireReadView();
	const std::span<const WorldLightReadData> lights = view.GetLights();
	const auto current = std::ranges::find_if(
		lights,
		[](const WorldLightReadData& row)
		{
			const bool bMatches = row.Description.GetKind() == SceneLightKind::Directional;
			return bMatches;
		});
	const bool bExists = current != lights.end();

	SceneLightDesc light = bExists ? current->Description : SceneLightDesc{.Common = {.Name = "Sun"}, .Payload = DirectionalLightDesc{}};
	light.Common.Color = daylight.LightColor;
	light.Common.TemperatureKelvin = 0.0f;
	DirectionalLightDesc& directional = std::get<DirectionalLightDesc>(light.Payload);
	directional.WorldDirection = daylight.WorldLightDirection;
	directional.Illuminance = daylight.LightIlluminance;

	const auto lightEdit = bExists ? WorldEditPayload(SetLightDescriptionCommand{current->Entity, std::move(light)}) : WorldEditPayload(AddLightCommand{std::move(light)});
	return lightEdit;
}

void TimeOfDay::Advance(float hours) noexcept
{
	const float hour = WrapHour(CVarTimeOfDay.Get() + hours);
	CVarTimeOfDay.Set(hour);
}

void TimeOfDay::Update(GameWorld& world)
{
	const float hour = WrapHour(CVarTimeOfDay.Get());
	const std::uint64_t generation = world.GetGeneration();
	const bool bLightingCurrent = hour == m_litHour && generation == m_litGeneration;
	if (bLightingCurrent)
	{
		return;
	}

	m_litHour = hour;
	m_litGeneration = generation;

	const bool bCanLight = CanLight(world);
	if (!bCanLight)
	{
		return;
	}

	const Daylight daylight = ComputeDaylight(hour);
	SceneSkyDesc sky = MakeSky(hour, daylight);
	const WorldEditResult skyEdit = world.SubmitEdit(SetSkyEnvironmentCommand{std::move(sky)}, generation);
	if (!skyEdit.bAccepted)
	{
		SPDLOG_LOGGER_ERROR(g_timeOfDayLogger, "The level keeps its light, because its sky was refused. Cook the textures of the engine. {}", skyEdit.Message);
		return;
	}

	WorldEditPayload lightEdit = MakeLightEdit(world, daylight);
	world.SubmitEdit(std::move(lightEdit), generation);
}
