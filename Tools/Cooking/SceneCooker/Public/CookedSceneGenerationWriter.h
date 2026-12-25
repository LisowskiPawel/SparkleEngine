// Stages every file of one cooked scene for an all-or-nothing commit.

#pragma once

#include "Core/Public/Files/StagedFileSet.h"

#include <filesystem>

struct CookedSceneBuild;

void StageCookedScene(const CookedSceneBuild& build, const std::filesystem::path& sceneAsset, Files::StagedFileSet& files);
