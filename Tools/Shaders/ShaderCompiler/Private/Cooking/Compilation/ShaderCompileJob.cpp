#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Compiler/ShaderSourcePreprocessor.h"

#include <tuple>

bool ShaderCompileJob::HasSameCompilerInput(const ShaderCompileJob& other) const noexcept
{
	const auto identity = [](const ShaderCompileJob& job)
	{
		const auto& request = job.Request;
		return std::tuple{
			std::tie(job.BackendVersion, job.RequestHash),
			std::tie(request.VirtualSourcePath, request.EntryPoint, request.Stage, request.Target, request.CompilerFeatures),
			std::tie(request.bEnableDebugInfo, request.bEnableOptimizations, request.bTreatWarningsAsErrors, request.bStripDebugInfo, request.DescriptorBindingRemaps)
		};
	};
	const bool bSameSource = &Source == &other.Source || Source == other.Source;
	return bSameSource && identity(*this) == identity(other);
}
