// Turns the scene's lights into the rows the lighting shaders read.

#include "Scene/Frame/RenderSceneFrameLights.h"

#include "Assets/Public/Scene/Lighting/LightPhotometry.h"
#include "Scene/Frame/RenderSceneFrame.h"
#include "Scene/LightRenderingSettings.h"

#include <cmath>
#include <variant>

static bool IsShown(const SceneLightDesc& light) noexcept
{
	return light.common.bVisible && IsLightRenderingEnabled(light.GetKind());
}

static DirectX::XMFLOAT3 GetPosition(const SceneLightDesc& light) noexcept
{
	const DirectX::XMFLOAT4X4& transform = light.common.worldTransform;
	return {transform._41, transform._42, transform._43};
}

static void AppendRow(const SceneLightDesc& light, const DirectionalLightDesc& directional, RenderSceneFrame& frame)
{
	frame.DirectionalLights.push_back(
		{.Direction = directional.direction,
			.Illuminance = directional.illuminance,
			.Color = GetEmittedColor(light.common),
			.AngularSizeRadians = directional.angularSizeRadians,
			.CastShadow = light.common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const PointLightDesc& point, RenderSceneFrame& frame)
{
	frame.PointLights.push_back(
		{.Position = GetPosition(light),
			.Range = point.attenuationRange,
			.Color = GetEmittedColor(light.common),
			.LuminousIntensity = point.intensity * GetCandelaPerUnit(point),
			.Radius = point.sourceRadius,
			.CastShadow = light.common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const SpotLightDesc& spot, RenderSceneFrame& frame)
{
	frame.SpotLights.push_back(
		{.Position = GetPosition(light),
			.Range = spot.attenuationRange,
			.Direction = spot.direction,
			.InnerAngleCosine = std::cos(spot.innerAngleRadians),
			.Color = GetEmittedColor(light.common),
			.LuminousIntensity = spot.intensity * GetCandelaPerUnit(spot),
			.Radius = spot.sourceRadius,
			.OuterAngleCosine = std::cos(spot.outerAngleRadians),
			.CastShadow = light.common.bCastShadow ? 1u : 0u});
}

static void AppendRow(const SceneLightDesc& light, const RectLightDesc& rect, RenderSceneFrame& frame)
{
	const float area = rect.width * rect.height;
	const float luminousIntensity = rect.intensity * GetCandelaPerUnit(rect);
	frame.RectLights.push_back(
		{.Position = GetPosition(light),
			.Width = rect.width,
			.Direction = rect.direction,
			.Height = rect.height,
			.Tangent = rect.tangent,
			.Luminance = area > 0.0f ? luminousIntensity / area : 0.0f,
			.Color = GetEmittedColor(light.common),
			.CastShadow = light.common.bCastShadow ? 1u : 0u});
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
			if (description.GetKind() == kind && IsShown(description))
			{
				std::visit([&](const auto& payload) { AppendRow(description, payload, frame); }, description.payload);
				frame.LightObjects.push_back(light.Object);
			}
		}
	}
}
