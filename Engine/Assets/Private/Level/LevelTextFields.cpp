#include "Level/LevelTextFields.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <cmath>
#include <format>
#include <ostream>

namespace LevelParsing
{
	float ParseFloat(std::string_view value, std::string_view fieldName)
	{
		auto number = Strings::TrimAsciiWhitespace(value);
		if (number.starts_with('+') && !number.starts_with("+-"))
		{
			number.remove_prefix(1);
		}
		float result;
		const auto end = number.data() + number.size();
		const auto parsed = std::from_chars(number.data(), end, result);
		const bool bParsed = parsed.ec == std::errc{} && parsed.ptr == end;
		if (!bParsed || !std::isfinite(result))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", fieldName));
		}
		return result;
	}

	DirectX::XMFLOAT3 ParseFloat3(std::string_view value, std::string_view fieldName)
	{
		const auto first = value.find(',');
		const auto second = first == std::string_view::npos ? std::string_view::npos : value.find(',', first + 1);
		if (second == std::string_view::npos)
		{
			throw Diagnostics::Error(std::format("Invalid {}.", fieldName));
		}
		const float x = ParseFloat(value.substr(0, first), fieldName);
		const float y = ParseFloat(value.substr(first + 1, second - first - 1), fieldName);
		const float z = ParseFloat(value.substr(second + 1), fieldName);
		return {x, y, z};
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

	void ReadValue(std::string_view text, std::string_view field, float& value)
	{
		value = ParseFloat(text, field);
	}

	void ReadValue(std::string_view text, std::string_view field, DirectX::XMFLOAT3& value)
	{
		value = ParseFloat3(text, field);
	}

	void ReadValue(std::string_view text, std::string_view field, bool& value)
	{
		value = ParseBool(text, field);
	}

	void ReadValue(std::string_view text, std::string_view, std::string& value)
	{
		value = Strings::UnquoteCopy(text);
	}

	void WriteValue(std::ostream& output, const DirectX::XMFLOAT3& value, std::string_view separator)
	{
		output << value.x << separator << value.y << separator << value.z;
	}

	void WriteValue(std::ostream& output, bool value)
	{
		output << (value ? "true" : "false");
	}

	void WriteValue(std::ostream& output, float value)
	{
		output << value;
	}

	void WriteValue(std::ostream& output, std::string_view value)
	{
		output << value;
	}
}
