#pragma once

#include "Compiler/ShaderSourcePreprocessor.h"
#include "Cooking/Planning/Dependencies/ShaderDependencyManifest.h"
#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Contracts/ShaderContractCatalog.h"

#include <cstddef>
#include <vector>

struct ShaderCookPipelinePlan final
{
	ShaderContractCatalog catalog;
	ShaderSourceSnapshot sources;
	std::vector<std::vector<ShaderDescriptorBindingRemap>> bindingRemaps;
	std::vector<ShaderCompileJob> jobs;
	ShaderDependencyManifest dependencyManifest;
	std::size_t removedShaderTypeCount = 0;
	bool bSelectedFullCatalog = false;
};
