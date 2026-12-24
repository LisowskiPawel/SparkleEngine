#include "Cooking/CookShaders.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/Compilation/Dxc/DxcCompiler.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Publication/ShaderArtifactPublication.h"
#include "Cooking/ShaderCookSettings.h"
#include "CookTaskRange/Public/CookTaskRange.h"
#include "ToolSupport/Public/ToolConsole.h"

bool CookShaders(const ShaderCookSettings& settings)
{
	ShaderCookPlan plan = BuildShaderCookPlan(settings);
	if (plan.jobs.empty() && plan.removedShaderCount == 0)
	{
		ToolConsole::Progress("Shaders up to date.");
		return false;
	}

	ShaderSourceSnapshot sources;
	std::vector<ShaderCompileResult> results(plan.jobs.size());
	Cooking::RunCookRange(
		"Shaders",
		results.size(),
		[&](std::size_t index)
		{
			results[index] = CompileShader(plan.jobs[index], sources);
			results[index].InputHash = HashShaderInputs(plan.jobs[index], results[index], sources, plan.toolchain.Version);
		},
		[&](std::size_t index) -> std::filesystem::path { return plan.jobs[index].Shader.Registration.SourcePath; },
		settings.maximumParallelCompiles);
	for (std::size_t index = 0; index < results.size(); ++index)
	{
		auto& dependencies = plan.dependencies[std::string(plan.jobs[index].Shader.Registration.ShaderName)];
		dependencies.insert(results[index].Dependencies.begin(), results[index].Dependencies.end());
	}

	ToolConsole::Progress("Finalizing shaders...");
	sources.VerifyCurrent();
	PublishShaderArtifacts(plan, results, sources, settings);
	return true;
}
