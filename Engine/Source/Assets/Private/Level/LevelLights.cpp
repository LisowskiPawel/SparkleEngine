// Loads and saves the lights of an authored level.

#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"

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
		LevelLightType{"DirectionalLight", DirectionalLightDesc{}},
		LevelLightType{"PointLight", PointLightDesc{}},
		LevelLightType{"SpotLight", SpotLightDesc{}},
		LevelLightType{"RectLight", RectLightDesc{}},
	};

	static SceneLightDesc& ResolveLight(std::vector<SceneLightDesc>& lights, const SceneLightPayload& defaults, std::size_t index)
	{
		for (SceneLightDesc& light : lights)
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

	static void SerializeUnit(LevelArchive& archive, LocalLightUnit& unit)
	{
		static constexpr std::array<std::string_view, 3> names{"Candela", "Lumen", "Nit"};
		std::string name{names[static_cast<std::size_t>(unit)]};
		archive.Serialize("IntensityUnit", name);
		const auto match = std::ranges::find(names, name);
		if (match == names.end())
		{
			throw Diagnostics::Error(std::format("Light intensity unit '{}' is not Candela, Lumen or Nit.", name));
		}
		unit = static_cast<LocalLightUnit>(match - names.begin());
	}

	static void SerializePayload(LevelArchive& archive, SceneLightPayload& payload)
	{
		if (auto* directional = std::get_if<DirectionalLightDesc>(&payload))
		{
			archive.Serialize("IlluminanceLux", directional->illuminance);
			archive.Serialize("Direction", directional->direction);
			archive.Serialize("AngularSizeRadians", directional->angularSizeRadians);
		}
		else if (auto* point = std::get_if<PointLightDesc>(&payload))
		{
			archive.Serialize("Intensity", point->intensity);
			SerializeUnit(archive, point->unit);
			archive.Serialize("Range", point->attenuationRange);
			archive.Serialize("Radius", point->sourceRadius);
		}
		else if (auto* spot = std::get_if<SpotLightDesc>(&payload))
		{
			archive.Serialize("Intensity", spot->intensity);
			SerializeUnit(archive, spot->unit);
			archive.Serialize("Range", spot->attenuationRange);
			archive.Serialize("Radius", spot->sourceRadius);
			archive.Serialize("Direction", spot->direction);
			archive.Serialize("InnerAngleRadians", spot->innerAngleRadians);
			archive.Serialize("OuterAngleRadians", spot->outerAngleRadians);
		}
		else if (auto* rect = std::get_if<RectLightDesc>(&payload))
		{
			archive.Serialize("Intensity", rect->intensity);
			SerializeUnit(archive, rect->unit);
			archive.Serialize("Direction", rect->direction);
			archive.Serialize("Tangent", rect->tangent);
			archive.Serialize("Width", rect->width);
			archive.Serialize("Height", rect->height);
		}
	}

	static void SerializeLight(LevelArchive& archive, SceneLightDesc& light)
	{
		DirectX::XMFLOAT4X4& transform = light.common.worldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};
		archive.Serialize("Name", light.common.name);
		archive.Serialize("Position", position);
		archive.Serialize("Color", light.common.color);
		archive.Serialize("TemperatureKelvin", light.common.temperatureKelvin);
		archive.Serialize("Visible", light.common.bVisible);
		SerializePayload(archive, light.payload);
		archive.Serialize("CastShadow", light.common.bCastShadow);
		transform._41 = position.x;
		transform._42 = position.y;
		transform._43 = position.z;
	}

	static void ReadLightField(LevelArchive& archive, std::vector<SceneLightDesc>& lights)
	{
		for (const LevelLightType& type : kLightTypes)
		{
			if (const std::optional<std::uint32_t> index = archive.SelectIndexedEntry(type.Prefix))
			{
				SceneLightDesc& light = ResolveLight(lights, type.Default, *index);
				SerializeLight(archive, light);
				return;
			}
		}
	}

	void SerializeLights(LevelArchive& archive, LevelDesc& level)
	{
		if (archive.IsLoading())
		{
			ReadLightField(archive, level.lights);
			return;
		}

		std::array<std::size_t, kLightTypes.size()> counts{};
		for (SceneLightDesc& light : level.lights)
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
			const SceneLightPayload& payload = level.lights[index].payload;
			if (const auto* spot = std::get_if<SpotLightDesc>(&payload); spot && spot->innerAngleRadians > spot->outerAngleRadians)
			{
				throw Diagnostics::Error(std::format("Spot light {} has an inner cone wider than its outer cone.", index));
			}
			if (const auto* rect = std::get_if<RectLightDesc>(&payload))
			{
				const DirectX::XMVECTOR normal = DirectX::XMVector3Cross(DirectX::XMLoadFloat3(&rect->direction), DirectX::XMLoadFloat3(&rect->tangent));
				if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(normal)) <= 1.0e-8f)
				{
					throw Diagnostics::Error(std::format("Rect light {} has parallel direction and tangent vectors.", index));
				}
			}
		}
	}
}
