#pragma once

#include <span>
#include <vector>

struct ImportedLight;

namespace Assets
{
	struct CookedSceneLightRecord;
}

namespace CookedSceneLightBuilder
{
	void BuildLights(std::span<const ImportedLight> lights, std::vector<Assets::CookedSceneLightRecord>& records);
}
