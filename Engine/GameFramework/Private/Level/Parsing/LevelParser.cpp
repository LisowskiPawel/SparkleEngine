#include "PCH.h"

#include "Level/Parsing/LevelParser.h"

#include "Level/LevelAsset.h"
#include "Level/LevelDocumentReader.h"
#include "Level/Parsing/LevelDocumentFormat.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include "Core/Public/Paths/FileSystemPaths.h"
#include "Core/Public/Paths/PathUtils.h"

#include <fstream>
#include <format>
#include <sstream>
#include <system_error>
#include <utility>

std::unique_ptr<LevelAsset> LevelParser::LoadFromFile(const std::filesystem::path& filePath)
{
	std::ifstream input(filePath);
	if (!input.is_open())
	{
		throw Diagnostics::Error(std::format("Failed to open level file '{}'.", filePath.string()));
	}

	LevelDesc description = LevelParsing::ReadLevelDescription(input, filePath);
	return std::make_unique<LevelAsset>(std::move(description), filePath);
}

static void ValidateLevelSaveDestination(const std::filesystem::path& sourcePath)
{
	const auto& projectRoot = Filesystem::GetProjectPath();
	if (!Paths::IsUnderRoot(sourcePath, projectRoot) || !Paths::IsUnderRoot(sourcePath, projectRoot / "Levels"))
	{
		throw Diagnostics::Error("Level document is outside the source project's Levels directory.");
	}

	std::error_code error;
	if (!std::filesystem::is_regular_file(sourcePath, error))
	{
		throw Diagnostics::Error(std::format("Level document '{}' is missing or is not a regular file.", sourcePath.string()));
	}
}

void LevelParser::SaveToFile(const LevelDesc& description, const std::filesystem::path& sourcePath)
{
	ValidateLevelSaveDestination(sourcePath);

	std::ostringstream output;
	LevelParsing::WriteLevelDescription(output, description);
	if (!output.good())
	{
		throw Diagnostics::Error(std::format("Failed to serialize level '{}'.", description.name));
	}

	const std::string serializedLevel = std::move(output).str();
	std::string errorMessage;
	if (!Files::TryWriteAllTextAtomic(sourcePath, serializedLevel, errorMessage))
	{
		throw Diagnostics::Error(errorMessage);
	}
}
