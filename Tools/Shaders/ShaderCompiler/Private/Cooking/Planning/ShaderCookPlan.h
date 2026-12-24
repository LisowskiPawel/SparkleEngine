#pragma once

#include "Compiler/ShaderCompilerToolchain.h"
#include "Contracts/ShaderContractCatalog.h"
#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Cooking/Planning/ShaderDependencies.h"

#include <vector>

class ShaderSourceSnapshot;

struct ShaderCookPlan final
{
	ShaderContractCatalog catalog;
	ShaderCompilerToolchain toolchain;
	std::vector<ShaderCompileJob> jobs;
	ShaderDependencies dependencies;
	std::size_t removedShaderCount = 0;
	bool bFullCatalog = false;
};

// The plan borrows the settings through publication.
ShaderCookPlan BuildShaderCookPlan(const ShaderCookSettings& settings);

// Identifies everything that shaped one compile: its arguments, bindings and every source file it reached.
std::uint64_t HashShaderInputs(const ShaderCompileJob& job, const ShaderCompileResult& result, ShaderSourceSnapshot& sources, std::uint64_t compilerVersion);
