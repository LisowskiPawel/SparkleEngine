#pragma once

#include "Commands/RenderCommandContext.h"
#include "FrameGraph/FrameGraph.h"
#include "Passes/Core/ShaderPass.h"
#include "Pipeline/RenderPassRuntimeCache.h"
#include "Pipeline/RasterPassRenderState.h"

#include <cassert>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "FrameGraph/FrameGraphAccelerationStructureHandle.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphBufferHandle.h"
#include "FrameGraph/FrameGraphTextureHandle.h"
#include "FrameGraph/FrameGraphTextureHistory.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "RHI/Public/Shaders/ShaderParameterLayoutBuilder.h"

class FrameGraphBuilder final
{
public:
	FrameGraphBuilder(FrameGraph& frameGraph, const RenderPassRuntimeCache& renderPassRuntimeCache) noexcept;

	void AddPass(
		std::string_view name,
		EFrameGraphPassKind kind,
		FrameGraph::SetupCallback setup,
		FrameGraph::ExecuteCallback execute,
		EFrameGraphQueuePreference queuePreference = EFrameGraphQueuePreference::Graphics);

	void ClearColorAttachments(std::string_view name, RenderViewportExtent extent, std::span<const FrameGraphTextureHandle> targets);

	template <typename TParameters, typename TDrawCollaborator>
	void DrawRaster(std::string_view label, FrameGraphRasterPass attachments, TypedPassParameterInstance<TParameters>& parameters,
	                const RasterPassRenderState& renderState, TDrawCollaborator drawCollaborator)
	{
		auto passState = std::make_shared<RasterPassState<TDrawCollaborator>>(RasterPassState<TDrawCollaborator>{.Pass = attachments, .Draw = std::move(drawCollaborator)});
		auto* parameterInstance = &parameters;
		auto* runtimeCache = &m_renderPassRuntimeCache;

		m_frameGraph.AddPass(
		    label,
		    EFrameGraphPassKind::Raster,
		    EFrameGraphQueuePreference::Graphics,
		    [parameterInstance, passState](PassResourceBuilder& builder)
		    {
			    builder.DeclareRasterAttachments(passState->Pass);
			    builder.DeclareParameterUsages(parameterInstance->Commit());
		    },
		    [passState, parameterInstance](PassCommandContext& context)
		    {
			    RenderCommandList& commandList = context.Commands.GetRenderCommandList();
				passState->Draw.PrepareRasterPass(commandList);
				context.Resources.BeginRasterPass(commandList, passState->Pass);
				passState->Draw.Draw(context, *parameterInstance);
				commandList.EndRasterPass();
		    },
		    FrameGraphPassExecutionModel::TypedShader,
		    [frameGraph = &m_frameGraph, runtimeCache, renderState, passState]
		    {
			    frameGraph->ValidateRasterAttachments(passState->Pass, renderState);
			    passState->Draw.MaterializePipelines(*runtimeCache, renderState, passState->Pass.Compatibility);
		    });
	}

	template <typename TShader> void Dispatch(
		TypedPassParameterInstance<typename TShader::Parameters>& parameters,
		const ComputeDispatchDesc& groupCount,
		EFrameGraphQueuePreference queuePreference = EFrameGraphQueuePreference::Graphics)
	{
		const ShaderRegistrationDesc& shader = GlobalShader<TShader>::GetRegistration();
		const PassParameterSet& bindings = parameters.Commit();
		AddComputePass(shader.ShaderName, shader, bindings, groupCount, queuePreference);
	}

	template <typename TShader> void Dispatch(
		std::string_view label,
		TypedPassParameterInstance<typename TShader::Parameters>& parameters,
		const ComputeDispatchDesc& groupCount,
		EFrameGraphQueuePreference queuePreference = EFrameGraphQueuePreference::Graphics)
	{
		const ShaderRegistrationDesc& shader = GlobalShader<TShader>::GetRegistration();
		const PassParameterSet& bindings = parameters.Commit();
		AddComputePass(label, shader, bindings, groupCount, queuePreference);
	}

	template <typename TRayGenerationShader> void TraceRays(
	    std::string_view label,
	    const RayTracingPipelineComposition& composition,
	    TypedPassParameterInstance<typename TRayGenerationShader::Parameters>& parameters,
	    const RayTracingDispatchDimensions& dimensions)
	{
		const auto shaderType = GlobalShader<TRayGenerationShader>::GetRegistration().TypeId;
		const auto& runtime = m_renderPassRuntimeCache.MaterializeRayTracingRuntime(shaderType, composition);
		const PassParameterSet& bindings = parameters.Commit();
		AddRayTracingPass(label, runtime, bindings, dimensions);
	}

	template <typename TShader> TypedPassParameterInstance<typename TShader::Parameters>& AllocParameters()
	{
		static const auto metadata = []
		{
			const ShaderRegistrationDesc& shader = GlobalShader<TShader>::GetRegistration();
			const auto visibility = GetDefaultShaderVisibility(shader.Stage);
			assert(visibility != ShaderStageVisibility::None && "Graph parameters require a concrete shader stage.");
			return ShaderParameterStructBuilder<typename TShader::Parameters>::BuildMetadata(shader.ShaderName.data(), visibility);
		}();
		return m_frameGraph.AllocParameters(metadata);
	}

	template <typename TParameters> TypedPassParameterInstance<TParameters>& AllocGraphParameters(const ShaderParameterStructMetadata<TParameters>& metadata)
	{
		return m_frameGraph.AllocParameters(metadata);
	}

	bool IsTextureHistoryValid(FrameGraphTextureHistory history) const noexcept { return m_frameGraph.IsTextureHistoryValid(history); }

	FrameGraphTextureHandle ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept;
	FrameGraphTextureHandle ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle view, ResourceState state) noexcept;
	FrameGraphTextureHandle CreateTexture(const FrameGraphTextureDesc& desc) noexcept;
	FrameGraphTextureHistory CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept;
	FrameGraphBufferHandle ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, ResourceState state) noexcept;
	FrameGraphBufferHandle CreateBuffer(const FrameGraphBufferDesc& desc) noexcept;
	FrameGraphAccelerationStructureHandle ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource) noexcept;
	void ExportTexture(FrameGraphTextureHandle handle) noexcept;

private:
	// Preparation and recording share one collaborator and its compiled attachments.
	template <typename TDrawCollaborator> struct RasterPassState final
	{
		FrameGraphRasterPass Pass;
		TDrawCollaborator Draw;
	};

	void AddComputePass(
	    std::string_view label,
	    const ShaderRegistrationDesc& shader,
	    const PassParameterSet& bindings,
	    const ComputeDispatchDesc& groupCount,
	    EFrameGraphQueuePreference queuePreference);

	void AddRayTracingPass(std::string_view label, const RayTracingPipelineRuntime& runtime, const PassParameterSet& bindings, const RayTracingDispatchDimensions& dimensions);

	FrameGraph& m_frameGraph;
	const RenderPassRuntimeCache& m_renderPassRuntimeCache;
};
