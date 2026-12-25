#include "Level/LevelSections.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Level/LevelArchive.h"

#include <algorithm>
#include <array>
#include <format>

namespace LevelParsing
{
	struct LevelLightType final
	{
		std::string_view Prefix;
		SceneLightPayload Default;
	};

	static const std::array kLightTypes{
		LevelLightType{"DirectionalLight", SceneDirectionalLightDesc{}},
		LevelLightType{"PointLight", PointLightDesc{}},
		LevelLightType{"SpotLight", SpotLightDesc{}},
		LevelLightType{"RectLight", RectLightDesc{}},
	};

	static SceneLightDesc& ResolveLight(std::vector<SceneLightDesc>& lights, const SceneLightPayload& defaults, std::size_t index)
	{
		for (auto& light : lights)
		{
			if (light.payload.index() != defaults.index())
			{
				continue;
			}
			if (index == 0)
			{
				return light;
			}
			--index;
		}

		if (index != 0)
		{
			throw Diagnostics::Error("Light indices must be contiguous for each light kind.");
		}
		return lights.emplace_back(SceneLightDesc{.common = {}, .payload = defaults});
	}

	static void SerializeFalloff(LevelArchive& archive, PunctualLightFalloff& falloff)
	{
		archive.Serialize("LuminousIntensityCandela", falloff.luminousIntensity);
		archive.Serialize("Range", falloff.range);
		archive.Serialize("Radius", falloff.radius);
		archive.Serialize("DistanceAttenuationCoefficients", falloff.distanceAttenuationCoefficients);
	}

	static void SerializePayload(LevelArchive& archive, SceneLightPayload& payload)
	{
		if (auto* directional = std::get_if<SceneDirectionalLightDesc>(&payload))
		{
			archive.Serialize("IlluminanceLux", directional->illuminance);
			archive.Serialize("Direction", directional->direction);
			archive.Serialize("AngularSizeRadians", directional->angularSizeRadians);
		}
		else if (auto* point = std::get_if<PointLightDesc>(&payload))
		{
			SerializeFalloff(archive, point->falloff);
		}
		else if (auto* spot = std::get_if<SpotLightDesc>(&payload))
		{
			SerializeFalloff(archive, spot->falloff);
			archive.Serialize("Direction", spot->direction);
			archive.Serialize("InnerAngleRadians", spot->innerAngleRadians);
			archive.Serialize("OuterAngleRadians", spot->outerAngleRadians);
		}
		else if (auto* rect = std::get_if<RectLightDesc>(&payload))
		{
			archive.Serialize("LuminanceCdPerM2", rect->luminance);
			archive.Serialize("Direction", rect->direction);
			archive.Serialize("Tangent", rect->tangent);
			archive.Serialize("Width", rect->width);
			archive.Serialize("Height", rect->height);
		}
	}

	static void SerializeLight(LevelArchive& archive, SceneLightDesc& light)
	{
		auto& transform = light.common.worldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};
		archive.Serialize("Name", light.common.name);
		archive.Serialize("Position", position);
		archive.Serialize("Color", light.common.color);
		archive.Serialize("Visible", light.common.bVisible);
		SerializePayload(archive, light.payload);
		archive.Serialize("CastShadow", light.common.bCastShadow);
		transform._41 = position.x;
		transform._42 = position.y;
		transform._43 = position.z;
	}

	static void ReadLightField(LevelArchive& archive, std::vector<SceneLightDesc>& lights)
	{
		const auto key = archive.GetKey();
		const auto type = std::ranges::find_if(kLightTypes, [key](const LevelLightType& entry) { return key.starts_with(entry.Prefix); });
		if (type == kLightTypes.end())
		{
			return;
		}

		const auto indexBegin = type->Prefix.size();
		const auto nameBegin = (std::min)(key.find_first_not_of("0123456789", indexBegin), key.size());
		const auto digits = key.substr(indexBegin, nameBegin - indexBegin);
		if (digits.size() > 1 && digits.front() == '0')
		{
			throw Diagnostics::Error(std::format("Lighting field '{}' requires a canonical index.", key));
		}
		archive.SetPrefix(key.substr(0, nameBegin));
		const auto lightIndex = ParseIndex(digits, "light index");
		SceneLightDesc& light = ResolveLight(lights, type->Default, lightIndex);
		SerializeLight(archive, light);
	}

	void SerializeLights(LevelArchive& archive, LevelDesc& level)
	{
		if (archive.IsLoading())
		{
			ReadLightField(archive, level.lights);
			return;
		}

		std::array<std::size_t, kLightTypes.size()> counts{};
		for (auto& light : level.lights)
		{
			const auto type = std::ranges::find_if(kLightTypes, [&light](const LevelLightType& entry) { return entry.Default.index() == light.payload.index(); });
			if (type == kLightTypes.end())
			{
				throw Diagnostics::Error("Level contains an unsupported light payload.");
			}
			archive.SetPrefix(std::format("{}{}", type->Prefix, counts[type - kLightTypes.begin()]++));
			SerializeLight(archive, light);
		}
	}

	void ValidateLights(const LevelDesc& level)
	{
		for (std::size_t index = 0; index < level.lights.size(); ++index)
		{
			const auto& payload = level.lights[index].payload;
			if (const auto* spot = std::get_if<SpotLightDesc>(&payload); spot && spot->innerAngleRadians > spot->outerAngleRadians)
			{
				throw Diagnostics::Error(std::format("Spot light {} has an inner cone wider than its outer cone.", index));
			}
			if (const auto* rect = std::get_if<RectLightDesc>(&payload))
			{
				const auto normal = DirectX::XMVector3Cross(DirectX::XMLoadFloat3(&rect->direction), DirectX::XMLoadFloat3(&rect->tangent));
				if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(normal)) <= 1.0e-8f)
				{
					throw Diagnostics::Error(std::format("Rect light {} has parallel direction and tangent vectors.", index));
				}
			}
		}
	}
}
