#include "PCH.h"

#include "Level/Parsing/LevelParser.h"

#include "Level/LevelAsset.h"
#include "Level/LevelDocumentReader.h"
#include "Level/Parsing/LevelObjectFields.h"
#include "Core/Public/Diagnostics/Error.h"
#include "Core/Public/Files/FileUtils.h"
#include <sstream>
#include <utility>

std::unique_ptr<LevelAsset> LevelParser::LoadFromFile(const std::filesystem::path& filePath)
{
	std::string contents;
	std::string error;
	if (!Files::TryReadAllText(filePath, contents, error, LevelParsing::MaximumLevelBytes))
	{
		throw Diagnostics::Error(error);
	}
	std::istringstream input(std::move(contents));
	return std::make_unique<LevelAsset>(LevelParsing::ReadLevelDescription(input, filePath), filePath);
}
