#pragma once

#include <string_view>

struct ImportedScene;
struct CookedSceneBuild;

CookedSceneBuild CookImportedScene(ImportedScene& importedScene, std::string_view sourceId);
