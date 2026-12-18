#pragma once

#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Contracts/ShaderContractCatalog.h"

#include <cstdint>
#include <vector>

struct ShaderCookSettings;
class ShaderSourceSnapshot;

class ShaderCompileJobBuilder final
{
public:
	explicit ShaderCompileJobBuilder(const ShaderContractCatalog& catalog);

	ShaderCompileJob Build(const ShaderCookSettings& settings, const ShaderContract& shader, ShaderTarget target, std::uint64_t compilerVersion, ShaderSourceSnapshot& sources) const;

private:
	ShaderCompileRequest BuildRequest(const ShaderCookSettings& settings, const ShaderContract& shader, ShaderTarget target) const;
	void AppendDescriptorBindingRemaps(const ShaderContract& shader, ShaderCompileRequest& request) const;
	static ShaderCompileFeatureFlags BuildRequiredFeatures(ShaderFeatureFlags features) noexcept;
	static ShaderCompileInputHash BuildInputHash(std::uint64_t sourceContentHash, std::uint64_t dependencyClosureHash, std::uint64_t requestHash, std::uint64_t compilerVersion);

	// The validated catalog outlives this operation-local binding assignment.
	std::vector<const PassParameterDesc*> m_descriptorBindings;
};
