#pragma once

#include "Core/Public/Console/CVarRegistry.h"
#include "Core/Public/CoreAPI.h"
#include "Core/Public/Strings/StringUtils.h"

#include <string>
#include <atomic>
#include <charconv>
#include <string_view>
#include <type_traits>

template <typename T> concept CVarValueType = std::is_arithmetic_v<T> || std::is_enum_v<T>;

class SPARKLE_CORE_API ConsoleVariableBase
{
public:
	ConsoleVariableBase(std::string_view name, std::string_view description) noexcept;
	virtual ~ConsoleVariableBase() = default;

	ConsoleVariableBase(const ConsoleVariableBase&) = delete;
	ConsoleVariableBase& operator=(const ConsoleVariableBase&) = delete;
	ConsoleVariableBase(ConsoleVariableBase&&) = delete;
	ConsoleVariableBase& operator=(ConsoleVariableBase&&) = delete;

	std::string_view GetName() const noexcept { return m_name; }

	std::string_view GetDescription() const noexcept { return m_description; }

	virtual std::string GetValueAsString() const = 0;
	virtual std::string GetValueTypeName() const = 0;
	virtual bool TrySetValueFromString(std::string_view value, std::string& errorMessage) = 0;
	virtual bool ValidateValueFromString(std::string_view value, std::string& errorMessage) const = 0;

private:
	std::string_view m_name;
	std::string_view m_description;
};

template <CVarValueType T> class ConsoleVariable final : public ConsoleVariableBase
{
public:
	ConsoleVariable(std::string_view name, T defaultValue, std::string_view description = {}) noexcept :
	    ConsoleVariableBase(name, description),
	    m_value(defaultValue)
	{
		ConsoleVariableRegistry::Get().Register(*this);
	}

	~ConsoleVariable() override = default;

	ConsoleVariable(const ConsoleVariable&) = delete;
	ConsoleVariable& operator=(const ConsoleVariable&) = delete;
	ConsoleVariable(ConsoleVariable&&) = delete;
	ConsoleVariable& operator=(ConsoleVariable&&) = delete;

	T Get() const noexcept { return m_value.load(); }

	void Set(T value) noexcept { m_value.store(value); }

	std::string GetValueAsString() const override { return FormatValue(Get()); }

	std::string GetValueTypeName() const override { return ResolveValueTypeName(); }

	bool TrySetValueFromString(std::string_view value, std::string& errorMessage) override
	{
		T parsedValue{};
		if (!ParseValue(value, parsedValue, errorMessage))
		{
			return false;
		}

		Set(parsedValue);
		return true;
	}

	bool ValidateValueFromString(std::string_view value, std::string& errorMessage) const override
	{
		T typedValue{};
		return ParseValue(value, typedValue, errorMessage);
	}

private:
	static std::string FormatValue(const T& value)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return value ? "true" : "false";
		}
		else if constexpr (std::is_enum_v<T>)
		{
			return std::to_string(static_cast<std::underlying_type_t<T>>(value));
		}
		else
		{
			return std::to_string(value);
		}
	}

	template <typename Number> static bool ParseNumber(std::string_view text, Number& value)
	{
		const auto trimmed = Strings::TrimAsciiWhitespace(text);
		if (trimmed.empty())
		{
			return false;
		}

		const char* end = trimmed.data() + trimmed.size();
		const auto result = std::from_chars(trimmed.data(), end, value);
		return result.ec == std::errc{} && result.ptr == end;
	}

public:
	static bool ParseValue(std::string_view value, T& parsedValue, std::string& errorMessage)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			if (Strings::TryParseBool(value, parsedValue))
			{
				return true;
			}

			errorMessage = "expected bool value: true/false, 1/0, on/off, or yes/no";
			return false;
		}
		else if constexpr (std::is_enum_v<T>)
		{
			std::underlying_type_t<T> underlyingValue{};
			if (!ParseNumber(value, underlyingValue))
			{
				errorMessage = "expected numeric enum value";
				return false;
			}

			parsedValue = static_cast<T>(underlyingValue);
			// Enum owners may supply an ADL validator; validation and commit use this same parser.
			if constexpr (requires { IsValidConsoleVariableValue(parsedValue); })
			{
				if (!IsValidConsoleVariableValue(parsedValue))
				{
					errorMessage = "numeric enum value is outside the supported domain";
					return false;
				}
			}
			return true;
		}
		else if constexpr (std::is_integral_v<T>)
		{
			if (!ParseNumber(value, parsedValue))
			{
				errorMessage = "expected integer value";
				return false;
			}
			return true;
		}
		else
		{
			if (!ParseNumber(value, parsedValue))
			{
				errorMessage = "expected floating-point value";
				return false;
			}
			return true;
		}
	}

private:
	static std::string ResolveValueTypeName()
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return "bool";
		}
		else if constexpr (std::is_enum_v<T>)
		{
			return "enum";
		}
		else if constexpr (std::is_integral_v<T>)
		{
			return std::is_signed_v<T> ? "integer" : "unsigned integer";
		}
		else
		{
			return "float";
		}
	}

	// Value synchronization protects incidental readers; frame-consistent batches still require the execution owner.
	std::atomic<T> m_value;
};
