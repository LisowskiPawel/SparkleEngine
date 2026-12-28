// Installed levels and their source inputs for one Showcase cook.

#pragma once

#include "ToolSupport/Public/ProjectScene.h"

#include <map>
#include <vector>

struct ShowcaseCookPlan final
{
	std::map<std::filesystem::path, std::filesystem::path> skySources;
	std::vector<ProjectScene> scenes;
};

ShowcaseCookPlan BuildShowcaseCookPlan();
