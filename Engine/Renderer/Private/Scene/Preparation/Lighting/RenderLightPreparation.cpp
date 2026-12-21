#include "PCH.h"

#include "Scene/Preparation/Lighting/RenderLightPreparation.h"

#include "Core/Public/Diagnostics/Verify.h"
#include "Scene/Preparation/PreparedRenderScene.h"
#include "Scene/Lighting/LightRenderingControls.h"

#include <cmath>
#include <type_traits>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_renderLightPreparationLogger, "Renderer.RenderLightPreparation");

static DirectionalLightGpuData PrepareDirectional(const SceneLightDesc& light, const SceneDirectionalLightDesc& directional) noexcept
{
	return {
		.Direction = directional.direction,
		.Illuminance = directional.illuminance,
		.Color = light.common.color,
		.AngularSizeRadians = directional.angularSizeRadians,
		.CastShadow = light.common.bCastShadow ? 1u : 0u
	};
}

static PointLightGpuData PreparePoint(const SceneLightDesc& light, const PointLightDesc& point, const DirectX::XMFLOAT3& position) noexcept
{
	return {
		.Position = position,
		.Range = point.falloff.range,
		.Color = light.common.color,
		.LuminousIntensity = point.falloff.luminousIntensity,
		.DistanceAttenuationCoefficients = point.falloff.distanceAttenuationCoefficients,
		.Radius = point.falloff.radius,
		.CastShadow = light.common.bCastShadow ? 1u : 0u
	};
}

static SpotLightGpuData PrepareSpot(const SceneLightDesc& light, const SpotLightDesc& spot, const DirectX::XMFLOAT3& position) noexcept
{
	return {
		.Position = position,
		.Range = spot.falloff.range,
		.Direction = spot.direction,
		.InnerAngleCosine = std::cos(spot.innerAngleRadians),
		.Color = light.common.color,
		.LuminousIntensity = spot.falloff.luminousIntensity,
		.DistanceAttenuationCoefficients = spot.falloff.distanceAttenuationCoefficients,
		.Radius = spot.falloff.radius,
		.OuterAngleCosine = std::cos(spot.outerAngleRadians),
		.CastShadow = light.common.bCastShadow ? 1u : 0u
	};
}

static RectLightGpuData PrepareRect(const SceneLightDesc& light, const RectLightDesc& rect, const DirectX::XMFLOAT3& position) noexcept
{
	return {
		.Position = position,
		.Width = rect.width,
		.Direction = rect.direction,
		.Height = rect.height,
		.Tangent = rect.tangent,
		.Luminance = rect.luminance,
		.Color = light.common.color,
		.CastShadow = light.common.bCastShadow ? 1u : 0u
	};
}

void PrepareRenderLights(std::span<const RenderLightData> inputs, std::span<PreparedRenderLight> outputs) noexcept
{
	if (inputs.size() != outputs.size())
	{
		Diagnostics::Fatal(g_renderLightPreparationLogger, __FILE__, __LINE__, "Render-light preparation input and output counts differ.");
	}

	for (std::size_t index = 0u; index < inputs.size(); ++index)
	{
		const RenderLightData& row = inputs[index];
		PreparedRenderLight& output = outputs[index];
		output = PreparedRenderLight{.Object = row.Object};

		const SceneLightDesc& light = row.Description;
		if (!light.common.bVisible || !IsLightRenderingEnabled(light.GetKind()))
		{
			continue;
		}

		const DirectX::XMFLOAT3 position{light.common.worldTransform._41, light.common.worldTransform._42, light.common.worldTransform._43};

		if (const SceneDirectionalLightDesc* directional = light.GetDirectional())
		{
			output.Payload = PrepareDirectional(light, *directional);
		}
		else if (const PointLightDesc* point = light.GetPoint())
		{
			output.Payload = PreparePoint(light, *point, position);
		}
		else if (const SpotLightDesc* spot = light.GetSpot())
		{
			output.Payload = PrepareSpot(light, *spot, position);
		}
		else if (const RectLightDesc* rect = light.GetRect())
		{
			output.Payload = PrepareRect(light, *rect, position);
		}
	}
}

void CommitPreparedRenderLights(std::span<const PreparedRenderLight> lights, PreparedRenderScene& preparedScene)
{
	for (const PreparedRenderLight& light : lights)
	{
		std::visit(
		    [&]<typename TLight>(const TLight& value)
		    {
			    if constexpr (std::is_same_v<TLight, DirectionalLightGpuData>)
			    {
				    preparedScene.directionalLights.Add(light.Object, value);
			    }
			    else if constexpr (std::is_same_v<TLight, PointLightGpuData>)
			    {
				    preparedScene.pointLights.Add(light.Object, value);
			    }
			    else if constexpr (std::is_same_v<TLight, SpotLightGpuData>)
			    {
				    preparedScene.spotLights.Add(light.Object, value);
			    }
			    else if constexpr (std::is_same_v<TLight, RectLightGpuData>)
			    {
				    preparedScene.rectLights.Add(light.Object, value);
			    }
		    },
		    light.Payload);
	}
}
