#include "../PCH.h"
#include "RHI/Public/Bindings/RenderBindingLayout.h"
#include "RHI/Public/Core/RhiCapabilities.h"
#include "RHI/Public/Pipeline/RhiPipelineService.h"

#include "PipelineMaterialization.h"

#include "Core/Public/Diagnostics/Error.h"
#include "RHI/Public/Core/RhiBackendSelection.h"
#include "RHI/Public/Device/RenderHardwareInterface.h"
#include "RHI/Public/Shaders/ResolvedShader.h"

#include <format>
#include <string>

void PipelineMaterialization::ValidateShaderCapabilities(RenderHardwareInterface& renderHardwareInterface, std::string_view shaderName, const ResolvedShader& shader)
{
	if (!shader.IsValid())
	{
		throw Diagnostics::Error(std::format("Shader '{}' did not resolve through the active global shader map.", shaderName));
	}
	const RhiCapabilities& capabilities = renderHardwareInterface.GetCapabilities();
	const bool bAccelerationStructuresUnsupported = HasShaderFeature(shader.Entry->Features, ShaderFeatureFlags::UsesAccelerationStructure) && !capabilities.RayTracing.bSupportsAccelerationStructure;

	if (bAccelerationStructuresUnsupported)
	{
		const std::string message = std::format("Shader '{}' requires ray tracing, but backend '{}' does not support it.", shaderName, RhiBackendApiToString(capabilities.BackendApi));
		throw Diagnostics::Error(message);
	}
	const bool bInlineRayQueriesUnsupported = HasShaderFeature(shader.Entry->Features, ShaderFeatureFlags::UsesInlineRayQuery) && !capabilities.RayTracing.bSupportsInlineRayQuery;

	if (bInlineRayQueriesUnsupported)
	{
		const std::string message = std::format("Shader '{}' requires inline ray query, but backend '{}' does not support it.", shaderName, RhiBackendApiToString(capabilities.BackendApi));
		throw Diagnostics::Error(message);
	}
	const bool bRequiresDescriptorIndexing = HasShaderFeature(shader.Entry->Features, ShaderFeatureFlags::UsesDescriptorIndexing);
	const bool bDescriptorIndexingUnavailable = !capabilities.DescriptorIndexing.bNonUniformSampledImages || !capabilities.DescriptorIndexing.bSupportsPartiallyBoundDescriptorArrays;
	const bool bDescriptorIndexingUnsupported = bRequiresDescriptorIndexing && bDescriptorIndexingUnavailable;

	if (bDescriptorIndexingUnsupported)
	{
		const std::string message = std::format("Shader '{}' requires descriptor indexing, but backend '{}' does not support it.", shaderName, RhiBackendApiToString(capabilities.BackendApi));
		throw Diagnostics::Error(message);
	}
	if (HasShaderFeature(shader.Entry->Features, ShaderFeatureFlags::UsesFloat64) && !capabilities.bSupportsShaderFloat64)
	{
		const std::string message = std::format("Shader '{}' requires float64 arithmetic, but backend '{}' does not support it.", shaderName, RhiBackendApiToString(capabilities.BackendApi));
		throw Diagnostics::Error(message);
	}
}

std::unique_ptr<RenderBindingLayout> PipelineMaterialization::CreateBindingLayout(
    RenderHardwareInterface& renderHardwareInterface,
    const PassParameterLayout& parameterLayout,
    std::span<const ResolvedShader> shaders,
    bool bAllowInputAssemblerInputLayout,
    const wchar_t* debugName)
{
	RenderBindingLayoutCompileDesc desc;
	desc.ParameterLayout = &parameterLayout;
	desc.Shaders = shaders;
	desc.bAllowInputAssemblerInputLayout = bAllowInputAssemblerInputLayout;
	desc.DebugName = debugName;
	std::unique_ptr<RenderBindingLayout> layout = renderHardwareInterface.GetPipelineService().CreateBindingLayout(desc);
	if (!layout)
	{
		throw Diagnostics::Error("Shader binding-layout creation failed.");
	}
	return layout;
}

std::unique_ptr<RenderPipeline> PipelineMaterialization::CreateGraphicsPipeline(RenderHardwareInterface& renderHardwareInterface, const GraphicsPipelineDesc& pipelineDesc)
{
	std::unique_ptr<RenderPipeline> pipeline = renderHardwareInterface.GetPipelineService().CreateGraphicsPipeline(pipelineDesc);
	if (!pipeline)
	{
		throw Diagnostics::Error("Graphics pipeline creation failed.");
	}
	return pipeline;
}

std::unique_ptr<RenderPipeline> PipelineMaterialization::CreateComputePipeline(RenderHardwareInterface& renderHardwareInterface, const ComputePipelineDesc& pipelineDesc)
{
	std::unique_ptr<RenderPipeline> pipeline = renderHardwareInterface.GetPipelineService().CreateComputePipeline(pipelineDesc);
	if (!pipeline)
	{
		throw Diagnostics::Error("Compute pipeline creation failed.");
	}
	return pipeline;
}
