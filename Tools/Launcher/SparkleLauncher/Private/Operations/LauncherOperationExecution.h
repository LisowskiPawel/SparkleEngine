#pragma once

#include "SparkleLauncher/LevelOperations.h"
#include "SparkleLauncher/LevelRunOperations.h"

#include <string_view>
#include <stop_token>
#include <variant>

namespace SparkleLauncher
{
	struct LauncherOperationDefinition
	{
		std::string_view Id;
		std::string_view DisplayName;
		std::string_view Description;
	};

	inline constexpr LauncherOperationDefinition kLevelSyncOperation{
	    "levels.sync",
	    "Sync Levels",
	    "Acquire assets for a level and select it for cooking. Omit --level to sync the existing selection."};
	inline constexpr LauncherOperationDefinition kLevelRunOperation{"levels.run", "Run Level", "Open a Showcase level in Editor or Game."};

	using LauncherOperationInputs = std::variant<LevelOperationRequest, LevelRunOperationRequest>;

	OperationRecord DescribeLauncherOperation(const LauncherOperationInputs& inputs);
	OperationRecord ExecuteLauncherOperation(const LauncherOperationInputs& inputs, std::stop_token cancellation, const Process::ChildProcessOutputCallback& outputCallback);
}
