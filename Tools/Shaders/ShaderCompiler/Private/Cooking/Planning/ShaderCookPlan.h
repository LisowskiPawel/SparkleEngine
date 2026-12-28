// Decides what one cook compiles: the selected shaders, their targets and the bindings they must agree on.

#pragma once

#include "Compiler/ShaderCompileJob.h"
#include "Compiler/ShaderCompilerToolchain.h"
#include "Contracts/ShaderContractCatalog.h"

#include <filesystem>
#include <map>
#include <vector>

// Virtual sources reached by each registered shader, keyed by shader name; a later cook selects shaders by changed file.
using ShaderDependencies = std::map<std::string, std::set<std::string>, std::less<>>;

ShaderDependencies ReadShaderDependencies(const std::filesystem::path& shaderRoot);
void WriteShaderDependencies(const std::filesystem::path& path, const ShaderDependencies& dependencies);
std::filesystem::path GetShaderDependenciesPath(const std::filesystem::path& shaderRoot);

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
