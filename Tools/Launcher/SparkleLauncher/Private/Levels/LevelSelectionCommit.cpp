#include "Levels/LevelSelectionCommit.h"
#include "Levels/LevelSelectionWriter.h"

#include "ProjectLevelCatalog.h"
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

	bool CommitLevelSelection(const std::filesystem::path& contentRoot, const std::vector<std::string>& levelIds, bool bSelected, OperationRecord& operation)
	{
		if (levelIds.empty())
		{
			return true;
		}

		try
		{
			std::string error;
			if (!WriteLevelSelection(contentRoot, levelIds, bSelected, error))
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

	bool ClearLevelSelection(const std::filesystem::path& contentRoot, OperationRecord& operation)
	{
		try
		{
			const ProjectLevelCatalog catalog = LoadProjectLevelCatalog(contentRoot);
			std::vector<std::string> levelIds;
			for (const ProjectLevelCatalogEntry& level : catalog.levels)
			{
				if (level.id != "Empty" && level.bSelected)
				{
					levelIds.push_back(level.id);
				}
			}
			return CommitLevelSelection(contentRoot, levelIds, false, operation);
		}
		catch (const std::exception& error)
		{
			return FailLevelSelection(operation, error.what());
		}
	}
}
