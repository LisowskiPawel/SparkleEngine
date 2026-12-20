#pragma once

#include <string_view>

struct CookedSceneBuild;
struct ImportedScene;

namespace SceneCooker
{
	CookedSceneBuild Build(ImportedScene&& importedScene, std::string_view sourceId);
}
