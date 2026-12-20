#pragma once

#include "Core/Public/Console/CVarRegistry.h"
#include "Core/Public/CoreAPI.h"
#include "Core/Public/Strings/StringUtils.h"

#include <string>
#include <atomic>
#include <charconv>
#include <functional>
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

	std::string_view GetName() const noexcept { return m_name; }

	std::string_view GetDescription() const noexcept { return m_description; }

	virtual std::string GetValueAsString() const = 0;
	virtual std::string GetValueTypeName() const = 0;
	virtual std::function<void()> PrepareWrite(std::string_view value, std::string& errorMessage) = 0;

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

	T Get() const noexcept { return m_value.load(); }

	void Set(T value) noexcept { m_value.store(value); }

	std::string GetValueAsString() const override
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return Get() ? "true" : "false";
		}
		return std::to_string(static_cast<Scalar>(Get()));
	}

	std::string GetValueTypeName() const override { return DescribeValue().Name; }

	std::function<void()> PrepareWrite(std::string_view value, std::string& errorMessage) override
	{
		T parsedValue{};
		if (!ParseValue(value, parsedValue, errorMessage))
		{
			return {};
		}
		return [this, parsedValue]() noexcept
		{
			Set(parsedValue);
		};
	}

	static bool ParseValue(std::string_view value, T& parsedValue, std::string& errorMessage)
	{
		if (!TryParse(value, parsedValue))
		{
			errorMessage = DescribeValue().ParseError;
			return false;
		}
		if constexpr (bEnum && requires { IsValidConsoleVariableValue(parsedValue); })
		{
			if (!IsValidConsoleVariableValue(parsedValue))
			{
				errorMessage = "numeric enum value is outside the supported domain";
				return false;
			}
		}
		return true;
	}

private:
	static constexpr bool bEnum = std::is_enum_v<T>;
	using Scalar = typename std::conditional_t<bEnum, std::underlying_type<T>, std::type_identity<T>>::type;

	struct ValueText final
	{
		const char* Name;
		const char* ParseError;
	};

	static consteval ValueText DescribeValue()
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return {"bool", "expected bool value: true/false, 1/0, on/off, or yes/no"};
		}
		if constexpr (bEnum)
		{
			return {"enum", "expected numeric enum value"};
		}
		if constexpr (std::is_integral_v<T>)
		{
			return {std::is_signed_v<T> ? "integer" : "unsigned integer", "expected integer value"};
		}
		return {"float", "expected floating-point value"};
	}

	static bool TryParse(std::string_view text, T& value)
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			return Strings::TryParseBool(text, value);
		}
		else
		{
			const auto trimmed = Strings::TrimAsciiWhitespace(text);
			if (trimmed.empty())
			{
				return false;
			}
			Scalar scalar{};
			const auto end = trimmed.data() + trimmed.size();
			const auto parsed = std::from_chars(trimmed.data(), end, scalar);
			if (parsed.ec != std::errc{} || parsed.ptr != end)
			{
				return false;
			}
			value = static_cast<T>(scalar);
			return true;
		}
	}

	// Atomic values protect incidental readers; batches still require the execution owner.
	std::atomic<T> m_value;
};
