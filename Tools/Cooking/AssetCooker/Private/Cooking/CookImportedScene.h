#pragma once

#include "CookedSceneBuild.h"

#include <filesystem>
#include <string_view>

CookedSceneBuild CookImportedScene(const std::filesystem::path& sourcePath, std::string_view sourceId);
