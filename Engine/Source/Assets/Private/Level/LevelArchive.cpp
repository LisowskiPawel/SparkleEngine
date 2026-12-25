#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <charconv>
#include <cmath>
#include <format>

namespace LevelParsing
{
	LevelArchive::LevelArchive(std::string_view key, std::string_view text) noexcept :
		m_key(key),
		m_text(text)
	{
	}

	LevelArchive::LevelArchive(std::string& output) noexcept :
		m_output(&output)
	{
	}

	std::string_view LevelArchive::ReadRecord() noexcept
	{
		m_bRecognized = true;
		return m_text;
	}

	void LevelArchive::WriteField(std::string_view name, std::string_view text)
	{
		if (!text.empty())
		{
			*m_output += std::format("{}{} = {}\n", m_prefix, name, text);
		}
	}

	bool LevelArchive::SelectField(std::string_view name) noexcept
	{
		const bool bSelected = m_key.starts_with(m_prefix) && m_key.substr(m_prefix.size()) == name;
		m_bRecognized |= bSelected;
		return bSelected;
	}

	void LevelArchive::Serialize(std::string_view name, float& value)
	{
		if (!IsLoading())
		{
			WriteField(name, std::format("{:.9g}", value));
		}
		else if (SelectField(name))
		{
			value = ParseFloat(m_text, m_key);
		}
	}

	void LevelArchive::Serialize(std::string_view name, bool& value)
	{
		if (!IsLoading())
		{
			WriteField(name, value ? "true" : "false");
		}
		else if (SelectField(name))
		{
			value = ParseBool(m_text, m_key);
		}
	}

	void LevelArchive::Serialize(std::string_view name, std::string& value)
	{
		if (!IsLoading())
		{
			WriteField(name, value);
		}
		else if (SelectField(name))
		{
			value = Strings::UnquoteCopy(m_text);
		}
	}

	void LevelArchive::Serialize(std::string_view name, DirectX::XMFLOAT3& value)
	{
		if (!IsLoading())
		{
			const auto text = FormatFloat3(value);
			WriteField(name, text);
		}
		else if (SelectField(name))
		{
			value = ParseFloat3(m_text, m_key);
		}
	}

	float ParseFloat(std::string_view text, std::string_view field)
	{
		auto number = Strings::TrimAsciiWhitespace(text);
		if (number.starts_with('+') && !number.starts_with("+-"))
		{
			number.remove_prefix(1);
		}

		float value = 0.0f;
		const auto* end = number.data() + number.size();
		const auto parsed = std::from_chars(number.data(), end, value);
		const bool bParsed = parsed.ec == std::errc{} && parsed.ptr == end;
		if (!bParsed || !std::isfinite(value))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", field));
		}
		return value;
	}

	DirectX::XMFLOAT3 ParseFloat3(std::string_view text, std::string_view field)
	{
		const auto components = Strings::Split(text, ',');
		if (components.size() != 3)
		{
			throw Diagnostics::Error(std::format("Invalid {}.", field));
		}
		return {ParseFloat(components[0], field), ParseFloat(components[1], field), ParseFloat(components[2], field)};
	}

	bool ParseBool(std::string_view text, std::string_view field)
	{
		bool bValue = false;
		if (!Strings::TryParseBool(text, bValue))
		{
			throw Diagnostics::Error(std::format("Invalid {}.", field));
		}
		return bValue;
	}

	std::uint32_t ParseIndex(std::string_view text, std::string_view field)
	{
		std::uint32_t index = 0;
		const auto* end = text.data() + text.size();
		const auto parsed = std::from_chars(text.data(), end, index);
		if (parsed.ec != std::errc{} || parsed.ptr != end)
		{
			throw Diagnostics::Error(std::format("Invalid {}.", field));
		}
		return index;
	}

	std::string FormatFloat3(const DirectX::XMFLOAT3& value)
	{
		return std::format("{:.9g}, {:.9g}, {:.9g}", value.x, value.y, value.z);
	}
}
