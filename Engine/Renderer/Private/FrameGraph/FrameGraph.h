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
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

class RayTracingShaderTable;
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

private:
	struct AllocatedParameterInstanceBase
	{
		virtual ~AllocatedParameterInstanceBase() noexcept;
		AllocatedParameterInstanceBase(const AllocatedParameterInstanceBase&) = delete;
		AllocatedParameterInstanceBase& operator=(const AllocatedParameterInstanceBase&) = delete;
		AllocatedParameterInstanceBase(AllocatedParameterInstanceBase&&) = delete;
		AllocatedParameterInstanceBase& operator=(AllocatedParameterInstanceBase&&) = delete;

	protected:
		AllocatedParameterInstanceBase() noexcept = default;
	};

	template <typename TParameters> struct AllocatedParameterInstance final : AllocatedParameterInstanceBase
	{
		explicit AllocatedParameterInstance(const char* debugName, ShaderStageVisibility visibility) :
			Metadata(ShaderParameterStructBuilder<TParameters>::BuildMetadata(debugName, visibility)),
			Instance(Metadata)
		{
		}

		ShaderParameterStructMetadata<TParameters> Metadata;
		TypedPassParameterInstance<TParameters> Instance;
	};

public:
	using SetupCallback = std::function<void(PassResourceBuilder&)>;
	using ExecuteCallback = std::function<void(PassCommandContext&)>;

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
		FrameGraphPassExecutionModel executionModel = FrameGraphPassExecutionModel::Callback);

	void Setup();
	void BeginFrame();
	void PreparePasses();
	bool IsTextureHistoryValid(FrameGraphTextureHistory history) const noexcept;

	const FrameGraphPlan& Compile();

	void Execute(const FrameGraphPlan& plan, RhiCommandSubmissionService& submissionService, enki::TaskScheduler* frameScheduler) const;

	template <typename TParameters> TypedPassParameterInstance<TParameters>& AllocParameters(const char* debugName, ShaderStageVisibility visibility = ShaderStageVisibility::None)
	{
		auto allocation = std::make_unique<AllocatedParameterInstance<TParameters>>(debugName, visibility);
		TypedPassParameterInstance<TParameters>& instance = allocation->Instance;
		m_allocatedParameterInstances.push_back(std::unique_ptr<AllocatedParameterInstanceBase>(std::move(allocation)));
		return instance;
	}

	FrameGraphTextureHandle ImportBackBuffer(const FrameGraphTextureDesc& desc, ResourceState initialState) noexcept;
	FrameGraphTextureHandle ReservePersistentTexture(const FrameGraphTextureDesc& desc, ResourceState initialState = ResourceState::Common) noexcept;
	FrameGraphTextureHandle CreateTexture(const FrameGraphTextureDesc& desc) noexcept;
	FrameGraphTextureHistory CreateTextureHistory(const FrameGraphTextureDesc& desc) noexcept;
	void InvalidateTextureHistory(FrameGraphTextureHistory history) noexcept;
	FrameGraphBufferHandle ReservePersistentBuffer(const FrameGraphBufferDesc& desc, ResourceState initialState = ResourceState::Common) noexcept;
	FrameGraphBufferHandle CreateBuffer(const FrameGraphBufferDesc& desc) noexcept;
	FrameGraphAccelerationStructureHandle ReservePersistentAccelerationStructure(std::string_view name, ResourceState initialState = ResourceState::RayTracingAccelerationStructure) noexcept;
	void BindPersistentAccelerationStructure(
		FrameGraphAccelerationStructureHandle handle,
		RhiOwnedResourceHandle resource,
		ResourceState currentState = ResourceState::RayTracingAccelerationStructure) noexcept;
	void BindPersistentTexture(FrameGraphTextureHandle handle, RhiOwnedResourceHandle resource, ResourceState currentState = ResourceState::Common) noexcept;
	void BindPersistentTexture(
		FrameGraphTextureHandle handle,
		RhiOwnedResourceHandle resource,
		RhiResourceViewHandle shaderResourceView,
		const FrameGraphTextureDesc& desc,
		ResourceState currentState = ResourceState::Common) noexcept;
	void BindPersistentBuffer(FrameGraphBufferHandle handle, RhiResourceHandle resource, ResourceState currentState) noexcept;
	void BindPersistentBuffer(FrameGraphBufferHandle handle, RhiOwnedResourceHandle resource, std::uint64_t sizeInBytes, std::uint32_t strideInBytes, ResourceState currentState) noexcept;
	void ExportTexture(FrameGraphTextureHandle handle, std::string_view name) noexcept;
	PixelFormat GetTextureFormat(FrameGraphTextureHandle handle) const noexcept;
	ResourceState GetTrackedResourceState(FrameGraphResourceHandle handle) const noexcept;
	void UpdateTrackedResourceState(FrameGraphResourceHandle handle, ResourceState currentState) const noexcept;
	RhiResourceHandle ResolveResource(FrameGraphTextureHandle handle) const noexcept;
	RhiGpuDescriptorHandle ResolveShaderResourceView(FrameGraphTextureHandle handle) const noexcept;

	FrameGraphRasterPass BuildRasterPass(const PassParameterSet& parameters, const RasterPassRenderState& renderState) const;

private:
	using PassPreparationCallback = std::function<void()>;
	using PassPreparation = std::pair<FrameGraphPassIndex, PassPreparationCallback>;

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
	void PrepareTextureHistories(std::span<const DeclaredResourceUse> resourceUses);
	void CommitTextureHistories() const noexcept;
	void ReleaseTextureHistories() noexcept;

	enum class PersistentResourceType
	{
		Buffer,
		Texture,
		AccelerationStructure
	};

	void BindPersistentResource(FrameGraphResourceHandle handle, PersistentResourceType type, RhiOwnedResourceHandle resource, ResourceState currentState) noexcept;
	void BindPersistentResource(FrameGraphResourceHandle handle, PersistentResourceType type, RhiResourceHandle resource, ResourceState currentState) noexcept;
	static void FailPersistentBinding(FrameGraphResourceHandle handle, PersistentResourceType type, std::string_view name, ResourceState state, bool bHasResource) noexcept;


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
		std::array<TextureHistorySlot, RhiFrameConstants::MaxFrameSlotCount> slots = {};
		std::uint64_t generation = 1u;
		std::uint32_t previousIndex = 0u;
		std::uint32_t currentIndex = 0u;
		bool bUsedThisFrame = false;
		bool bWrittenThisFrame = false;
		bool bAllowRenderTarget = false;
		bool bAllowDepthStencil = false;
		bool bAllowUnorderedAccess = false;

		void Invalidate() noexcept;
		void ReleaseSlots(RhiResourceService& resourceService) noexcept;
	};

	void PrepareTextureHistory(
		TextureHistoryRecord& history,
		const DeclaredResourceUse& previous,
		const DeclaredResourceUse& current,
		std::uint32_t historyResourceCount,
		RhiResourceService& resourceService);
	void AllocateTextureHistoryResources(TextureHistoryRecord& history, std::uint32_t historyResourceCount, RhiResourceService& resourceService);
	void BindTextureHistory(TextureHistoryRecord& history, std::uint32_t historyResourceCount);

	mutable std::uint64_t m_historyFrameIndex = 0;

	struct RegisteredPass
	{
		std::string name;
		EFrameGraphPassKind kind = EFrameGraphPassKind::None;
		EFrameGraphQueuePreference queuePreference = EFrameGraphQueuePreference::Graphics;
		FrameGraphPassExecutionModel executionModel = FrameGraphPassExecutionModel::Callback;
		SetupCallback setupCallback;
		ExecuteCallback executeCallback;
	};

	std::unordered_map<std::string, std::shared_ptr<RayTracingShaderTable>> m_rayTracingShaderTables;
	std::vector<RegisteredPass> m_passes;
	std::vector<PassPreparation> m_passPreparations;
	RenderHardwareInterface& m_renderHardwareInterface;
	Window& m_window;
	FrameGraphResourceRegistry m_resourceRegistry;
	FrameGraphPlan m_compiledPlan;
	mutable std::vector<RhiSubmissionToken> m_submissionBatchTokens;
	std::vector<FrameGraphProductRoot> m_productRoots;
	mutable std::vector<TextureHistoryRecord> m_textureHistories;
	mutable std::unique_ptr<FrameGraphTransientAllocator> m_transientAllocator;
	std::vector<std::unique_ptr<AllocatedParameterInstanceBase>> m_allocatedParameterInstances;
};
