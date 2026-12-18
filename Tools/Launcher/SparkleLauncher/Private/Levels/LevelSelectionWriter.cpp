#include "Levels/LevelSelectionWriter.h"

#include "ProjectLevelCatalog.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Strings/StringUtils.h"

#include <algorithm>
#include <optional>
#include <string_view>

namespace SparkleLauncher
{
	static bool SelectLevel(std::string& text, std::string_view levelId)
	{
		bool bLevelSection = false;
		bool bMatchesId = false;
		std::optional<std::pair<std::size_t, std::size_t>> selection;
		for (std::size_t start = 0; start < text.size();)
		{
			const std::size_t end = text.find('\n', start);
			const std::size_t length = end == std::string::npos ? text.size() - start : end - start;
			const std::string_view line(text.data() + start, length);
			const auto trimmed = Strings::TrimCopy(line);
			if (trimmed.starts_with('[') && trimmed.ends_with(']'))
			{
				bLevelSection = trimmed == "[Level]";
				bMatchesId = false;
				selection.reset();
			}
			else if (bLevelSection)
			{
				std::string_view key;
				std::string_view value;
				if (Strings::TrySplitKeyValue(trimmed, '=', key, value))
				{
					if (key == "Id")
					{
						bMatchesId = Strings::UnquoteCopy(value) == levelId;
					}
					else if (key == "Selected")
					{
						selection.emplace(start, length - (line.ends_with('\r') ? 1 : 0));
					}
				}
			}

			if (bMatchesId && selection)
			{
				text.replace(selection->first, selection->second, "Selected = true");
				return true;
			}
			start += length + 1;
		}
		return false;
	}

	bool WriteLevelSelection(const std::filesystem::path& projectRoot, const std::string& levelId, std::string& error)
	{
		const auto catalogPath = projectRoot / "Levels.catalog";
		std::string text;
		if (!Files::TryReadAllText(catalogPath, text, error, MaximumProjectLevelCatalogBytes))
		{
			return false;
		}

		const auto catalog = ParseProjectLevelCatalog(projectRoot, text);
		const auto level = std::ranges::find(catalog.levels, levelId, &ProjectLevelCatalogEntry::id);
		if (level == catalog.levels.end())
		{
			error = "The selected level is missing from Levels.catalog.";
			return false;
		}
		if (const auto missing = catalog.FindMissingLevelSourceInput(*level))
		{
			error = "Missing required source input: " + missing->string();
			return false;
		}
		if (level->bSelected)
		{
			return true;
		}
		if (!SelectLevel(text, levelId))
		{
			error = "The level selection field is missing from Levels.catalog.";
			return false;
		}
		ParseProjectLevelCatalog(projectRoot, text);
		return Files::TryWriteAllTextAtomic(catalogPath, text, error);
	}
}
