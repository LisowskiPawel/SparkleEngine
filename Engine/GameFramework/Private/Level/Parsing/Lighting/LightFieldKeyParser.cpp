#include "PCH.h"

#include "Level/Parsing/Lighting/LightFieldKeyParser.h"

#include "Core/Public/Diagnostics/Error.h"

#include <array>
#include <charconv>
#include <format>

namespace LevelParsing
{
	struct LightFieldPrefix final
	{
		std::string_view Text;
		SceneLightKind Kind = SceneLightKind::Unknown;
	};

	static constexpr std::array<LightFieldPrefix, 4> kPrefixes = {{
	    {"DirectionalLight", SceneLightKind::Directional},
	    {"PointLight", SceneLightKind::Point},
	    {"SpotLight", SceneLightKind::Spot},
	    {"RectLight", SceneLightKind::Rect},
	}};

	static ParsedLightFieldKey ParseIndexedField(std::string_view key, const LightFieldPrefix& prefix)
	{
		const auto suffix = key.substr(prefix.Text.size());
		const auto* end = suffix.data() + suffix.size();
		std::size_t index = 0;
		const auto parsed = std::from_chars(suffix.data(), end, index);
		const auto digits = static_cast<std::size_t>(parsed.ptr - suffix.data());
		const bool bLeadingZero = digits > 1 && suffix.front() == '0';
		const bool bMissingIndexOrProperty = parsed.ec != std::errc{} || parsed.ptr == end;
		if (bMissingIndexOrProperty || bLeadingZero)
		{
			throw Diagnostics::Error(std::format("Lighting field '{}' requires a canonical index and a property name.", key));
		}
		return {.Kind = prefix.Kind, .Index = index, .Field = suffix.substr(digits)};
	}

	ParsedLightFieldKey ParseLightFieldKey(std::string_view key)
	{
		for (const LightFieldPrefix& prefix : kPrefixes)
		{
			if (key.starts_with(prefix.Text))
			{
				return ParseIndexedField(key, prefix);
			}
		}
		throw Diagnostics::Error(std::format("Unsupported lighting field '{}'.", key));
	}
}
