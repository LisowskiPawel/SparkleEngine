#include "Level/LevelSections.h"
#include "Level/LevelTextFields.h"
#include "Core/Public/Diagnostics/Error.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <format>
#include <ostream>
#include <ranges>
#include <type_traits>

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
		const auto sameKind = [&defaults](const SceneLightDesc& light)
		{
			return light.payload.index() == defaults.index();
		};
		for (auto& light : lights | std::views::filter(sameKind))
		{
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

	// Reading and writing instantiate the same typed field list with mutable and const values.
	template <typename Light, typename Visit> static void VisitLightFields(Light& light, DirectX::XMFLOAT3& position, Visit&& visit)
	{
		visit("Position", position);
		visit("Color", light.common.color);
		visit("Visible", light.common.bVisible);
		std::visit(
		    [&](auto& value)
		    {
			    using Payload = std::remove_cvref_t<decltype(value)>;
			    if constexpr (std::is_same_v<Payload, SceneDirectionalLightDesc>)
			    {
				    visit("IlluminanceLux", value.illuminance);
				    visit("Direction", value.direction);
				    visit("AngularSizeRadians", value.angularSizeRadians);
			    }
			    if constexpr (std::is_same_v<Payload, PointLightDesc> || std::is_same_v<Payload, SpotLightDesc>)
			    {
				    visit("LuminousIntensityCandela", value.falloff.luminousIntensity);
				    if constexpr (std::is_same_v<Payload, SpotLightDesc>)
				    {
					    visit("Direction", value.direction);
				    }
				    visit("Range", value.falloff.range);
				    visit("Radius", value.falloff.radius);
				    visit("DistanceAttenuationCoefficients", value.falloff.distanceAttenuationCoefficients);
				    if constexpr (std::is_same_v<Payload, SpotLightDesc>)
				    {
					    visit("InnerAngleRadians", value.innerAngleRadians);
					    visit("OuterAngleRadians", value.outerAngleRadians);
				    }
			    }
			    if constexpr (std::is_same_v<Payload, RectLightDesc>)
			    {
				    visit("LuminanceCdPerM2", value.luminance);
				    visit("Direction", value.direction);
				    visit("Tangent", value.tangent);
				    visit("Width", value.width);
				    visit("Height", value.height);
			    }
		    },
		    light.payload);
		visit("CastShadow", light.common.bCastShadow);
	}

	static void ParseIndexedLightField(std::string_view key, std::string_view suffix, std::string_view text, const SceneLightPayload& defaults, std::vector<SceneLightDesc>& lights)
	{
		const auto* end = suffix.data() + suffix.size();
		std::size_t index = 0;
		const auto parsed = std::from_chars(suffix.data(), end, index);
		const bool bMissingIndexOrField = parsed.ec != std::errc{} || parsed.ptr == end;
		const bool bLeadingZero = parsed.ptr - suffix.data() > 1 && suffix.front() == '0';
		if (bMissingIndexOrField || bLeadingZero)
		{
			throw Diagnostics::Error(std::format("Lighting field '{}' requires a canonical index and a property name.", key));
		}

		auto& light = ResolveLight(lights, defaults, index);
		auto& transform = light.common.worldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};
		LevelFieldReader read{std::string_view(parsed.ptr, end), text, key};
		read("Name", light.common.name);
		if (read.bRead && light.common.name.empty())
		{
			throw Diagnostics::Error(std::format("Light name '{}' cannot be empty.", key));
		}
		VisitLightFields(light, position, read);
		if (!read.bRead)
		{
			throw Diagnostics::Error(std::format("Unsupported lighting field '{}'.", key));
		}
		transform._41 = position.x;
		transform._42 = position.y;
		transform._43 = position.z;
	}

	void ParseLightField(std::string_view key, std::string_view value, LevelDesc& description)
	{
		const auto type = std::ranges::find_if(kLightTypes, [key](const LevelLightType& entry) { return key.starts_with(entry.Prefix); });
		if (type == kLightTypes.end())
		{
			throw Diagnostics::Error(std::format("Unsupported lighting field '{}'.", key));
		}
		ParseIndexedLightField(key, key.substr(type->Prefix.size()), value, type->Default, description.lights);
	}

	void ValidateLightingSection(const LevelDesc& levelDesc)
	{
		for (std::size_t index = 0; index < levelDesc.lights.size(); ++index)
		{
			const auto& light = levelDesc.lights[index];
			if (const auto* spot = light.GetSpot(); spot && spot->innerAngleRadians > spot->outerAngleRadians)
			{
				throw Diagnostics::Error(std::format("Spot light {} has an inner cone wider than its outer cone.", index));
			}
			if (const auto* rect = light.GetRect())
			{
				const auto direction = DirectX::XMLoadFloat3(&rect->direction);
				const auto tangent = DirectX::XMLoadFloat3(&rect->tangent);
				const auto cross = DirectX::XMVector3Cross(direction, tangent);
				if (DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(cross)) <= 1.0e-8f)
				{
					throw Diagnostics::Error(std::format("Rect light {} has parallel direction and tangent vectors.", index));
				}
			}
		}
	}

	static void WriteLightFields(std::ostream& output, std::string_view prefix, const SceneLightDesc& light)
	{
		const auto& transform = light.common.worldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};
		const LevelFieldWriter write{output, prefix};
		if (!light.common.name.empty())
		{
			write("Name", light.common.name);
		}
		VisitLightFields(light, position, write);
	}

	void WriteLightingSection(std::ostream& output, const LevelDesc& levelDesc)
	{
		output << "[Lighting]\n";
		std::array<std::size_t, kLightTypes.size()> indices{};
		for (const auto& light : levelDesc.lights)
		{
			const auto type = std::ranges::find_if(kLightTypes, [&light](const LevelLightType& entry) { return entry.Default.index() == light.payload.index(); });
			if (type == kLightTypes.end())
			{
				throw Diagnostics::Error("Level contains an unsupported light payload.");
			}
			auto& index = indices[type - kLightTypes.begin()];
			const auto indexedPrefix = std::format("{}{}", type->Prefix, index++);
			WriteLightFields(output, indexedPrefix, light);
		}
		output << '\n';
	}
}
