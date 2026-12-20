#include "Cooking/Compilation/ShaderCompileJob.h"

#include <tuple>

bool ShaderCompileJob::HasSameCompilerInput(const ShaderCompileJob& other) const noexcept
{
	const auto identity = [](const ShaderCompileJob& job)
	{
		const auto& request = job.Request;
		return std::tuple{
			std::tie(job.SourceContentHash, job.DependencyClosureHash, job.RequestHash, job.VirtualDependencies),
			job.BackendVersion,
			std::tie(request.VirtualSourcePath, request.SourceCode, request.EntryPoint, request.Stage, request.Target, request.CompilerFeatures),
			std::tie(request.bEnableDebugInfo, request.bEnableOptimizations, request.bTreatWarningsAsErrors, request.bStripDebugInfo, request.DescriptorBindingRemaps)
		};
	};
	return identity(*this) == identity(other);
}
