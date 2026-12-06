#include "PCH.h"
#include "Core/Public/Paths/CookedAssetPaths.h"

#include "Cooking/GlobalShaderCooker.h"

#include "Cooking/Publication/ShaderArtifactPublication.h"
#include "Cooking/Compilation/ShaderCompileBatch.h"
#include "Cooking/Planning/ShaderCookPlanBuilder.h"

ShaderCookResult CookGlobalShaders(const ShaderCookSettings& settings, const ToolWorkProgressCallback& progress)
{
	if (progress)
	{
		progress({.Action = "Planning shader cook"});
	}
	const ShaderCookPipelinePlan plan = BuildShaderCookPlan(settings);
	if (plan.jobs.empty() && plan.removedShaderTypeCount == 0)
	{
		if (progress)
		{
			progress({.Action = "Shader cook is up to date", .Completed = 1, .Total = 1});
		}
		return {};
	}
	const std::size_t totalWork = plan.jobs.empty() ? 1u : 2u;
	if (progress && !plan.jobs.empty())
	{
		progress({.Action = "Compiling shaders", .Total = totalWork});
	}
	const std::vector<ShaderCompileResult> compileResults = CompileShaderBatch(settings, plan.jobs);
	if (progress)
	{
		progress({.Action = "Publishing cooked shaders", .Completed = totalWork - 1, .Total = totalWork});
	}
	ShaderCookResult result = PublishShaderArtifacts(plan, compileResults, settings, Filesystem::GetCookedShaderRootPath());
	if (progress)
	{
		progress({.Action = "Cooked shaders published", .Completed = totalWork, .Total = totalWork});
	}
	return result;
}
