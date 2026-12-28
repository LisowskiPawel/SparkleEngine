// Installed levels and their source inputs for one Showcase cook.

#pragma once

#include "SceneRecipe/Public/ProjectScene.h"

#include <map>
#include <vector>

struct ShowcaseCookPlan final
{
	std::map<std::filesystem::path, std::filesystem::path> SkySources;
	std::vector<ProjectScene> Scenes;
};

ShowcaseCookPlan BuildShowcaseCookPlan();
