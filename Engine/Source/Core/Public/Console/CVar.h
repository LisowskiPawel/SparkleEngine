#pragma once

#include "Core/Public/CoreAPI.h"
#include "Core/Public/Strings/StringUtils.h"

#include <atomic>
#include <charconv>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>

template <typename T> concept CVarValueType = std::is_arithmetic_v<T> || std::is_enum_v<T>;

class SPARKLE_CORE_API ConsoleVariableBase
{
public:
	// Registers the variable for the process lifetime. Names must be unique.
	ConsoleVariableBase(std::string_view name, std::string_view description) noexcept;
	virtual ~ConsoleVariableBase() = default;

	ConsoleVariableBase(const ConsoleVariableBase&) = delete;
	ConsoleVariableBase& operator=(const ConsoleVariableBase&) = delete;

	static std::span<ConsoleVariableBase* const> GetRegistered() noexcept;
	static ConsoleVariableBase* Find(std::string_view name) noexcept;

	std::string_view GetName() const noexcept { return m_name; }

	std::string_view GetDescription() const noexcept { return m_description; }

	virtual std::string GetValueAsString() const = 0;
	virtual const char* GetValueTypeName() const noexcept = 0;
	// Returns the reason a value cannot be assigned, or null when it can.
	virtual const char* CheckValue(std::string_view text) const = 0;
	virtual void AssignValue(std::string_view text) = 0;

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
	}

	T Get() const noexcept { return m_value.load(); }

	void Set(T value) noexcept { m_value.store(value); }

	std::string GetValueAsString() const override
	{
		if constexpr (bBool)
		{
			return Get() ? "true" : "false";
		}
		return std::to_string(static_cast<Scalar>(Get()));
	}

	const char* GetValueTypeName() const noexcept override
	{
		constexpr const char* integerName = std::is_signed_v<T> ? "integer" : "unsigned integer";
		constexpr const char* numberName = std::is_integral_v<T> ? integerName : "float";
		constexpr const char* scalarName = bEnum ? "enum" : numberName;
		return bBool ? "bool" : scalarName;
	}

	const char* CheckValue(std::string_view text) const override
	{
		T value{};
		return ParseValue(text, value);
	}

	void AssignValue(std::string_view text) override
	{
		T value{};
		if (ParseValue(text, value) == nullptr)
		{
			Set(value);
		}
	}

	static const char* ParseValue(std::string_view text, T& value)
	{
		if constexpr (bBool)
		{
			return Strings::TryParseBool(text, value) ? nullptr : "expected bool value: true/false, 1/0, on/off, or yes/no";
		}
		else
		{
			text = Strings::TrimAsciiWhitespace(text);
			const auto* end = text.data() + text.size();
			Scalar scalar{};
			const auto parsed = std::from_chars(text.data(), end, scalar);
			if (parsed.ec != std::errc{} || parsed.ptr != end)
			{
				return std::is_floating_point_v<T> ? "expected floating-point value" : "expected integer value";
			}
			value = static_cast<T>(scalar);
			if constexpr (requires { IsValidConsoleVariableValue(value); })
			{
				return IsValidConsoleVariableValue(value) ? nullptr : "numeric enum value is outside the supported domain";
			}
			return nullptr;
		}
	}

private:
	static constexpr bool bBool = std::is_same_v<T, bool>;
	static constexpr bool bEnum = std::is_enum_v<T>;
	using Scalar = typename std::conditional_t<bEnum, std::underlying_type<T>, std::type_identity<T>>::type;

	// Atomic values protect incidental readers; batches still require the execution owner.
	std::atomic<T> m_value;
};
