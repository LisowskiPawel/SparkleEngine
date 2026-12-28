// The admitted shader catalog: every registered shader whose contract is valid, with the parameters it binds.

#include "Contracts/ShaderContractCatalog.h"

#include "Compiler/ShaderSourceMounts.h"
#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"
#include "Renderer/Public/Shaders/RendererShaderTypes.h"

#include <format>

static const char* FindContractError(const ShaderRegistrationDesc& shader, const ShaderRegistrationDesc* previous) noexcept
{
	const bool bHasName = !shader.ShaderName.empty() && shader.TypeId != 0;
	const bool bInvalidEntry = !bHasName || shader.EntryPoint.empty();
	if (bInvalidEntry)
	{
		return "missing shader name or entry point";
	}

	const bool bDuplicateType = previous && previous->TypeId == shader.TypeId;
	if (bDuplicateType)
	{
		return "shader type id is already registered";
	}

	const bool bIsShaderStageCount = shader.Stage == ShaderStage::Count;
	if (bIsShaderStageCount)
	{
		return "unsupported stage";
	}

	const bool bHasParameters = shader.GetParameterStructDescriptor != nullptr;
	const bool bNeedsParameters = shader.Stage == ShaderStage::RayGeneration || !IsRayTracingShaderStage(shader.Stage);
	const bool bHasParametersDiffers = bHasParameters != bNeedsParameters;
	if (bHasParametersDiffers)
	{
		const auto contractError = bNeedsParameters ? "missing root parameter struct" : "only ray generation owns the root parameters of a ray-tracing pipeline";
		return contractError;
	}

	const char* resolvedContractError = shader.RayTracing.FindContractError(shader.Stage);
	return resolvedContractError;
}

ShaderContractCatalog BuildShaderContractCatalog()
{
	ShaderContractCatalog catalog;
	const ShaderRegistrationDesc* previous = nullptr;
	for (const ShaderRegistrationDesc& registration : GetRendererShaderTypes())
	{
		{
			const char* error = FindContractError(registration, previous);
			const bool bHasError = static_cast<bool>(error);
			if (bHasError)
			{
				const std::string message = std::format("Shader '{}' from '{}' has an invalid contract: {}.", registration.ShaderName, registration.SourcePath, error);
				throw Diagnostics::Error(message);
			}
		}

		ShaderSourceMounts::ValidateVirtualPath(registration.SourcePath);

		ShaderContract& shader = catalog.emplace_back(registration);
		const bool bHasParameterDescriptor = static_cast<bool>(registration.GetParameterStructDescriptor);
		if (bHasParameterDescriptor)
		{
			shader.ParameterStruct = &registration.GetParameterStructDescriptor();
			shader.Parameters = BuildShaderParameterLayout(registration);
		}

		previous = &registration;
	}

	const bool bCatalogEmpty = catalog.empty();
	if (bCatalogEmpty)
	{
		throw Diagnostics::Error("No global shaders are registered.");
	}

	return catalog;
}
