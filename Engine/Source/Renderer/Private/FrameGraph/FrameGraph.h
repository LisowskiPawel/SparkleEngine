// One frame of rendering as a graph: passes declare what they create, read and write, then the graph executes them once.

#pragma once

#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/ComputeDispatchDesc.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/FrameGraphRenderTargetBindings.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "FrameGraph/Resources/FrameGraphResource.h"
#include "FrameGraph/ShaderParameters/ShaderParameterBinding.h"
#include "RHI/Public/Pipeline/RhiPipelineDesc.h"
#include "RHI/Public/Shaders/GlobalShader.h"

#include <functional>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

class DynamicRhi;
class PipelineStateCache;
class RhiCommandListExecutor;
class TaskLanes;
class TransientResourcePool;
struct RayTracingPipelineInitializer;
struct StructuredBufferView;

// Built on the render thread for one frame, filled by the pass functions, executed once and destroyed. Nothing in it
// survives the frame: textures and buffers come from the pool, and what the next frame needs is extracted to whoever keeps it.
class FrameGraph final
{
public:
	using ExecuteCallback = std::function<void(PassCommandContext&)>;

	FrameGraph(DynamicRhi& dynamicRhi, PipelineStateCache& pipelineStateCache, TransientResourcePool& transientResourcePool);
	~FrameGraph();

	FrameGraph(const FrameGraph&) = delete;
	FrameGraph& operator=(const FrameGraph&) = delete;
	FrameGraph(FrameGraph&&) = delete;
	FrameGraph& operator=(FrameGraph&&) = delete;

	FrameGraphTextureHandle CreateTexture(const FrameGraphTextureDesc& desc);
	FrameGraphBufferHandle CreateBuffer(const FrameGraphBufferDesc& desc);

	// Passes importing the same external resource share one handle and must agree on its view and initial state.
	// A texture a previous frame extracted keeps its contents and its tracked state.
	FrameGraphTextureHandle RegisterExternalTexture(const PooledResourceRef& texture, std::string_view name);
	FrameGraphTextureHandle RegisterExternalTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, RhiResourceState state);
	FrameGraphTextureHandle RegisterBackBuffer(const FrameGraphTextureDesc& desc);

	FrameGraphBufferHandle RegisterExternalBuffer(const StructuredBufferView& buffer, std::string_view name);
	FrameGraphBufferHandle RegisterExternalBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, RhiResourceState state);
	FrameGraphAccelerationStructureHandle RegisterExternalAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource);

	// Keeps the texture's producing passes alive and hands the texture to `target` once the frame has executed.
	void QueueTextureExtraction(FrameGraphTextureHandle texture, PooledResourceRef* target);

	// A compute pass may ask for the compute queue. Everything else runs on graphics, the only queue that may write the back buffer.
	void AddPass(std::string_view name, FrameGraphPassKind kind, std::vector<PassResourceDeclaration> declarations, ExecuteCallback execute, RhiQueueType queue = RhiQueueType::Graphics);

	void ClearColorAttachments(std::string_view name, std::span<const FrameGraphTextureHandle> targets);

	// `execute` begins the raster pass on `attachments`, draws with pipelines made from ResolveRasterPipelineState, and ends it.
	void AddRasterPass(std::string_view name, const FrameGraphRenderTargetBindings& attachments, std::span<const ShaderParameterView> parameters, ExecuteCallback execute);

	// Checks a raster pipeline state against the attachments it draws into and completes it with their formats.
	RhiGraphicsPipelineDesc ResolveRasterPipelineState(const FrameGraphRenderTargetBindings& attachments, RhiGraphicsPipelineDesc pipeline) const;

	PipelineStateCache& GetPipelineStateCache() const noexcept { return m_pipelineStateCache; }

	// The graph keeps the parameters until it has executed; passes fill them before they are added.
	template <typename TShader> typename TShader::Parameters* AllocParameters()
	{
		auto parameters = std::make_shared<typename TShader::Parameters>();
		m_parameterAllocations.push_back(parameters);

		auto allocParameters = parameters.get();
		return allocParameters;
	}

	template <typename TShader> void Dispatch(const typename TShader::Parameters* parameters, const ComputeDispatchDesc& groupCount, RhiQueueType queue = RhiQueueType::Graphics)
	{
		const auto& registration = GlobalShader<TShader>::GetRegistration();
		AddComputePass(registration, parameters, groupCount, queue);
	}

	template <typename TShader> void TraceRays(const RayTracingPipelineInitializer& pipeline, const typename TShader::Parameters* parameters, RenderViewportExtent extent)
	{
		const auto& registration = GlobalShader<TShader>::GetRegistration();
		AddRayTracingPass(registration, pipeline, parameters, extent);
	}

	// Compiles the declared passes, records them and submits them to the GPU queues.
	void Execute(RhiCommandListExecutor& commandListExecutor, const TaskLanes& tasks);

private:
	void AddComputePass(const ShaderRegistrationDesc& shader, const void* parameters, const ComputeDispatchDesc& groupCount, RhiQueueType queue);
	void AddRayTracingPass(const ShaderRegistrationDesc& rayGeneration, const RayTracingPipelineInitializer& pipeline, const void* parameters, RenderViewportExtent extent);

	FrameGraphResourceHandle RegisterResource(FrameGraphResource resource);
	FrameGraphResourceHandle RegisterExternalResource(FrameGraphResource resource, RhiResourceHandle nativeResource, RhiResourceState state);

	std::vector<FrameGraphResourceViewRequirements> CollectViewRequirements() const;
	void AllocateTransientResources(std::span<const FrameGraphResourceViewRequirements> views);
	void AcquirePooledResource(FrameGraphResource& resource, FrameGraphResourceViewRequirements views);
	void EnsureExternalViews(FrameGraphResource& resource, FrameGraphResourceViewRequirements required);

	DynamicRhi& m_dynamicRhi;
	PipelineStateCache& m_pipelineStateCache;
	TransientResourcePool& m_transientResourcePool;
	std::vector<FrameGraphResource> m_resources;
	FrameGraphPlan m_plan;
	std::vector<std::shared_ptr<void>> m_parameterAllocations;
};
