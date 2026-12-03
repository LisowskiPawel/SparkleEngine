#include "PCH.h"

#include "Level/Parsing/LevelParserCommon.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <cmath>
#include <format>

namespace LevelParsing
{
	static bool TryParseFloatValue(std::string_view value, float& outValue)
	{
		std::string_view number = Strings::TrimAsciiWhitespace(value);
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
		const auto first = value.find(',');
		const auto second = first == std::string_view::npos ? std::string_view::npos : value.find(',', first + 1);
		if (second == std::string_view::npos)
		{
			return false;
		}
		const bool bParsedXY = TryParseFloatValue(value.substr(0, first), outValue.x) && TryParseFloatValue(value.substr(first + 1, second - first - 1), outValue.y);
		return bParsedXY && TryParseFloatValue(value.substr(second + 1), outValue.z);
	}

	LevelFileSection ParseSection(std::string_view line)
	{
		const auto sectionName = Strings::TrimAsciiWhitespace(line.substr(1, line.size() - 2));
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
