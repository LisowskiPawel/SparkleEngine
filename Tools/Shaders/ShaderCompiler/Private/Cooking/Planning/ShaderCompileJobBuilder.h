#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Contracts/ShaderContractCatalog.h"

#include <vector>

struct ShaderCookSettings;
struct ShaderDependencyRecord;
struct ShaderCookPipelinePlan;

class ShaderCompileJobBuilder final
{
public:
	explicit ShaderCompileJobBuilder(const ShaderContractCatalog& catalog);

	ShaderDependencyRecord AppendJobs(const ShaderCookSettings& settings, const ShaderContract& shader, std::uint64_t compilerVersion, ShaderCookPipelinePlan& plan) const;

private:
	std::vector<ShaderDescriptorBindingRemap> BuildDescriptorBindingRemaps(const ShaderContract& shader) const;
	static ShaderCompileInputHash BuildInputHash(const PreparedShaderSource& source, std::uint64_t requestHash, std::uint64_t compilerVersion);

	// The validated catalog outlives this operation-local binding assignment.
	std::vector<const PassParameterDesc*> m_descriptorBindings;
};
