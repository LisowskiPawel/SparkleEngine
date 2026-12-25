#pragma once

#include "FrameGraph/Execution/RenderCommandContext.h"
#include "FrameGraph/Builder/PassResourceBuilder.h"
#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphPassKind.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "FrameGraph/FrameGraphTextureHistory.h"
#include "FrameGraph/ComputeDispatchDesc.h"
#include "FrameGraph/Pipeline/PipelineStateCache.h"
#include "RHI/Public/Commands/RhiCommandList.h"
#include "RHI/Public/Device/RhiFrameConstants.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include "RHI/Public/Shaders/Parameters/ShaderParameterLayoutBuilder.h"
#include "FrameGraph/ShaderParameters/TypedPassParameterInstance.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class RhiCommandListExecutor;
class FrameGraphTransientAllocator;
class FrameGraphRecordingChunkRecorder;
class DynamicRhi;
class RhiResourceService;
struct RenderViewportExtent;

namespace enki
{
	class TaskScheduler;
}

// Declares, compiles, and records one frame of passes. Passes and parameters last one frame; histories and transient memory last as long as the graph.
class FrameGraph final
{
	friend class FrameGraphRecordingChunkRecorder;
	friend class FrameGraphPassResources;

public:
	using SetupCallback = std::function<void(PassResourceBuilder&)>;
	using ExecuteCallback = FrameGraphPassNode::ExecuteCallback;

	FrameGraph(DynamicRhi& rhi, const PipelineStateCache& pipelineStateCache);
	~FrameGraph();

	FrameGraph(const FrameGraph&) = delete;
	FrameGraph& operator=(const FrameGraph&) = delete;
	FrameGraph(FrameGraph&&) = delete;
	FrameGraph& operator=(FrameGraph&&) = delete;

	void BeginFrame();
	void Compile();
	void Execute(RhiCommandListExecutor& submissionService, enki::TaskScheduler* frameScheduler);

	void AddPass(
		std::string_view name,
		FrameGraphPassKind kind,
		SetupCallback setup,
		ExecuteCallback execute,
		RhiQueueType queue = RhiQueueType::Graphics,
		FrameGraphPassExecutionModel executionModel = FrameGraphPassExecutionModel::Callback,
		std::function<void()> prepare = {});

	void ClearColorAttachments(std::string_view name, RenderViewportExtent extent, std::span<const FrameGraphTextureHandle> targets);

	template <typename TParameters, typename TDrawCollaborator> void DrawRaster(
		std::string_view label,
		const FrameGraphRenderTargetBindings& attachments,
		TypedPassParameterInstance<TParameters>& parameters,
		const RhiGraphicsPipelineDesc& pipelineState,
		TDrawCollaborator drawCollaborator)
	{
		// Preparation and recording share one collaborator.
		auto draw = std::make_shared<TDrawCollaborator>(std::move(drawCollaborator));
		AddPass(
			label,
			FrameGraphPassKind::Raster,
			[&attachments, &parameters](PassResourceBuilder& builder)
			{
				builder.DeclareRasterAttachments(attachments);
				builder.DeclareParameterUsages(parameters.Commit());
			},
			[attachments, draw, &parameters](PassCommandContext& context)
			{
				RhiCommandList& commandList = context.Commands.GetRhiCommandList();
				draw->PrepareRasterPass(commandList);
				context.Resources.BeginRasterPass(commandList, attachments);
				draw->Draw(context, *parameters);
				commandList.EndRasterPass();
			},
			RhiQueueType::Graphics,
			FrameGraphPassExecutionModel::TypedShader,
			[this, attachments, pipelineState, draw] { draw->MaterializePipelines(m_pipelineStateCache, ResolveRasterPipelineState(attachments, pipelineState)); });
	}

	template <typename TShader>
	void Dispatch(TypedPassParameterInstance<typename TShader::Parameters>& parameters, const ComputeDispatchDesc& groupCount, RhiQueueType queue = RhiQueueType::Graphics)
	{
		AddComputePass(GlobalShader<TShader>::GetRegistration(), parameters.Commit(), groupCount, queue);
	}

	template <typename TRayGenerationShader>
	void TraceRays(const RayTracingPipelineInitializer& composition, TypedPassParameterInstance<typename TRayGenerationShader::Parameters>& parameters, const RayTracingDispatchDimensions& dimensions)
	{
		AddRayTracingPass(GlobalShader<TRayGenerationShader>::GetRegistration(), composition, parameters.Commit(), dimensions);
	}

	template <typename TShader> TypedPassParameterInstance<typename TShader::Parameters>& AllocParameters()
	{
		static const auto metadata = []
		{
			const ShaderRegistrationDesc& shader = GlobalShader<TShader>::GetRegistration();
			ShaderParameterMetadata result(shader.ShaderName.data());
			result.Include(TShader::Parameters::GetShaderParameterStructDescriptor(), GetDefaultShaderVisibility(shader.Stage), 0);
			return result;
		}();
		return AllocParameters<typename TShader::Parameters>(metadata);
	}

	// The creating pass supplies immutable metadata with static lifetime.
	template <typename TParameters> TypedPassParameterInstance<TParameters>& AllocParameters(const ShaderParameterMetadata& metadata)
	{
		auto allocation = std::make_unique<TypedPassParameterInstance<TParameters>>(metadata);
		auto& instance = *allocation;
		m_allocatedParameterInstances.push_back(std::move(allocation));
		return instance;
	}

	FrameGraphTextureHandle CreateTexture(const FrameGraphTextureDesc& desc);
	FrameGraphBufferHandle CreateBuffer(const FrameGraphBufferDesc& desc);
	FrameGraphTextureHandle ImportBackBuffer(const FrameGraphTextureDesc& desc, RhiResourceState initialState);
	FrameGraphTextureHandle ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, RhiResourceState state);
	FrameGraphBufferHandle ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, RhiResourceState state);
	FrameGraphBufferHandle ImportBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, RhiResourceState state);
	FrameGraphAccelerationStructureHandle ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource);
	void ExportTexture(FrameGraphTextureHandle handle);

	FrameGraphTextureHistory CreateTextureHistory(const FrameGraphTextureDesc& desc);
	void InvalidateTextureHistory(FrameGraphTextureHistory history) noexcept;
	bool IsTextureHistoryValid(FrameGraphTextureHistory history) const noexcept;

	PixelFormat GetTextureFormat(FrameGraphTextureHandle handle) const noexcept;
	RhiResourceState GetTrackedResourceState(FrameGraphResourceHandle handle) const noexcept;
	void UpdateTrackedResourceState(FrameGraphResourceHandle handle, RhiResourceState currentState) noexcept;
	RhiResourceHandle ResolveResource(FrameGraphResourceHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept;

private:
	struct DeclaredResourceUse
	{
		FrameGraphResourceViewRequirements Views;
		bool bUsed = false;
		bool bWritten = false;
		bool bDepthWrite = false;
	};

	struct TextureHistorySlot
	{
		RhiOwnedResourceHandle resource = {};
		RhiResourceState state = RhiResourceState::Undefined;
		std::uint64_t generation = 0;
	};

	struct TextureHistoryRecord
	{
		FrameGraphTextureHistory handles = {};
		FrameGraphTextureDesc desc = {};
		RhiTextureResourceDesc resourceDesc = {};
		std::array<TextureHistorySlot, RhiFrameConstants::MaxFrameSlotCount> slots = {};
		std::uint64_t generation = 1u;
		bool bUsedThisFrame = false;
		bool bWrittenThisFrame = false;

		void ReleaseSlots(RhiResourceService& resourceService) noexcept;
	};

	void AddComputePass(const ShaderRegistrationDesc& shader, const PassParameterSet& bindings, const ComputeDispatchDesc& groupCount, RhiQueueType queue);
	void AddRayTracingPass(
		const ShaderRegistrationDesc& rayGeneration,
		const RayTracingPipelineInitializer& composition,
		const PassParameterSet& bindings,
		const RayTracingDispatchDimensions& dimensions);
	RhiGraphicsPipelineDesc ResolveRasterPipelineState(const FrameGraphRenderTargetBindings& pass, RhiGraphicsPipelineDesc pipeline) const;

	void PrepareGraphResources();
	std::vector<DeclaredResourceUse> CollectDeclaredResourceUse() const;
	void BindImportedResource(const FrameGraphResourceRegistry::Entry& entry, RhiResourceHandle resource, RhiResourceState state) const;
	void ReleaseResourceViews(FrameGraphResourceHandle handle) const noexcept;

	RhiResourceHandle RequireBarrierResource(std::string_view passName, FrameGraphResourceHandle handle) const noexcept;
	void EmitTransientAliasingBarriers(RhiCommandList& commandList, std::string_view passName, const std::vector<FrameGraphAliasingBarrier>& barriers) const;
	void EmitCompiledBarriers(RhiCommandList& commandList, std::string_view passName, const std::vector<FrameGraphBarrier>& barriers) const;

	std::uint32_t GetTextureHistorySlotCount() const noexcept;
	void PrepareTextureHistories(std::span<const DeclaredResourceUse> resourceUses);
	void CommitTextureHistories() noexcept;

	DynamicRhi& m_rhi;
	const PipelineStateCache& m_pipelineStateCache;
	FrameGraphResourceRegistry m_resourceRegistry;
	FrameGraphPlan m_compiledPlan;
	std::unique_ptr<FrameGraphTransientAllocator> m_transientAllocator;
	std::vector<std::unique_ptr<PassParameterInstance>> m_allocatedParameterInstances;
	std::vector<TextureHistoryRecord> m_textureHistories;
	std::uint64_t m_historyFrameIndex = 0;
	std::uint32_t m_preparedHistoryPrevious = 0;
	std::uint32_t m_preparedHistoryCurrent = 0;
};
