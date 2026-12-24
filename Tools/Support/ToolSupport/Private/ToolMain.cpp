#include "ToolMain.h"

#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Strings/StringUtils.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <memory>
#include <span>
#include <vector>

#include <Windows.h>
#include <shellapi.h>

namespace SparkleTools
{
	int RunToolMain(ToolMain& runTool)
	{
		Threading::SetCurrentThreadRole(L"Sparkle.ToolMain");
		int count = 0;
		const std::unique_ptr<wchar_t*, decltype(&LocalFree)> nativeArguments(CommandLineToArgvW(GetCommandLineW(), &count), &LocalFree);
		if (!nativeArguments)
		{
			throw Diagnostics::Error("Cannot read process arguments.");
		}
		std::vector<std::string> arguments;
		for (const wchar_t* argument : std::span(nativeArguments.get(), static_cast<std::size_t>(count)))
		{
			arguments.push_back(Strings::ToNarrow(argument));
		}
		std::vector<char*> argumentPointers;
		argumentPointers.reserve(arguments.size() + 1);
		for (auto& argument : arguments)
		{
			argumentPointers.push_back(argument.data());
		}
		argumentPointers.push_back(nullptr);
		return runTool(count, argumentPointers.data());
	}
}
