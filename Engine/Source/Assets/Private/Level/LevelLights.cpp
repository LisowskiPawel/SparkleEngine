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
			const bool bIndexDiffers = light.Payload.index() != defaults.index();
			if (bIndexDiffers)
			{
				continue;
			}

			const bool bMissingIndex = index == 0;
			if (bMissingIndex)
			{
				return light;
			}

			--index;
		}

		const bool bHasIndex = index != 0;
		if (bHasIndex)
		{
			throw Diagnostics::Error("Light indices must be contiguous for each light kind.");
		}

		auto& resolvedLight = lights.emplace_back(SceneLightDesc{.Common = {}, .Payload = defaults});
		return resolvedLight;
	}

	static void SerializeUnit(LevelArchive& archive, LocalLightUnit& unit)
	{
		static constexpr std::array<std::string_view, 3> names{"Candela", "Lumen", "Nit"};
		std::string name{names[static_cast<std::size_t>(unit)]};
		archive.Serialize("IntensityUnit", name);

		const auto match = std::ranges::find(names, name);
		const bool bMissingMatch = match == names.end();
		if (bMissingMatch)
		{
			const std::string message = std::format("Light intensity unit '{}' is not Candela, Lumen or Nit.", name);
			throw Diagnostics::Error(message);
		}

		unit = static_cast<LocalLightUnit>(match - names.begin());
	}

	static void SerializePayload(LevelArchive& archive, SceneLightPayload& payload)
	{
		{
			auto* directional = std::get_if<DirectionalLightDesc>(&payload);
			const bool bHasDirectional = static_cast<bool>(directional);
			if (bHasDirectional)
			{
				archive.Serialize("IlluminanceLux", directional->Illuminance);
				archive.Serialize("Direction", directional->WorldDirection);
				archive.Serialize("AngularSizeRadians", directional->AngularSizeRadians);
			}
			else
			{
				auto* point = std::get_if<PointLightDesc>(&payload);
				const bool bHasPoint = static_cast<bool>(point);
				if (bHasPoint)
				{
					archive.Serialize("Intensity", point->Intensity);
					SerializeUnit(archive, point->Unit);
					archive.Serialize("Range", point->AttenuationRange);
					archive.Serialize("Radius", point->SourceRadius);
				}
				else
				{
					auto* spot = std::get_if<SpotLightDesc>(&payload);
					const bool bHasSpot = static_cast<bool>(spot);
					if (bHasSpot)
					{
						archive.Serialize("Intensity", spot->Intensity);
						SerializeUnit(archive, spot->Unit);
						archive.Serialize("Range", spot->AttenuationRange);
						archive.Serialize("Radius", spot->SourceRadius);

						archive.Serialize("Direction", spot->WorldDirection);
						archive.Serialize("InnerAngleRadians", spot->InnerAngleRadians);
						archive.Serialize("OuterAngleRadians", spot->OuterAngleRadians);
					}
					else
					{
						auto* rect = std::get_if<RectLightDesc>(&payload);
						const bool bHasRect = static_cast<bool>(rect);
						if (bHasRect)
						{
							archive.Serialize("Intensity", rect->Intensity);
							SerializeUnit(archive, rect->Unit);

							archive.Serialize("Direction", rect->WorldDirection);
							archive.Serialize("Tangent", rect->WorldTangent);
							archive.Serialize("Width", rect->Width);
							archive.Serialize("Height", rect->Height);
						}
					}
				}
			}
		}
	}

	static void SerializeLight(LevelArchive& archive, SceneLightDesc& light)
	{
		DirectX::XMFLOAT4X4& transform = light.Common.WorldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};

		archive.Serialize("Name", light.Common.Name);
		archive.Serialize("Position", position);
		archive.Serialize("Color", light.Common.Color);
		archive.Serialize("TemperatureKelvin", light.Common.TemperatureKelvin);
		archive.Serialize("Visible", light.Common.bVisible);
		SerializePayload(archive, light.Payload);
		archive.Serialize("CastShadow", light.Common.bCastShadow);

		transform._41 = position.x;
		transform._42 = position.y;
		transform._43 = position.z;
	}

	static void ReadLightField(LevelArchive& archive, std::vector<SceneLightDesc>& lights)
	{
		for (const LevelLightType& type : kLightTypes)
		{
			{
				const std::optional<std::uint32_t> index = archive.SelectIndexedEntry(type.Prefix);
				const bool bHasIndex = static_cast<bool>(index);
				if (bHasIndex)
				{
					SceneLightDesc& light = ResolveLight(lights, type.Default, *index);
					SerializeLight(archive, light);
					return;
				}
			}
		}
	}

	void SerializeLights(LevelArchive& archive, LevelDesc& level)
	{
		const bool bIsLoading = static_cast<bool>(archive.IsLoading());
		if (bIsLoading)
		{
			ReadLightField(archive, level.Lights);
			return;
		}

		std::array<std::size_t, kLightTypes.size()> counts{};
		for (SceneLightDesc& light : level.Lights)
		{
			const auto type = std::ranges::find_if(
				kLightTypes,
				[&light](const LevelLightType& entry)
				{
					const bool bMatches = entry.Default.index() == light.Payload.index();
					return bMatches;
				});
			const bool bMissingType = type == kLightTypes.end();
			if (bMissingType)
			{
				throw Diagnostics::Error("Level contains an unsupported light payload.");
			}

			const std::string lightPrefix = std::format("{}{}", type->Prefix, counts[type - kLightTypes.begin()]++);
			archive.SetPrefix(lightPrefix);
			SerializeLight(archive, light);
		}
	}

	void ValidateLights(const LevelDesc& level)
	{
		for (std::size_t index = 0; index < level.Lights.size(); ++index)
		{
			const SceneLightPayload& payload = level.Lights[index].Payload;

			{
				const auto* spot = std::get_if<SpotLightDesc>(&payload);
				const bool bInvalidSpotAngles = spot && spot->InnerAngleRadians > spot->OuterAngleRadians;
				if (bInvalidSpotAngles)
				{
					const std::string message = std::format("Spot light {} has an inner cone wider than its outer cone.", index);
					throw Diagnostics::Error(message);
				}
			}

			{
				const auto* rect = std::get_if<RectLightDesc>(&payload);
				const bool bHasRect = static_cast<bool>(rect);
				if (bHasRect)
				{
					const auto worldDirection = DirectX::XMLoadFloat3(&rect->WorldDirection);
					const auto worldTangent = DirectX::XMLoadFloat3(&rect->WorldTangent);
					const DirectX::XMVECTOR worldBitangent = DirectX::XMVector3Cross(worldDirection, worldTangent);
					const auto lengthSquared = DirectX::XMVector3LengthSq(worldBitangent);
					const bool bParallelAxes = DirectX::XMVectorGetX(lengthSquared) <= 1.0e-8f;
					if (bParallelAxes)
					{
						const std::string message = std::format("Rect light {} has parallel direction and tangent vectors.", index);
						throw Diagnostics::Error(message);
					}
				}
			}
		}
	}
}
