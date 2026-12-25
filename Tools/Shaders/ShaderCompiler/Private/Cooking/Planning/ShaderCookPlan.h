// Decides what one cook compiles: the selected shaders, their targets and the bindings they must agree on.

#pragma once

#include "Compiler/ShaderCompilerToolchain.h"
#include "Contracts/ShaderContractCatalog.h"
#include "Compiler/ShaderCompileJob.h"
#include "Cooking/Planning/ShaderDependencies.h"

#include <vector>

struct ShaderCookPlan final
{
	ShaderContractCatalog catalog;
	ShaderCompilerToolchain toolchain;
	std::vector<ShaderCompileJob> jobs;
	ShaderDependencies dependencies;
	std::size_t removedShaderCount = 0;
	bool bFullCatalog = false;
};

// The plan's jobs borrow the settings until the cook has replaced its artifacts.
ShaderCookPlan BuildShaderCookPlan(const ShaderCookSettings& settings);
