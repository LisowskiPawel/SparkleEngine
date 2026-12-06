#pragma once

#include "SparkleLauncher/LevelOperations.h"

struct ProjectAssetPack;

namespace SparkleLauncher
{
	LevelOperationStep MakeAssetPackSyncStep(const LevelOperationPlan& plan, const ProjectAssetPack& pack);
}
