#include "PCH.h"

#include "Startup/ApplicationCommandLineCVars.h"

#include "Core/Public/Console/CVarControl.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Console/CVarRegistry.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Process/CommandLineUtils.h"

#include <Windows.h>
#include <string>
#include <string_view>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogApplicationCVars, "Application.CVars");

namespace ApplicationCommandLineCVars
{

	static void ApplyAssignment(std::string_view assignment)
	{
		const std::size_t separator = assignment.find('=');
		if (separator == std::string_view::npos || separator == 0 || separator + 1 >= assignment.size())
		{
			return;
		}

		CVarControlRequest request{.Operation = CVarControlOperation::Set, .Entries = {{std::string(assignment.substr(0, separator)), std::string(assignment.substr(separator + 1))}}};

		const auto result = ExecuteCVarControl(ConsoleVariableRegistry::Get(), std::move(request));
		if (!result.Error.empty())
		{
			SPDLOG_LOGGER_WARN(LogApplicationCVars, "Startup CVar override: {}", result.Error);
		}
	}

	void Apply()
	{
		std::wstring_view commandLine{GetCommandLineW()};
		std::size_t offset = 0;
		while (offset < commandLine.size())
		{
			const std::wstring_view wideToken = CommandLine::ReadToken(commandLine, offset);
			if (wideToken.empty())
			{
				continue;
			}

			const std::string token = Strings::ToNarrow(wideToken);
			constexpr std::string_view cvarEqualsPrefix = "--cvar=";
			if (Strings::StartsWithIgnoreCase(token, cvarEqualsPrefix))
			{
				const std::string_view assignment = std::string_view(token).substr(cvarEqualsPrefix.size());
				ApplyAssignment(assignment);
				continue;
			}

			if (Strings::EqualsIgnoreCase(token, "--cvar") || Strings::EqualsIgnoreCase(token, "--set-cvar"))
			{
				const std::wstring_view wideValue = CommandLine::ReadToken(commandLine, offset);
				const std::string assignment = Strings::ToNarrow(wideValue);
				ApplyAssignment(assignment);
			}
		}
	}
}
