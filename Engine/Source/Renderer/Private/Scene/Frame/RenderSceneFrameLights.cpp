// Turns the scene's lights into the rows the lighting shaders read.

#include "Scene/Frame/RenderSceneFrameLights.h"

#include "Assets/Public/Scene/Lighting/LightPhotometry.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/LightRenderingSettings.h"

#include <cmath>
#include <variant>

static bool IsShown(const SceneLightDesc& light) noexcept
{
	if (!light.Common.bVisible)
	{
		return false;
	}

	const auto kind = light.GetKind();
	const bool bShown = IsLightRenderingEnabled(kind);
	return bShown;
}

static DirectX::XMFLOAT3 GetWorldPosition(const SceneLightDesc& light) noexcept
{
	const DirectX::XMFLOAT4X4& transform = light.Common.WorldTransform;
	DirectX::XMFLOAT3 worldPosition = {transform._41, transform._42, transform._43};
	return worldPosition;
}

static void AppendRow(const SceneLightDesc& light, const DirectionalLightDesc& directional, RenderSceneFrame& frame)
{
	frame.DirectionalLights.push_back(
		{.WorldDirection = directional.WorldDirection,
			.Illuminance = directional.Illuminance,
			.Color = GetEmittedColor(light.Common),
			.AngularSizeRadians = directional.AngularSizeRadians,
			.CastShadow = light.Common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const PointLightDesc& point, RenderSceneFrame& frame)
{
	frame.PointLights.push_back(
		{.WorldPosition = GetWorldPosition(light),
			.Range = point.AttenuationRange,
			.Color = GetEmittedColor(light.Common),
			.LuminousIntensity = point.Intensity * GetCandelaPerUnit(point),
			.Radius = point.SourceRadius,
			.CastShadow = light.Common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const SpotLightDesc& spot, RenderSceneFrame& frame)
{
	frame.SpotLights.push_back(
		{.WorldPosition = GetWorldPosition(light),
			.Range = spot.AttenuationRange,
			.WorldDirection = spot.WorldDirection,
			.InnerAngleCosine = std::cos(spot.InnerAngleRadians),
			.Color = GetEmittedColor(light.Common),
			.LuminousIntensity = spot.Intensity * GetCandelaPerUnit(spot),
			.Radius = spot.SourceRadius,
			.OuterAngleCosine = std::cos(spot.OuterAngleRadians),
			.CastShadow = light.Common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const RectLightDesc& rect, RenderSceneFrame& frame)
{
	const float area = rect.Width * rect.Height;
	const float luminousIntensity = rect.Intensity * GetCandelaPerUnit(rect);
	frame.RectLights.push_back(
		{.WorldPosition = GetWorldPosition(light),
			.Width = rect.Width,
			.WorldDirection = rect.WorldDirection,
			.Height = rect.Height,
			.WorldTangent = rect.WorldTangent,
			.Luminance = luminousIntensity / area,
			.Color = GetEmittedColor(light.Common),
			.CastShadow = light.Common.bCastShadow ? 1u : 0u});
}

// A light without a kind is never shown.
static void AppendRow(const SceneLightDesc&, std::monostate, RenderSceneFrame&)
{
}

void GatherLights(std::span<const RenderLightData> lights, RenderSceneFrame& frame)
{
	frame.DirectionalLights.clear();
	frame.PointLights.clear();
	frame.SpotLights.clear();
	frame.RectLights.clear();
	frame.LightObjects.clear();

	// One pass per kind keeps the light objects grouped as the rows are.
	for (const SceneLightKind kind : {SceneLightKind::Directional, SceneLightKind::Point, SceneLightKind::Spot, SceneLightKind::Rect})
	{
		for (const RenderLightData& light : lights)
		{
			const SceneLightDesc& description = light.Description;
			const bool bVisibleLight = description.GetKind() == kind && IsShown(description);
			if (bVisibleLight)
			{
				std::visit([&](const auto& payload) { AppendRow(description, payload, frame); }, description.Payload);
				frame.LightObjects.push_back(light.Object);
			}
		}
	}
}
