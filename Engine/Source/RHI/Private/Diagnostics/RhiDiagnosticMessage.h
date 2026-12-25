// Describes one message reported by a backend debug layer.
#pragma once

#include <cstdint>
#include <string>

enum class RhiDiagnosticMessageSeverity : std::uint8_t
{
	Verbose = 0,
	Info = 1,
	Warning = 2,
	Error = 3,
	Fatal = 4,
};

enum class RhiDiagnosticMessageCategory : std::uint8_t
{
	General = 0,
	Validation = 1,
	Performance = 2,
	ResourceLifetime = 3,
	Shader = 4,
	Driver = 5,
	Capture = 6,
};

struct RhiDiagnosticMessage
{
	RhiDiagnosticMessageSeverity Severity = RhiDiagnosticMessageSeverity::Info;
	RhiDiagnosticMessageCategory Category = RhiDiagnosticMessageCategory::General;
	std::string Text = {};
};
