#include "PCH.h"

#include "LightFieldParser.h"
#include "LightFieldKeyParser.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Diagnostics/Verify.h"
#include "Core/Public/Strings/StringUtils.h"

#include <cstddef>
#include <format>
#include <string_view>
#include <type_traits>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_lightFieldParserLogger, "GameFramework.LightFieldParser");

namespace LevelParsing
{
	[[noreturn]] static void UnsupportedField(SceneLightKind kind, std::string_view field);

	static void SetLightPosition(SceneLightCommonDesc& common, const DirectX::XMFLOAT3& position) noexcept
	{
		common.worldTransform._41 = position.x;
		common.worldTransform._42 = position.y;
		common.worldTransform._43 = position.z;
	}

	static std::string_view GetLightKindName(SceneLightKind kind) noexcept
	{
		switch (kind)
		{
			case SceneLightKind::Directional:
				return "directional";
			case SceneLightKind::Point:
				return "point";
			case SceneLightKind::Spot:
				return "spot";
			case SceneLightKind::Rect:
				return "rect";
			default:
				return "unknown";
		}
	}

	static SceneLightDesc CreateLight(SceneLightKind kind)
	{
		SceneLightDesc light;
		switch (kind)
		{
			case SceneLightKind::Directional:
				light.payload = SceneDirectionalLightDesc{};
				break;
			case SceneLightKind::Point:
				light.payload = PointLightDesc{};
				break;
			case SceneLightKind::Spot:
				light.payload = SpotLightDesc{};
				break;
			case SceneLightKind::Rect:
				light.payload = RectLightDesc{};
				break;
			case SceneLightKind::Unknown:
			default:
				Diagnostics::Fatal(g_lightFieldParserLogger, __FILE__, __LINE__, "Light field parser received an unknown light kind.");
		}
		return light;
	}

	static SceneLightDesc& ResolveLight(std::vector<SceneLightDesc>& lights, SceneLightKind kind, std::size_t kindIndex)
	{
		std::size_t currentKindIndex = 0;
		for (SceneLightDesc& light : lights)
		{
			if (light.GetKind() != kind)
			{
				continue;
			}
			if (currentKindIndex == kindIndex)
			{
				return light;
			}
			++currentKindIndex;
		}

		if (currentKindIndex != kindIndex)
		{
			throw Diagnostics::Error("Light indices must be contiguous for each light kind.");
		}
		lights.push_back(CreateLight(kind));
		return lights.back();
	}

	static bool ParseCommonField(std::string_view field, std::string_view text, SceneLightCommonDesc& common)
	{
		if (field == "Name")
		{
			common.name = Strings::UnquoteCopy(text);
			if (common.name.empty())
			{
				throw Diagnostics::Error("Light name cannot be empty.");
			}
			return true;
		}
		if (field == "Color")
		{
			common.color = ParseFloat3(text, "light color");
			return true;
		}
		if (field == "Visible")
		{
			common.bVisible = ParseBool(text, "light visibility");
			return true;
		}
		if (field == "Position")
		{
			const DirectX::XMFLOAT3 position = ParseFloat3(text, "light position");
			SetLightPosition(common, position);
			return true;
		}
		return false;
	}

	static void ParseDirectionalField(std::string_view field, std::string_view text, SceneLightDesc& light)
	{
		SceneDirectionalLightDesc& value = *light.GetDirectional();
		if (field == "Direction")
		{
			value.direction = ParseFloat3(text, "directional light direction");
		}
		else if (field == "CastShadow")
		{
			value.bCastShadow = ParseBool(text, "directional light shadow flag");
		}
		else if (field == "IlluminanceLux")
		{
			value.illuminance = ParseFloat(text, "directional light illuminance");
		}
		else if (field == "AngularSizeRadians")
		{
			value.angularSizeRadians = ParseFloat(text, "directional light angular size");
		}
		else
		{
			UnsupportedField(SceneLightKind::Directional, field);
		}
	}

	template <typename TLight> static bool ParseLocalLightField(std::string_view field, std::string_view text, TLight& value)
	{
		constexpr bool bSpot = std::is_same_v<TLight, SpotLightDesc>;
		if (field == "LuminousIntensityCandela")
		{
			value.luminousIntensity = ParseFloat(text, bSpot ? "spot light luminous intensity" : "point light luminous intensity");
		}
		else if (field == "Range")
		{
			value.range = ParseFloat(text, bSpot ? "spot light range" : "point light range");
		}
		else if (field == "Radius")
		{
			value.radius = ParseFloat(text, bSpot ? "spot light radius" : "point light radius");
		}
		else if (field == "DistanceAttenuationCoefficients")
		{
			value.distanceAttenuationCoefficients = ParseFloat3(text, bSpot ? "spot light distance attenuation coefficients" : "point light distance attenuation coefficients");
		}
		else if (field == "CastShadow")
		{
			value.bCastShadow = ParseBool(text, bSpot ? "spot light shadow flag" : "point light shadow flag");
		}
		else
		{
			return false;
		}
		return true;
	}

	static void ParseSpotField(std::string_view field, std::string_view text, SceneLightDesc& light)
	{
		SpotLightDesc& value = *light.GetSpot();
		if (ParseLocalLightField(field, text, value))
		{
			return;
		}
		if (field == "Direction")
		{
			value.direction = ParseFloat3(text, "spot light direction");
		}
		else if (field == "InnerAngleRadians")
		{
			value.innerAngleRadians = ParseFloat(text, "spot light inner angle");
		}
		else if (field == "OuterAngleRadians")
		{
			value.outerAngleRadians = ParseFloat(text, "spot light outer angle");
		}
		else
		{
			UnsupportedField(SceneLightKind::Spot, field);
		}
	}

	static void ParseRectField(std::string_view field, std::string_view text, SceneLightDesc& light)
	{
		RectLightDesc& value = *light.GetRect();
		if (field == "LuminanceCdPerM2")
		{
			value.luminance = ParseFloat(text, "rect light luminance");
		}
		else if (field == "Direction")
		{
			value.direction = ParseFloat3(text, "rect light direction");
		}
		else if (field == "Tangent")
		{
			value.tangent = ParseFloat3(text, "rect light tangent");
		}
		else if (field == "Width")
		{
			value.width = ParseFloat(text, "rect light width");
		}
		else if (field == "Height")
		{
			value.height = ParseFloat(text, "rect light height");
		}
		else if (field == "CastShadow")
		{
			value.bCastShadow = ParseBool(text, "rect light shadow flag");
		}
		else
		{
			UnsupportedField(SceneLightKind::Rect, field);
		}
	}

	[[noreturn]] static void UnsupportedField(SceneLightKind kind, std::string_view field)
	{
		throw Diagnostics::Error(std::format("Unsupported {} light field '{}'.", GetLightKindName(kind), field));
	}

	void ParseLightField(std::string_view key, std::string_view value, std::vector<SceneLightDesc>& lights)
	{
		const ParsedLightFieldKey field = ParseLightFieldKey(key);
		SceneLightDesc& light = ResolveLight(lights, field.Kind, field.Index);
		if (ParseCommonField(field.Field, value, light.common))
		{
			return;
		}
		switch (field.Kind)
		{
			case SceneLightKind::Directional:
				ParseDirectionalField(field.Field, value, light);
				return;
			case SceneLightKind::Point:
				if (!ParseLocalLightField(field.Field, value, *light.GetPoint()))
				{
					UnsupportedField(SceneLightKind::Point, field.Field);
				}
				return;
			case SceneLightKind::Spot:
				ParseSpotField(field.Field, value, light);
				return;
			case SceneLightKind::Rect:
				ParseRectField(field.Field, value, light);
				return;
			case SceneLightKind::Unknown:
			default:
				Diagnostics::Fatal(g_lightFieldParserLogger, __FILE__, __LINE__, "Light field parser received an unknown light kind.");
		}
	}
}
