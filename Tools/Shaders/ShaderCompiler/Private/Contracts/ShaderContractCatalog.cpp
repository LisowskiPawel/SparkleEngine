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
	if (!bHasName || shader.EntryPoint.empty())
	{
		return "missing shader name or entry point";
	}
	if (previous && previous->TypeId == shader.TypeId)
	{
		return "shader type id is already registered";
	}
	if (shader.Stage == ShaderStage::Count)
	{
		return "unsupported stage";
	}
	const bool bHasParameters = shader.GetParameterStructDescriptor != nullptr;
	const bool bNeedsParameters = shader.Stage == ShaderStage::RayGeneration || !IsRayTracingShaderStage(shader.Stage);
	if (bHasParameters != bNeedsParameters)
	{
		return bNeedsParameters ? "missing root parameter struct" : "only ray generation owns the root parameters of a ray-tracing pipeline";
	}
	return shader.RayTracing.FindContractError(shader.Stage);
}

ShaderContractCatalog BuildShaderContractCatalog()
{
	ShaderContractCatalog catalog;
	const ShaderRegistrationDesc* previous = nullptr;
	for (const ShaderRegistrationDesc& registration : GetRendererShaderTypes())
	{
		if (const char* error = FindContractError(registration, previous))
		{
			throw Diagnostics::Error(std::format("Shader '{}' from '{}' has an invalid contract: {}.", registration.ShaderName, registration.SourcePath, error));
		}
		ShaderSourceMounts::ValidateVirtualPath(registration.SourcePath);
		ShaderContract& shader = catalog.emplace_back(registration);
		if (registration.GetParameterStructDescriptor)
		{
			shader.ParameterStruct = &registration.GetParameterStructDescriptor();
			shader.Parameters = BuildShaderParameterLayout(registration);
		}
		previous = &registration;
	}
	if (catalog.empty())
	{
		throw Diagnostics::Error("No global shaders are registered.");
	}
	return catalog;
}
