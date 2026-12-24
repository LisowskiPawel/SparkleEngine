#pragma once

#include "FrameGraph/FrameGraphPassKind.h"
#include "FrameGraph/FrameGraphQueuePreference.h"
#include "FrameGraph/FrameGraphBufferDesc.h"
#include "FrameGraph/Builder/PassResourceBuilder.h"
#include "FrameGraph/Compiler/FrameGraphPlan.h"
#include "FrameGraph/FrameGraphResourceRegistry.h"
#include "FrameGraph/FrameGraphTextureDesc.h"
#include "FrameGraph/FrameGraphRasterPass.h"
#include "FrameGraph/FrameGraphBufferHandle.h"
#include "FrameGraph/FrameGraphAccelerationStructureHandle.h"
#include "FrameGraph/Execution/PassCommandContext.h"
#include "FrameGraph/FrameGraphResourceHandle.h"
#include "FrameGraph/FrameGraphTextureHandle.h"
#include "FrameGraph/FrameGraphTextureHistory.h"
#include "ShaderParameters/TypedPassParameterInstance.h"

#include "RHI/Public/Frame/RhiFrameConstants.h"
#include "RHI/Public/Resources/RhiResourceDesc.h"
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class RenderCommandList;
class RhiCommandSubmissionService;
class FrameGraphTransientAllocator;
class FrameGraphRecordingChunkRecorder;
class FrameGraphBuilder;

namespace enki
{
	class TaskScheduler;
}

class Window;
class RenderHardwareInterface;
class RhiResourceService;
class RasterPassRenderState;

class FrameGraph
{
	friend class FrameGraphRecordingChunkRecorder;
	friend class FrameGraphResourceCommands;
	friend class FrameGraphBuilder;

public:
	using SetupCallback = std::function<void(PassResourceBuilder&)>;
	using ExecuteCallback = FrameGraphPassNode::ExecuteCallback;

	FrameGraph(RenderHardwareInterface& renderHardwareInterface, Window& window);
	~FrameGraph();

	FrameGraph(const FrameGraph&) = delete;
	FrameGraph& operator=(const FrameGraph&) = delete;
	FrameGraph(FrameGraph&&) = delete;
	FrameGraph& operator=(FrameGraph&&) = delete;

	void AddPass(
	    std::string_view name,
	    EFrameGraphPassKind kind,
	    EFrameGraphQueuePreference queuePreference,
	    SetupCallback setup,
	    ExecuteCallback execute,
	    FrameGraphPassExecutionModel executionModel = FrameGraphPassExecutionModel::Callback,
	    std::function<void()> prepare = {});

	void BeginFrame();
	void PreparePasses();
	bool IsTextureHistoryValid(FrameGraphTextureHistory history) const noexcept;

	const FrameGraphPlan& Compile();

	void Execute(const FrameGraphPlan& plan, RhiCommandSubmissionService& submissionService, enki::TaskScheduler* frameScheduler) const;

	// The creating pass supplies immutable metadata with static lifetime.
	template <typename TParameters> TypedPassParameterInstance<TParameters>& AllocParameters(const ShaderParameterStructMetadata<TParameters>& metadata)
	{
		auto allocation = std::make_unique<TypedPassParameterInstance<TParameters>>(metadata);
		auto& instance = *allocation;
		m_allocatedParameterInstances.push_back(std::move(allocation));
		return instance;
	}

	FrameGraphTextureHandle ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept;
	FrameGraphTextureHandle CreateTexture(const FrameGraphTextureDesc& desc) noexcept;
	FrameGraphBufferHandle CreateBuffer(const FrameGraphBufferDesc& desc) noexcept;
	FrameGraphTextureHistory CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept;
	void InvalidateTextureHistory(FrameGraphTextureHistory history) noexcept;
	FrameGraphTextureHandle ImportTexture(const FrameGraphTextureDesc& desc, RhiOwnedResourceHandle resource, RhiResourceViewHandle shaderResourceView, ResourceState state) noexcept;
	FrameGraphBufferHandle ImportBuffer(const FrameGraphBufferDesc& desc, RhiOwnedResourceHandle resource, ResourceState state) noexcept;
	FrameGraphBufferHandle ImportBuffer(const FrameGraphBufferDesc& desc, RhiResourceHandle resource, ResourceState state) noexcept;
	FrameGraphAccelerationStructureHandle ImportAccelerationStructure(std::string_view name, RhiOwnedResourceHandle resource) noexcept;
	void ExportTexture(FrameGraphTextureHandle handle) noexcept;
	PixelFormat GetTextureFormat(FrameGraphTextureHandle handle) const noexcept;
	ResourceState GetTrackedResourceState(FrameGraphResourceHandle handle) const noexcept;
	void UpdateTrackedResourceState(FrameGraphResourceHandle handle, ResourceState currentState) const noexcept;
	RhiResourceHandle ResolveResource(FrameGraphTextureHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphTextureHandle handle) const noexcept;

	void ValidateRasterAttachments(FrameGraphRasterPass& pass, const RasterPassRenderState& renderState) const;

private:
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphResourceHandle handle) const noexcept;
	RhiResourceHandle ResolveResource(FrameGraphResourceHandle handle) const noexcept;

	void CompileFramePlan();

	void PrepareTransientAllocations(std::span<const FrameGraphTransientResourcePlan> plan) noexcept;
	void PrepareGraphResources(FrameGraphPlan& plan);
	void EnsureTransientResourcesMaterialized(const FrameGraphPlan& plan) const noexcept;
	void SyncImportedResourceViews(const FrameGraphResourceRegistry::Entry& entry, FrameGraphResourceViewRequirements requirements) const noexcept;
	void ReleaseExternalResourceViews() noexcept;
	void ReleaseExternalResourceViews(FrameGraphResourceHandle handle) noexcept;
	void EmitTransientAliasingBarriers(RenderCommandList& commandList, std::string_view passName, const std::vector<FrameGraphAliasingBarrier>& barriers) const noexcept;
	void EmitCompiledBarriers(RenderCommandList& commandList, std::string_view passName, const std::vector<FrameGraphBarrier>& barriers) const noexcept;
	void RecordFrameBeginBarriers(const FrameGraphPlan& plan, RenderCommandList& commandList) const;
	void RecordFrameEndBarriers(const FrameGraphPlan& plan, RenderCommandList& commandList) const;

	struct DeclaredResourceUse
	{
		FrameGraphResourceViewRequirements Views;
		bool bUsed = false;
		bool bWritten = false;
		bool bDepthWrite = false;
	};

	static std::vector<DeclaredResourceUse> CollectDeclaredResourceUse(const FrameGraphPlan& plan, std::size_t resourceCount);
	std::uint32_t GetTextureHistorySlotCount() const noexcept;
	void PrepareTextureHistories(std::span<const DeclaredResourceUse> resourceUses);
	void CommitTextureHistories() const noexcept;
	void ReleaseTextureHistories() noexcept;

	FrameGraphTextureHandle ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept;
	void BindImportedResource(const FrameGraphResourceRegistry::Entry& entry, RhiResourceHandle resource, ResourceState state) const noexcept;

	struct TextureHistorySlot
	{
		RhiOwnedResourceHandle resource = {};
		ResourceState state = ResourceState::Undefined;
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

		void Invalidate() noexcept;
		void ReleaseSlots(RhiResourceService& resourceService) noexcept;
	};

	mutable std::uint64_t m_historyFrameIndex = 0;
	std::uint32_t m_preparedHistoryPrevious = 0;
	std::uint32_t m_preparedHistoryCurrent = 0;

	RenderHardwareInterface& m_renderHardwareInterface;
	Window& m_window;
	FrameGraphResourceRegistry m_resourceRegistry;
	FrameGraphPlan m_compiledPlan;
	mutable std::vector<RhiSubmissionToken> m_submissionBatchTokens;
	mutable std::vector<TextureHistoryRecord> m_textureHistories;
	mutable std::unique_ptr<FrameGraphTransientAllocator> m_transientAllocator;
	std::vector<std::unique_ptr<PassParameterInstance>> m_allocatedParameterInstances;
};
