#include "FrameGraph/Pipeline/PipelineMaterialization.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Pipeline/RhiPipelineService.h"
#include "RHI/Public/Shaders/Authoring/GlobalShader.h"

#include <format>

struct ShaderCapabilityRequirement final
{
	ShaderFeatureFlags Feature;
	bool bSupported;
	const char* Name;
};

ResolvedShader PipelineMaterialization::ResolveShader(
	RenderHardwareInterface& renderHardwareInterface,
	const GlobalShaderMap& map,
	const CookedShaderLibrary& library,
	const ShaderRegistrationDesc& registration,
	ShaderTarget target)
{
	const ResolvedShader shader = ResolvedShader::Resolve(map, library, registration.TypeId, target);
	if (!shader.IsValid())
	{
		throw Diagnostics::Error(std::format("Shader '{}' did not resolve through the active global shader map.", registration.ShaderName));
	}

	const RhiCapabilities& capabilities = renderHardwareInterface.GetCapabilities();
	const bool bDescriptorIndexing = capabilities.DescriptorIndexing.bNonUniformSampledImages && capabilities.DescriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const ShaderCapabilityRequirement requirements[]{
		{ShaderFeatureFlags::UsesAccelerationStructure, capabilities.RayTracing.bSupportsAccelerationStructure, "ray tracing"},
		{ShaderFeatureFlags::UsesInlineRayQuery, capabilities.RayTracing.bSupportsInlineRayQuery, "inline ray query"},
		{ShaderFeatureFlags::UsesDescriptorIndexing, bDescriptorIndexing, "descriptor indexing"},
		{ShaderFeatureFlags::UsesFloat64, capabilities.bSupportsShaderFloat64, "float64 arithmetic"}
	};
	for (const ShaderCapabilityRequirement& requirement : requirements)
	{
		if (HasShaderFeature(shader.Entry->Features, requirement.Feature) && !requirement.bSupported)
		{
			const char* backend = RhiBackendApiToString(capabilities.BackendApi);
			throw Diagnostics::Error(std::format("Shader '{}' requires {}, but backend '{}' does not support it.", registration.ShaderName, requirement.Name, backend));
		}
	}
	return shader;
}

std::unique_ptr<RhiBindingLayout> PipelineMaterialization::CreateBindingLayout(
	RenderHardwareInterface& renderHardwareInterface,
	const PassParameterLayout& parameterLayout,
	std::span<const ResolvedShader> shaders,
	bool bAllowInputAssemblerInputLayout,
	const wchar_t* debugName)
{
	return renderHardwareInterface.GetPipelineService().CreateBindingLayout(
		RhiBindingLayoutCompileDesc{.ParameterLayout = &parameterLayout, .Shaders = shaders, .bAllowInputAssemblerInputLayout = bAllowInputAssemblerInputLayout, .DebugName = debugName});
}
