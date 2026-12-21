#include "Contracts/ShaderContractValidator.h"
#include "Core/Public/Diagnostics/Error.h"

#include <format>
#include <string_view>
#include <unordered_set>

[[noreturn]] static void RejectShaderContract(const ShaderContract& shader, std::string_view reason)
{
	throw Diagnostics::Error(
		std::format(
			"Shader contract invalid shader={} source={} entry={} stage={} reason={}",
			shader.shaderName.empty() ? "<empty>" : shader.shaderName,
			shader.sourcePath.empty() ? "<empty>" : shader.sourcePath,
			shader.entryPoint.empty() ? "<empty>" : shader.entryPoint,
			GetShaderStagePrefix(shader.stage),
			reason));
}

void ValidateShaderContracts(const ShaderContractCatalog& catalog)
{
	if (catalog.empty())
	{
		throw Diagnostics::Error("Shader catalog is empty.");
	}

	std::unordered_set<std::string> names;
	std::unordered_set<ShaderTypeId> typeIds;
	for (const ShaderContract& shader : catalog)
	{
		if (shader.shaderName.empty() || !names.insert(shader.shaderName).second)
		{
			RejectShaderContract(shader, "missing-or-duplicate-shader-name");
		}
		if (shader.shaderTypeId == 0 || !typeIds.insert(shader.shaderTypeId).second)
		{
			RejectShaderContract(shader, "missing-or-duplicate-shader-type-id");
		}
		if (shader.sourcePath.empty())
		{
			RejectShaderContract(shader, "empty-source-path");
		}
		if (shader.entryPoint.empty())
		{
			RejectShaderContract(shader, "empty-entry-point");
		}
		if (shader.stage == ShaderStage::Count)
		{
			RejectShaderContract(shader, "unsupported-stage");
		}
		const bool bHasParameterStruct = shader.parameterStruct.has_value();
		if (!bHasParameterStruct && !IsRayTracingShaderStage(shader.stage))
		{
			RejectShaderContract(shader, "missing-parameter-descriptor-builder");
		}
		if (!bHasParameterStruct && shader.stage == ShaderStage::RayGeneration)
		{
			RejectShaderContract(shader, "ray-generation-missing-root-parameter-struct");
		}
		if (bHasParameterStruct && IsRayTracingShaderStage(shader.stage) && shader.stage != ShaderStage::RayGeneration)
		{
			RejectShaderContract(shader, "non-ray-generation-root-parameter-struct");
		}
		if (const auto* error = shader.rayTracing.FindContractError(shader.stage))
		{
			RejectShaderContract(shader, error);
		}
	}
}
