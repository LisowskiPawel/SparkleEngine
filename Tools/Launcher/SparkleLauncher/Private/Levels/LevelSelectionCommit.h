#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace SparkleLauncher
{
	struct OperationRecord;

	bool CommitLevelSelection(const std::filesystem::path& contentRoot, const std::vector<std::string>& levelIds, OperationRecord& operation);
}
