// Imports a planned scene and gives its materials the values their publisher states outside the scene file.

#pragma once

#include "ShowcaseCookPlan.h"
#include "SourceImporters/Public/ImportedScene.h"

ImportedScene ImportPlannedScene(const SceneCookEntry& entry);
