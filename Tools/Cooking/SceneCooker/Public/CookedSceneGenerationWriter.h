#pragma once

#include <filesystem>

namespace Files
{
	class FileSetPublisher;
}

struct CookedSceneBuild;

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::FileSetPublisher& publisher);
