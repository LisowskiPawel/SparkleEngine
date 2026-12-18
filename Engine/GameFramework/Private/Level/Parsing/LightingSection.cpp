#include "PCH.h"

#include "Level/Parsing/LightingSection.h"
#include "Level/Parsing/LevelParserCommon.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <format>
#include <iomanip>
#include <ostream>
#include <type_traits>

namespace LevelParsing
{
	struct LightFieldPrefix final
	{
		std::string_view Text;
		SceneLightKind Kind;
	};

	static constexpr std::array<LightFieldPrefix, 4> kLightPrefixes{{
	    {"DirectionalLight", SceneLightKind::Directional},
	    {"PointLight", SceneLightKind::Point},
	    {"SpotLight", SceneLightKind::Spot},
	    {"RectLight", SceneLightKind::Rect},
	}};

	static SceneLightPayload DefaultLightPayload(SceneLightKind kind)
	{
		switch (kind)
		{
			case SceneLightKind::Directional:
				return SceneDirectionalLightDesc{};
			case SceneLightKind::Point:
				return PointLightDesc{};
			case SceneLightKind::Spot:
				return SpotLightDesc{};
			case SceneLightKind::Rect:
				return RectLightDesc{};
			default:
				throw Diagnostics::Error("Level contains an unsupported light kind.");
		}
	}

	static SceneLightDesc& ResolveLight(std::vector<SceneLightDesc>& lights, SceneLightKind kind, std::size_t index)
	{
		for (auto& light : lights)
		{
			if (light.GetKind() != kind)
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
		return lights.emplace_back(SceneLightDesc{.common = {}, .payload = DefaultLightPayload(kind)});
	}

	// Reading and writing instantiate the same typed field list with mutable and const values.
	template <typename Light, typename Visit> static void VisitLightFields(Light& light, DirectX::XMFLOAT3& position, const Visit& visit)
	{
		visit("Name", light.common.name);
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
				    visit("LuminousIntensityCandela", value.luminousIntensity);
				    if constexpr (std::is_same_v<Payload, SpotLightDesc>)
				    {
					    visit("Direction", value.direction);
				    }
				    visit("Range", value.range);
				    visit("Radius", value.radius);
				    visit("DistanceAttenuationCoefficients", value.distanceAttenuationCoefficients);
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
			    if constexpr (!std::is_same_v<Payload, std::monostate>)
			    {
				    visit("CastShadow", value.bCastShadow);
			    }
		    },
		    light.payload);
	}

	static void ReadLightValue(std::string_view text, std::string_view key, std::string& name)
	{
		name = Strings::UnquoteCopy(text);
		if (name.empty())
		{
			throw Diagnostics::Error(std::format("Light name '{}' cannot be empty.", key));
		}
	}

	static void ReadLightValue(std::string_view text, std::string_view key, DirectX::XMFLOAT3& value)
	{
		value = ParseFloat3(text, key);
	}

	static void ReadLightValue(std::string_view text, std::string_view key, float& value)
	{
		value = ParseFloat(text, key);
	}

	static void ReadLightValue(std::string_view text, std::string_view key, bool& value)
	{
		value = ParseBool(text, key);
	}

	static void ParseIndexedLightField(std::string_view key, std::string_view suffix, std::string_view text, SceneLightKind kind, std::vector<SceneLightDesc>& lights)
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

		auto& light = ResolveLight(lights, kind, index);
		auto& transform = light.common.worldTransform;
		DirectX::XMFLOAT3 position{transform._41, transform._42, transform._43};
		const std::string_view field(parsed.ptr, end);
		bool bParsed = false;
		VisitLightFields(
		    light,
		    position,
		    [&](std::string_view name, auto& value)
		    {
			    if (field == name)
			    {
				    ReadLightValue(text, key, value);
				    bParsed = true;
			    }
		    });
		if (!bParsed)
		{
			throw Diagnostics::Error(std::format("Unsupported lighting field '{}'.", key));
		}
		transform._41 = position.x;
		transform._42 = position.y;
		transform._43 = position.z;
	}

	void ParseLightField(std::string_view key, std::string_view value, std::vector<SceneLightDesc>& lights)
	{
		for (const auto& prefix : kLightPrefixes)
		{
			if (key.starts_with(prefix.Text))
			{
				ParseIndexedLightField(key, key.substr(prefix.Text.size()), value, prefix.Kind, lights);
				return;
			}
		}
		throw Diagnostics::Error(std::format("Unsupported lighting field '{}'.", key));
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
		VisitLightFields(
		    light,
		    position,
		    [&](std::string_view name, const auto& value)
		    {
			    using Field = std::remove_cvref_t<decltype(value)>;
			    if constexpr (std::is_same_v<Field, std::string>)
			    {
				    if (value.empty())
				    {
					    return;
				    }
			    }
			    output << prefix << name << " = ";
			    if constexpr (std::is_same_v<Field, DirectX::XMFLOAT3>)
			    {
				    output << value.x << ", " << value.y << ", " << value.z;
			    }
			    else if constexpr (std::is_same_v<Field, bool>)
			    {
				    output << (value ? "true" : "false");
			    }
			    else
			    {
				    output << value;
			    }
			    output << '\n';
		    });
	}

	void WriteLightingSection(std::ostream& output, const LevelDesc& levelDesc)
	{
		output << std::setprecision(9) << "[Lighting]\n";
		std::array<std::size_t, kLightPrefixes.size()> indices{};
		for (const auto& light : levelDesc.lights)
		{
			const auto prefix = std::ranges::find(kLightPrefixes, light.GetKind(), &LightFieldPrefix::Kind);
			if (prefix == kLightPrefixes.end())
			{
				throw Diagnostics::Error("Level contains an unsupported light payload.");
			}
			auto& index = indices[prefix - kLightPrefixes.begin()];
			const auto indexedPrefix = std::format("{}{}", prefix->Text, index++);
			WriteLightFields(output, indexedPrefix, light);
		}
		output << '\n';
	}
}
