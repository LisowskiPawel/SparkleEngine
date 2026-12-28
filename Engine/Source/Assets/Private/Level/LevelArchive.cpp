// Reads and writes the named fields of a level document, so a section states its fields once for both directions.

#include "Level/LevelArchive.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <vector>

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

	std::optional<std::uint32_t> LevelArchive::SelectIndexedEntry(std::string_view kind)
	{
		const bool bStartsWith = m_key.starts_with(kind);
		if (!bStartsWith)
		{
			return std::nullopt;
		}

		const auto kindSize = kind.size();
		const std::size_t nameBegin = (std::min) (m_key.find_first_not_of("0123456789", kindSize), m_key.size());
		const std::string_view digits = m_key.substr(kind.size(), nameBegin - kind.size());
		const bool bHasLeadingZero = digits.size() > 1 && digits.front() == '0';
		if (bHasLeadingZero)
		{
			const std::string message = std::format("Level field '{}' requires a canonical index.", m_key);
			throw Diagnostics::Error(message);
		}

		SetPrefix(m_key.substr(0, nameBegin));
		auto indexedEntry = ParseIndex(digits, m_key);
		return indexedEntry;
	}

	std::string_view LevelArchive::ReadRecord() noexcept
	{
		m_bRecognized = true;
		return m_text;
	}

	void LevelArchive::WriteField(std::string_view name, std::string_view text)
	{
		const bool bTextEmpty = text.empty();
		if (!bTextEmpty)
		{
			*m_output += std::format("{}{} = {}\n", m_prefix, name, text);
		}
	}

	bool LevelArchive::SerializeText(std::string_view name, std::string_view text)
	{
		const bool bIsLoading = IsLoading();
		if (!bIsLoading)
		{
			WriteField(name, text);
			return false;
		}

		const bool bSelected = m_key.starts_with(m_prefix) && m_key.substr(m_prefix.size()) == name;
		m_bRecognized |= bSelected;
		return bSelected;
	}

	void LevelArchive::Serialize(std::string_view name, float& value)
	{
		const std::string text = std::format("{:.9g}", value);
		const bool bSerializeText = SerializeText(name, text);
		if (bSerializeText)
		{
			value = ParseFloat(m_text, m_key);
		}
	}

	void LevelArchive::Serialize(std::string_view name, bool& bValue)
	{
		const bool bSerializeText = SerializeText(name, bValue ? "true" : "false");
		if (bSerializeText)
		{
			bValue = ParseBool(m_text, m_key);
		}
	}

	void LevelArchive::Serialize(std::string_view name, std::uint32_t& value)
	{
		const std::string text = std::to_string(value);
		const bool bSerializeText = SerializeText(name, text);
		if (bSerializeText)
		{
			value = ParseIndex(m_text, m_key);
		}
	}

	void LevelArchive::Serialize(std::string_view name, std::string& value)
	{
		const bool bSerializeText = SerializeText(name, value);
		if (bSerializeText)
		{
			value = Strings::UnquoteCopy(m_text);
		}
	}

	void LevelArchive::Serialize(std::string_view name, DirectX::XMFLOAT3& value)
	{
		const std::string text = FormatFloat3(value);
		const bool bSerializeText = SerializeText(name, text);
		if (bSerializeText)
		{
			value = ParseFloat3(m_text, m_key);
		}
	}

	float ParseFloat(std::string_view text, std::string_view field)
	{
		std::string_view number = Strings::TrimAsciiWhitespace(text);
		const bool bHasLeadingPlus = number.starts_with('+') && !number.starts_with("+-");
		if (bHasLeadingPlus)
		{
			number.remove_prefix(1);
		}

		float value = 0.0f;
		const char* end = number.data() + number.size();
		auto* const numberData = number.data();
		const std::from_chars_result parsed = std::from_chars(numberData, end, value);
		const bool bParsed = parsed.ec == std::errc{} && parsed.ptr == end;
		const bool bInvalidNumber = !bParsed || !std::isfinite(value);
		if (bInvalidNumber)
		{
			const std::string message = std::format("Invalid {}.", field);
			throw Diagnostics::Error(message);
		}

		return value;
	}

	DirectX::XMFLOAT3 ParseFloat3(std::string_view text, std::string_view field)
	{
		const std::vector<std::string_view> components = Strings::Split(text, ',');
		const bool bComponentsSizeDiffers = components.size() != 3;
		if (bComponentsSizeDiffers)
		{
			const std::string message = std::format("Invalid {}.", field);
			throw Diagnostics::Error(message);
		}

		DirectX::XMFLOAT3 float3 = {ParseFloat(components[0], field), ParseFloat(components[1], field), ParseFloat(components[2], field)};
		return float3;
	}

	bool ParseBool(std::string_view text, std::string_view field)
	{
		bool bValue = false;
		const bool bTryParseBool = Strings::TryParseBool(text, bValue);
		if (!bTryParseBool)
		{
			const std::string message = std::format("Invalid {}.", field);
			throw Diagnostics::Error(message);
		}

		return bValue;
	}

	std::uint32_t ParseIndex(std::string_view text, std::string_view field)
	{
		std::uint32_t index = 0;
		const char* end = text.data() + text.size();
		auto* const textBegin = text.data();
		const std::from_chars_result parsed = std::from_chars(textBegin, end, index);
		const bool bParseFailed = parsed.ec != std::errc{} || parsed.ptr != end;
		if (bParseFailed)
		{
			const std::string message = std::format("Invalid {}.", field);
			throw Diagnostics::Error(message);
		}

		return index;
	}

	std::string FormatFloat3(const DirectX::XMFLOAT3& value)
	{
		auto formatFloat3 = std::format("{:.9g}, {:.9g}, {:.9g}", value.x, value.y, value.z);
		return formatFloat3;
	}
}
