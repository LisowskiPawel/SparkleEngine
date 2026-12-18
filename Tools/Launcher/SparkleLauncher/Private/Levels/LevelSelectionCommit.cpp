#include "Levels/LevelSelectionCommit.h"
#include "Levels/LevelSelectionWriter.h"

#include "SparkleLauncher/OperationModel.h"

#include <exception>
#include <utility>

namespace SparkleLauncher
{
	static bool FailLevelSelection(OperationRecord& operation, std::string error)
	{
		SetOperationFailure(operation, OperationProblemKind::Filesystem, "Level selection could not be committed: " + error, "Resolve the reported prerequisite, then retry the operation.");

		MarkOperationFinished(operation, OperationStatus::Failed, std::nullopt);
		return false;
	}

	bool CommitLevelSelection(const std::filesystem::path& contentRoot, const std::vector<std::string>& levelIds, OperationRecord& operation)
	{
		if (levelIds.empty())
		{
			return true;
		}

		try
		{
			std::string error;
			if (!WriteLevelSelection(contentRoot, levelIds, error))
			{
				return FailLevelSelection(operation, std::move(error));
			}

			return true;
		}
		catch (const std::exception& error)
		{
			return FailLevelSelection(operation, error.what());
		}
	}

}
