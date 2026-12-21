#include "Cooking/ShaderCookDiagnostics.h"

#include "Compiler/ShaderCompileRequest.h"
#include "Compiler/ShaderCompileProfile.h"
#include "Compiler/ShaderCompilerToolchain.h"
#include "Cooking/Compilation/ShaderCompileJob.h"

#include <format>

std::string FormatShaderCompileRequest(const ShaderCompileRequest& request)
{
	return std::format(
		"shader type '{}' source '{}' entry '{}' stage '{}' backend '{}' target '{}'",
		request.Shader.Registration.ShaderName,
		request.VirtualSourcePath,
		request.Shader.Registration.EntryPoint,
		GetShaderStagePrefix(request.Shader.Registration.Stage),
		kShaderCompilerName,
		GetShaderTargetName(request.Target));
}

std::string FormatShaderCompileJob(const ShaderCompileJob& job)
{
	const std::string requestDescription = FormatShaderCompileRequest(job.Request);
	const auto profile = BuildShaderTargetProfile(job.Request);
	return std::format("{} profile '{}' compileInputHash {:016X}", requestDescription, profile, job.InputHash);
}
