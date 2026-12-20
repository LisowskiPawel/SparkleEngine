#include "ToolMain.h"

#include "Core/Public/Process/CommandLineUtils.h"
#include "Core/Public/Threading/ThreadOwnership.h"

#include <vector>

namespace SparkleTools
{
	int RunToolMain(ToolMain& runTool)
	{
		Threading::SetCurrentThreadRole(L"Sparkle.ToolMain");
		auto arguments = CommandLine::ReadProcessArguments();
		std::vector<char*> argumentPointers;
		argumentPointers.reserve(arguments.size() + 1);
		for (auto& argument : arguments)
		{
			argumentPointers.push_back(argument.data());
		}
		argumentPointers.push_back(nullptr);
		return runTool(static_cast<int>(arguments.size()), argumentPointers.data());
	}
}
