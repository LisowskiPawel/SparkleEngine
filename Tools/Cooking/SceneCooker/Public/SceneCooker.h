#pragma once

#include <string_view>

struct CookedSceneBuild;
struct ImportedScene;

namespace SceneCooker
{
	// Complete a fresh source build after its mesh and material outputs have been prepared.
	void BuildManifest(const ImportedScene& importedScene, std::string_view sourceId, CookedSceneBuild& outBuild);
}
