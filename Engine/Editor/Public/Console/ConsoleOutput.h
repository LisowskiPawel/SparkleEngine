#pragma once

#include <cstdint>
#include <string>
#include <utility>

enum class ConsoleCommandSeverity : std::uint8_t
{
	Info = 0,
	Warning,
	Error,
};

struct ConsoleOutputRecord final
{
	ConsoleCommandSeverity Severity = ConsoleCommandSeverity::Info;
	std::string Text;

	bool IsError() const noexcept { return Severity == ConsoleCommandSeverity::Error; }

	static ConsoleOutputRecord Success(std::string text = {}) { return {ConsoleCommandSeverity::Info, std::move(text)}; }
	static ConsoleOutputRecord Warning(std::string text) { return {ConsoleCommandSeverity::Warning, std::move(text)}; }
	static ConsoleOutputRecord Error(std::string text) { return {ConsoleCommandSeverity::Error, std::move(text)}; }
};
