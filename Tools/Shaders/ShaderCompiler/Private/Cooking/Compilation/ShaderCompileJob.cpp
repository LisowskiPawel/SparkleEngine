#include "Cooking/Compilation/ShaderCompileJob.h"
#include "Compiler/ShaderSourcePreprocessor.h"

#include <algorithm>
#include <tuple>

bool ShaderCompileJob::HasSameCompilerInput(const ShaderCompileJob& other) const noexcept
{
	const auto identity = [](const ShaderCompileJob& job)
	{
		const auto& request = job.Request;
		return std::tuple{
			std::tie(job.BackendVersion, job.RequestHash),
			std::tie(request.VirtualSourcePath, request.Shader.Registration.EntryPoint, request.Shader.Registration.Stage, request.Target, request.CompilerFeatures),
			std::tie(request.Settings.bEnableDebugInfo, request.Settings.bEnableOptimizations, request.Settings.bTreatWarningsAsErrors, request.Settings.bStripDebugInfo)
		};
	};
	const bool bSameSource = &Source == &other.Source || Source == other.Source;
	return bSameSource && identity(*this) == identity(other) && std::ranges::equal(Request.DescriptorBindingRemaps, other.Request.DescriptorBindingRemaps);
}
