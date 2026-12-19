#include "Startup/ApplicationCommandLineCVars.h"

#include "Core/Public/Console/CVarControl.h"
#include "Core/Public/Diagnostics/Logger.h"
#include "Core/Public/Console/CVarRegistry.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Process/CommandLineUtils.h"

#include <string>
#include <string_view>
#include <utility>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogApplicationCVars, "Application.CVars");

namespace ApplicationCommandLineCVars
{
	static void ApplyAssignment(std::string_view assignment)
	{
		const std::size_t separator = assignment.find('=');
		const bool bHasName = separator != std::string_view::npos && separator != 0;
		const bool bHasValue = bHasName && separator + 1 < assignment.size();
		if (!bHasValue)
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
		const auto arguments = CommandLine::ReadProcessArguments();
		constexpr std::string_view cvarEqualsPrefix = "--cvar=";
		for (std::size_t next = 1; next < arguments.size();)
		{
			const std::string_view token = arguments[next++];
			if (Strings::StartsWithIgnoreCase(token, cvarEqualsPrefix))
			{
				ApplyAssignment(token.substr(cvarEqualsPrefix.size()));
				continue;
			}
			const bool bAssignmentOption = Strings::EqualsIgnoreCase(token, "--cvar") || Strings::EqualsIgnoreCase(token, "--set-cvar");
			if (bAssignmentOption && next < arguments.size())
			{
				ApplyAssignment(arguments[next++]);
			}
		}
	}
}
