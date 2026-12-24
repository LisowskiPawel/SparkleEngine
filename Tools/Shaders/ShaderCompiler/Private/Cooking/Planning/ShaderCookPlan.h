#pragma once

#include "Compiler/ShaderCompilerToolchain.h"
#include "Compiler/ShaderSourcePreprocessor.h"
#include "Contracts/ShaderContractCatalog.h"
#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Cooking/Planning/ShaderDependencies.h"

#include <vector>

struct ShaderCookPlan final
{
	ShaderContractCatalog catalog;
	ShaderCompilerToolchain toolchain;
	ShaderSourceSnapshot sources;
	std::vector<ShaderCompileJob> jobs;
	ShaderDependencies dependencies;
	std::size_t removedShaderCount = 0;
	bool bFullCatalog = false;
};

// The plan borrows the settings through publication.
ShaderCookPlan BuildShaderCookPlan(const ShaderCookSettings& settings);
