// What the user asked one shader cook to do.

#pragma once

#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <string>
#include <vector>

struct ShaderCookSettings final
{
	std::vector<ShaderTarget> targets = {ShaderTarget::DxilSm66, ShaderTarget::SpirV16};
	std::string shaderId;
	std::vector<std::string> changedVirtualPaths;
	bool bEnableDebugInfo = false;
	bool bEnableOptimizations = true;
	bool bTreatWarningsAsErrors = true;
	bool bStripDebugInfo = true;
	std::uint32_t maximumParallelCompiles = 4;

	bool SelectsFullCatalog() const noexcept { return shaderId.empty() && changedVirtualPaths.empty(); }
};
