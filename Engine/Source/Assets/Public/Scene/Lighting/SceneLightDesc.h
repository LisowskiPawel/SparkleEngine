// Describes one light placed in a scene.

#pragma once

#include "Core/Public/Math/MathUtils.h"

#include <DirectXMath.h>

#include <array>
#include <cstdint>
#include <string>
#include <variant>

enum class SceneLightKind : std::uint32_t
{
	Directional = 0,
	Point = 1,
	Spot = 2,
	Rect = 3,
	Unknown = 4,
};

// The photometric unit the intensity of a point, spot or rect light is given in.
enum class LocalLightUnit : std::uint32_t
{
	Candela = 0,
	Lumen = 1,
	// Candela per square metre of the light's own surface.
	Nit = 2,
};

struct SceneLightCommonDesc
{
	std::string Name;
	DirectX::XMFLOAT4X4 WorldTransform = MathUtils::IdentityFloat4x4();
	DirectX::XMFLOAT3 Color = {1.0f, 1.0f, 1.0f};
	// Tints the colour as a black body of this temperature; zero leaves the colour as it is.
	float TemperatureKelvin = 0.0f;
	bool bVisible = true;
	bool bCastShadow = true;
};

// The kinds below are stored in scene files exactly as laid out here. Lengths are metres and directions are unit vectors.
struct DirectionalLightDesc
{
	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	// Lux on a surface facing the light.
	float Illuminance = 1.0f;
	float AngularSizeRadians = 0.009308f;
};

// Point and spot lights follow glTF KHR_lights_punctual: intensity falls off with the inverse square of distance.
// A positive attenuationRange also fades it to zero at that distance; zero leaves the falloff unbounded.
struct PointLightDesc
{
	float Intensity = 1.0f;
	LocalLightUnit Unit = LocalLightUnit::Candela;
	float AttenuationRange = 0.0f;
	float SourceRadius = 0.05f;
};

struct SpotLightDesc
{
	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	float Intensity = 1.0f;
	LocalLightUnit Unit = LocalLightUnit::Candela;
	float AttenuationRange = 0.0f;
	float SourceRadius = 0.05f;
	float InnerAngleRadians = 0.0f;
	float OuterAngleRadians = DirectX::XM_PIDIV4;
};

struct RectLightDesc
{
	DirectX::XMFLOAT3 WorldDirection = {0.0f, -1.0f, 0.0f};
	float Intensity = 1.0f;
	LocalLightUnit Unit = LocalLightUnit::Nit;
	float Width = 1.0f;
	DirectX::XMFLOAT3 WorldTangent = {1.0f, 0.0f, 0.0f};
	float Height = 1.0f;
};

using SceneLightPayload = std::variant<std::monostate, DirectionalLightDesc, PointLightDesc, SpotLightDesc, RectLightDesc>;

struct SceneLightDesc
{
	SceneLightCommonDesc Common;
	SceneLightPayload Payload;

	// The stored kind values do not follow the order of the payload's alternatives.
	SceneLightKind GetKind() const noexcept
	{
		static constexpr std::array kinds{SceneLightKind::Unknown, SceneLightKind::Directional, SceneLightKind::Point, SceneLightKind::Spot, SceneLightKind::Rect};
		static_assert(kinds.size() == std::variant_size_v<SceneLightPayload>);
		auto kind = kinds[Payload.index()];
		return kind;
	}
};
