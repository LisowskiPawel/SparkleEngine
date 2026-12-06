#pragma once

#include <exception>
#include <filesystem>
#include <string_view>

struct ImportedScene;
struct CookedSceneBuild;

CookedSceneBuild CookImportedScene(ImportedScene& importedScene, std::string_view sourceId);
[[noreturn]] void RethrowScenePreparationFailure(const std::exception_ptr& failure, const std::filesystem::path& sourcePath);
