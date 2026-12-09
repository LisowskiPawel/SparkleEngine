#include "PCH.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include "Cooking/GlobalShaderCooker.h"

#include "Cooking/Publication/ShaderArtifactPublication.h"
#include "Cooking/Compilation/ShaderCompileBatch.h"
#include "Cooking/Planning/ShaderCookPlanBuilder.h"

ShaderCookResult CookGlobalShaders(const ShaderCookSettings& settings)
{
	const ShaderCookPipelinePlan plan = BuildShaderCookPlan(settings);
	if (plan.jobs.empty() && plan.removedShaderTypeCount == 0)
	{
		return {};
	}

	const std::vector<ShaderCompileResult> compileResults = CompileShaderBatch(settings, plan.jobs);
	return PublishShaderArtifacts(plan, compileResults, settings, Filesystem::GetCookedShaderRootPath());
}
