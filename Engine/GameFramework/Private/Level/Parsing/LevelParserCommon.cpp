#include "PCH.h"

#include "Level/Parsing/LevelParserCommon.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <array>
#include <charconv>
#include <cmath>
#include <format>
#include <sstream>

namespace LevelParsing
{
	static bool TryParseFloatValue(std::string_view value, float& outValue)
	{
		const std::string trimmed = Strings::TrimCopy(value);
		std::string_view number(trimmed);
		if (number.starts_with('+'))
		{
			number.remove_prefix(1);
			if (number.starts_with('-'))
			{
				return false;
			}
		}
		const auto parsed = std::from_chars(number.data(), number.data() + number.size(), outValue);
		return parsed.ec == std::errc{} && parsed.ptr == number.data() + number.size() && std::isfinite(outValue);
	}

	static bool TryParseFloat3Value(std::string_view value, DirectX::XMFLOAT3& outValue)
	{
		constexpr std::size_t componentCount = 3;
		std::stringstream stream{std::string(value)};
		std::string segment;
		std::array<float, componentCount> values{};
		for (float& component : values)
		{
			const bool bReadComponent = static_cast<bool>(std::getline(stream, segment, ','));
			const bool bParsedComponent = bReadComponent && TryParseFloatValue(segment, component);
			if (!bParsedComponent)
			{
				return false;
			}
		}
		if (!stream.eof())
		{
			return false;
		}

		outValue = {values.front(), values[1], values.back()};
		return true;
	}

	LevelFileSection ParseSection(std::string_view line)
	{
		const std::string sectionName = Strings::TrimCopy(line.substr(1, line.size() - 2));
		if (sectionName == "Level")
		{
			return LevelFileSection::Level;
		}
		if (sectionName == "Camera")
		{
			return LevelFileSection::Camera;
		}
		if (sectionName == "Sky")
		{
			return LevelFileSection::Sky;
		}
		if (sectionName == "Lighting")
		{
			return LevelFileSection::Lighting;
		}
		if (sectionName == "Objects")
		{
			return LevelFileSection::Objects;
		}
		throw Diagnostics::Error(std::format("Unsupported level section '{}'.", sectionName));
	}

	ParsedLevelLine ParseField(std::string_view line)
	{
		std::string_view key;
		std::string_view value;
		if (!Strings::TrySplitKeyValue(line, '=', key, value))
		{
			throw Diagnostics::Error("Malformed level field.");
		}
		return ParsedLevelLine{.key = std::string(key), .value = std::string(value)};
	}

	float ParseFloat(std::string_view value, std::string_view fieldName)
	{
		float parsed = 0.0f;
		if (!TryParseFloatValue(value, parsed))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", fieldName));
		}
		return parsed;
	}

	DirectX::XMFLOAT3 ParseFloat3(std::string_view value, std::string_view fieldName)
	{
		DirectX::XMFLOAT3 parsed;
		if (!TryParseFloat3Value(value, parsed))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", fieldName));
		}
		return parsed;
	}

	bool ParseBool(std::string_view value, std::string_view fieldName)
	{
		bool bParsed = false;
		if (!Strings::TryParseBool(value, bParsed))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", fieldName));
		}
		return bParsed;
	}
}
