// Stages every cooked file of one built scene into a staged file set.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <filesystem>

struct CookedSceneBuild;

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::StagedFileSet& files);
