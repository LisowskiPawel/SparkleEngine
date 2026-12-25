#pragma once

#include "RHI/Public/Commands/RhiCommandList.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"
#include "Vulkan/VulkanIncludes.h"
#include "RHI/Public/Bindings/RhiBindingLayout.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#endif

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class VulkanGpuMemoryAllocator;
class VulkanDescriptorTableRegistry;
class VulkanDescriptorService;
class VulkanRecordingDescriptorPool;
class VulkanRecordingUploadAllocator;
class VulkanBindingLayout;
class VulkanDevice;
struct VulkanResourceStateMapping;

class VulkanCommandList final : public RhiCommandList
{
public:
	VulkanCommandList(
		const VulkanDevice& device,
		const VulkanGpuMemoryAllocator& memoryAllocator,
		const VulkanDescriptorService& descriptorService,
		VulkanDescriptorTableRegistry& descriptorAllocator,
		VulkanRecordingDescriptorPool& descriptorPool,
		VulkanRecordingUploadAllocator& uploadPage,
		VkCommandBuffer commandBuffer,
		RhiQueueType queueType);
	~VulkanCommandList() noexcept override;

	RhiBackendApi GetBackendApi() const noexcept override;

	VkCommandBuffer GetVulkanCommandBuffer() const noexcept { return m_commandBuffer; }

	NativeGraphicsCommandListHandle GetNativeHandle() const noexcept override;
	bool SupportsDiagnosticScopes() const noexcept override;
	void BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept override;
	void EndDiagnosticScope() noexcept override;
	void InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept override;
	void SetPipeline(const RhiPipeline& pipeline) noexcept override;
	void SetBindingLayout(RhiBindPoint bindPoint, const RhiBindingLayout& bindingLayout) noexcept override;
	void SetRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept override;
	void ResetBoundState() noexcept override;
	bool BindConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) noexcept override;
	void BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept override;
	void BindVertexBuffer(const RhiVertexBufferView& view) noexcept override;
	void BindIndexBuffer(const RhiIndexBufferView& view) noexcept override;
	void BeginRasterPass(std::span<const RhiRasterColorAttachment> colors, const RhiRasterDepthStencilAttachment& depthStencil = {}) noexcept override;
	void EndRasterPass() noexcept override;
	void SetViewport(const RhiViewport& viewport) noexcept override;
	void SetScissorRect(const RhiRect& rect) noexcept override;
	void DrawIndexedInstanced(
		std::uint32_t indexCountPerInstance,
		std::uint32_t instanceCount,
		std::uint32_t startIndexLocation,
		std::int32_t baseVertexLocation,
		std::uint32_t startInstanceLocation) noexcept override;
	void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept override;
	void TraceRays(const RhiTraceRaysDesc& desc) noexcept override;
	void BuildBlas(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept override;
	void BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode = RhiTlasBuildMode::Build) noexcept
	override;
	void CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept override;
	void AliasResource(RhiResourceHandle beforeResource, RhiResourceHandle afterResource) noexcept override;
	void TransitionResource(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept override;
	void UnorderedAccessBarrier(RhiResourceHandle resource) noexcept override;

private:
	struct ShaderBindingState final
	{
		const VulkanBindingLayout* Layout = nullptr;
		VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;
		std::vector<VkDescriptorSet> DescriptorSets;
		bool bPending = false;
	};

	struct BindingTarget final
	{
		const RhiBindingLayoutItem* Binding = nullptr;
		VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;
	};

	RhiRecordingResourceLifetime* RetainResource(RhiResourceHandle resource) noexcept override;

	static const RhiBindingLayoutItem* FindBindingByIndex(const VulkanBindingLayout* layout, std::uint32_t bindingIndex) noexcept;
	VkBuffer ResolveVertexInputBuffer(RhiResourceHandle resource) const noexcept;
	bool ResolveResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept;
	VulkanRecordingResource PrepareResource(RhiResourceHandle resource) noexcept;
	VkPipelineStageFlags2 GetShaderStages() const noexcept;
	void BuildAccelerationStructure(
		const VkAccelerationStructureGeometryKHR& geometry,
		std::uint32_t primitiveCount,
		VkAccelerationStructureTypeKHR type,
		RhiTlasBuildMode mode,
		RhiResourceHandle scratch,
		RhiResourceHandle destination) noexcept;
	VkDeviceAddress ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes = 0) const noexcept;
	BindingTarget ResolveBindingTarget(RhiBindPoint bindPoint, std::uint32_t bindingIndex) noexcept;
	ShaderBindingState& GetShaderBindingState(RhiBindPoint bindPoint) noexcept;
	static void ResetShaderBindingState(ShaderBindingState& state) noexcept;
	void FlushShaderDescriptorSets(VkPipelineBindPoint bindPoint, ShaderBindingState& state) noexcept;

	static constexpr std::uint32_t MaxRenderTargets = 8;

	const VulkanDevice& m_device;
	const VulkanGpuMemoryAllocator& m_memoryAllocator;
	const VulkanDescriptorService& m_descriptorService;
	VulkanDescriptorTableRegistry& m_descriptorAllocator;
	VulkanRecordingDescriptorPool& m_recordingDescriptorPool;
	VulkanRecordingUploadAllocator& m_recordingUploadPage;
	const VkCommandBuffer m_commandBuffer;
	ShaderBindingState m_graphicsBindings;
	ShaderBindingState m_computeBindings;
	ShaderBindingState m_rayTracingBindings;
	const RhiRayTracingPipeline* m_boundRayTracingPipeline = nullptr;
	const VulkanDebugEventFunctions& m_debugEvents;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	GpuCrashScopes m_gpuCrashScopes;
	#endif
	VkRect2D m_scissorRect = {};
	bool m_bDynamicRenderingActive = false;
};
