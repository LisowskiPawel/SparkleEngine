// One shader cook from selection to accepted output: decides what runs and in which order.

#include "Cooking/CookShaders.h"

#include "Compiler/ShaderSourceSnapshot.h"
#include "Cooking/Artifacts/ReplaceShaderArtifacts.h"
#include "Cooking/Planning/ShaderCookPlan.h"
#include "Cooking/ShaderCookSettings.h"
#include "CookExecution/Public/CookTaskRange.h"
#include "CookExecution/Public/CookConsole.h"

static std::vector<ShaderCompileResult> CompileShaderJobs(ShaderCookPlan& plan, ShaderSourceSnapshot& sources, std::uint32_t maximumParallelCompiles)
{
	std::vector<ShaderCompileResult> results(plan.Jobs.size());
	const auto resultCount = results.size();
	RunCookRange(
		"Shaders",
		resultCount,
		[&](std::size_t index)
		{
			results[index] = CompileShader(plan.Jobs[index], sources);
			results[index].InputHash = HashShaderInputs(plan.Jobs[index], results[index], sources, plan.Toolchain.Version);
		},
		[&](std::size_t index) -> std::filesystem::path { return plan.Jobs[index].Shader.Registration.SourcePath; },
		maximumParallelCompiles);

	for (std::size_t index = 0; index < results.size(); ++index)
	{
		std::set<std::string>& dependencies = plan.Dependencies[std::string(plan.Jobs[index].Shader.Registration.ShaderName)];
		dependencies.insert(results[index].Dependencies.begin(), results[index].Dependencies.end());
	}

	return results;
}

bool CookShaders(const ShaderCookSettings& settings)
{
	ShaderCookPlan plan = BuildShaderCookPlan(settings);
	const bool bNothingToCook = plan.Jobs.empty() && plan.RemovedShaderCount == 0;
	if (bNothingToCook)
	{
		CookConsole::Progress("Shaders up to date.");
		return false;
	}

	ShaderSourceSnapshot sources;
	const auto results = CompileShaderJobs(plan, sources, settings.MaximumParallelCompiles);

	CookConsole::Progress("Finalizing shaders...");
	sources.VerifyCurrent();
	ReplaceShaderArtifacts(plan, results, sources, settings);
	return true;
}
