#include "Assets/Public/Cooked/CookedAssetPaths.h"

#include "Cooking/GlobalShaderCooker.h"

#include "Cooking/Publication/ShaderArtifactPublication.h"
#include "Cooking/Compilation/ShaderCompileBatch.h"
#include "Cooking/Planning/ShaderCookPlanBuilder.h"
#include "ToolConsole.h"

ShaderCookResult CookGlobalShaders(const ShaderCookSettings& settings)
{
	const ShaderCookPipelinePlan plan = BuildShaderCookPlan(settings);
	if (plan.jobs.empty() && plan.removedShaderTypeCount == 0)
	{
		ToolConsole::Progress("Shaders up to date.");
		return {};
	}

	const ShaderCompileBatch compileResults = ShaderCompileBatch::Compile(settings, plan.jobs, plan.sources);
	ToolConsole::Progress("Finalizing shaders...");
	plan.sources.VerifyCurrent();
	return PublishShaderArtifacts(plan, compileResults, settings, Filesystem::GetCookedShaderRootPath());
}
