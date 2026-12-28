// What the user asked one shader cook to do.

#pragma once

#include "RHI/Public/Shaders/ShaderTarget.h"

#include <cstdint>
#include <string>
#include <vector>

struct ShaderCookSettings final
{
	std::vector<ShaderTarget> Targets = {ShaderTarget::DxilSm66, ShaderTarget::SpirV16};
	std::string ShaderId;
	std::vector<std::string> ChangedVirtualPaths;

	bool bEnableDebugInfo = false;
	bool bEnableOptimizations = true;
	bool bTreatWarningsAsErrors = true;
	bool bStripDebugInfo = true;
	std::uint32_t MaximumParallelCompiles = 4;

	bool SelectsFullCatalog() const noexcept
	{
		const bool bSelectsFullCatalog = ShaderId.empty() && ChangedVirtualPaths.empty();
		return bSelectsFullCatalog;
	}
};
