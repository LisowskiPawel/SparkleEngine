// Builds the cooked form of one imported scene.

#pragma once

#include <string_view>

struct CookedSceneBuild;
struct ImportedScene;

CookedSceneBuild BuildCookedScene(ImportedScene&& importedScene, std::string_view sourceId);
