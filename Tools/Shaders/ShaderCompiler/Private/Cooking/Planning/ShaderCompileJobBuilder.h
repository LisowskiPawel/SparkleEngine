#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Contracts/ShaderContractCatalog.h"

#include <vector>

struct ShaderCookSettings;
struct ShaderDependencyRecord;
class ShaderSourceSnapshot;

class ShaderCompileJobBuilder final
{
public:
	explicit ShaderCompileJobBuilder(const ShaderContractCatalog& catalog);

	ShaderDependencyRecord AppendJobs(
		const ShaderCookSettings& settings,
		const ShaderContract& shader,
		std::size_t shaderIndex,
		std::uint64_t compilerVersion,
		ShaderSourceSnapshot& sources,
		std::vector<ShaderCompileJob>& jobs) const;

private:
	ShaderCompileRequest BuildRequest(const ShaderCookSettings& settings, const ShaderContract& shader) const;
	void AppendDescriptorBindingRemaps(const ShaderContract& shader, ShaderCompileRequest& request) const;
	static ShaderCompileInputHash BuildInputHash(const PreparedShaderSource& source, std::uint64_t requestHash, std::uint64_t compilerVersion);

	// The validated catalog outlives this operation-local binding assignment.
	std::vector<const PassParameterDesc*> m_descriptorBindings;
};
