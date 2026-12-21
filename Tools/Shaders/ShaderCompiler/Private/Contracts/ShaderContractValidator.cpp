#include "Contracts/ShaderContractValidator.h"
#include "Core/Public/Diagnostics/Error.h"

#include <format>
#include <string_view>
#include <unordered_set>

[[noreturn]] static void RejectShaderContract(const ShaderRegistrationDesc& registration, std::string_view reason)
{
	throw Diagnostics::Error(
		std::format(
			"Shader contract invalid shader={} source={} entry={} stage={} reason={}",
			registration.ShaderName.empty() ? "<empty>" : registration.ShaderName,
			registration.SourcePath.empty() ? "<empty>" : registration.SourcePath,
			registration.EntryPoint.empty() ? "<empty>" : registration.EntryPoint,
			GetShaderStagePrefix(registration.Stage),
			reason));
}

void ValidateShaderContracts(const ShaderContractCatalog& catalog)
{
	if (catalog.empty())
	{
		throw Diagnostics::Error("Shader catalog is empty.");
	}

	std::unordered_set<std::string_view> names;
	std::unordered_set<ShaderTypeId> typeIds;
	for (const ShaderContract& shader : catalog)
	{
		const auto& registration = shader.Registration;
		if (registration.ShaderName.empty() || !names.insert(registration.ShaderName).second)
		{
			RejectShaderContract(registration, "missing-or-duplicate-shader-name");
		}
		if (registration.TypeId == 0 || !typeIds.insert(registration.TypeId).second)
		{
			RejectShaderContract(registration, "missing-or-duplicate-shader-type-id");
		}
		if (registration.SourcePath.empty())
		{
			RejectShaderContract(registration, "empty-source-path");
		}
		if (registration.EntryPoint.empty())
		{
			RejectShaderContract(registration, "empty-entry-point");
		}
		if (registration.Stage == ShaderStage::Count)
		{
			RejectShaderContract(registration, "unsupported-stage");
		}
		const bool bHasParameterStruct = shader.parameterStruct.has_value();
		const bool bRayTracing = IsRayTracingShaderStage(registration.Stage);
		const bool bRayGeneration = registration.Stage == ShaderStage::RayGeneration;
		if (!bHasParameterStruct && !bRayTracing)
		{
			RejectShaderContract(registration, "missing-parameter-descriptor-builder");
		}
		if (!bHasParameterStruct && bRayGeneration)
		{
			RejectShaderContract(registration, "ray-generation-missing-root-parameter-struct");
		}
		if (bHasParameterStruct && bRayTracing && !bRayGeneration)
		{
			RejectShaderContract(registration, "non-ray-generation-root-parameter-struct");
		}
		if (const auto* error = registration.RayTracing.FindContractError(registration.Stage))
		{
			RejectShaderContract(registration, error);
		}
	}
}
