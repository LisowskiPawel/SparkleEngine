#include "PCH.h"

#include "Core/Public/Process/CommandLineUtils.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"

#include <memory>

#include <shellapi.h>

namespace CommandLine
{
	std::vector<std::string> ReadProcessArguments()
	{
		int count = 0;
		const wchar_t* commandLine = GetCommandLineW();
		wchar_t** parsedArguments = CommandLineToArgvW(commandLine, &count);
		std::unique_ptr<wchar_t*, decltype(&LocalFree)> arguments(parsedArguments, &LocalFree);
		if (!arguments)
		{
			throw Diagnostics::Error("Cannot read process arguments.");
		}
		std::vector<std::string> values;
		values.reserve(static_cast<std::size_t>(count));
		for (int index = 0; index < count; ++index)
		{
			values.push_back(Strings::ToNarrow(arguments.get()[index]));
		}
		return values;
	}
}
