// Cooks the selected shaders: plans the jobs, compiles them in parallel and replaces the cooked artifacts.

#include "Cooking/CookShaders.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Compiler/Dxc/DxcCompiler.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Artifacts/ReplaceShaderArtifacts.h"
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
	RunCookRange(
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
		std::set<std::string>& dependencies = plan.dependencies[std::string(plan.jobs[index].Shader.Registration.ShaderName)];
		dependencies.insert(results[index].Dependencies.begin(), results[index].Dependencies.end());
	}

	ToolConsole::Progress("Finalizing shaders...");
	sources.VerifyCurrent();
	ReplaceShaderArtifacts(plan, results, sources, settings);
	return true;
}
