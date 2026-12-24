#include "Cooking/CookShaders.h"

#include "Cooking/Compilation/Dxc/DxcCompiler.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/Publication/ShaderArtifactPublication.h"
#include "Cooking/ShaderCookSettings.h"
#include "CookTaskRange.h"
#include "ToolConsole.h"

bool CookShaders(const ShaderCookSettings& settings)
{
	const ShaderCookPlan plan = BuildShaderCookPlan(settings);
	if (plan.jobs.empty() && plan.removedShaderCount == 0)
	{
		ToolConsole::Progress("Shaders up to date.");
		return false;
	}

	std::vector<ShaderCompileResult> results(plan.jobs.size());
	Cooking::RunCookRange(
		"Shader variants compiled",
		results.size(),
		[&](std::size_t index) { results[index] = CompileShader(plan.jobs[index]); },
		[&](std::size_t index) -> std::filesystem::path { return plan.jobs[index].Shader.Registration.SourcePath; },
		settings.maximumParallelCompiles);
	ToolConsole::Progress("Finalizing shaders...");
	plan.sources.VerifyCurrent();
	PublishShaderArtifacts(plan, results, settings);
	return true;
}
