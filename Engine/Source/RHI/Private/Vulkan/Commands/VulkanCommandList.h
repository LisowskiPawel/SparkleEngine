// Translates recorded RHI commands into one Vulkan command buffer.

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
class VulkanDescriptorAllocator;
class VulkanRecordingDescriptorPool;
class VulkanBindingLayout;
class VulkanDevice;
struct VulkanResourceStateMapping;

class VulkanCommandList final : public RhiCommandList
{
public:
	VulkanCommandList(
		RhiQueueType queueType,
		VulkanGpuMemoryAllocator& memoryAllocator,
		RecordingUploadAllocator& uploads,
		const VulkanDevice& device,
		const VulkanDescriptorAllocator& descriptorAllocator,
		VulkanRecordingDescriptorPool& descriptorPool,
		VkCommandBuffer commandBuffer);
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
	void ResetBoundState() noexcept override;
	void BindAccelerationStructure(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept override;
	void BindDescriptorTable(RhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept override;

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

	void RecordRayTracingPipeline(const RhiRayTracingPipeline& pipeline) noexcept override;
	bool RecordConstantBuffer(RhiBindPoint bindPoint, std::uint32_t bindingIndex, const GpuAllocationRecord& page, std::uint64_t offsetInBytes, std::uint32_t sizeInBytes) noexcept override;
	void RecordVertexBuffer(const RhiVertexBufferView& view) noexcept override;
	void RecordIndexBuffer(const RhiIndexBufferView& view) noexcept override;

	void RecordTraceRays(const RhiTraceRaysDesc& desc) noexcept override;
	void RecordBlasBuild(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept override;
	void RecordTlasBuild(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, RhiTlasBuildMode buildMode) noexcept override;

	void RecordCopy(RhiResourceHandle destination, RhiResourceHandle source) noexcept override;
	void RecordTextureToBufferCopy(RhiResourceHandle destinationBuffer, RhiResourceHandle sourceTexture, const RhiTextureBufferLayout& layout) noexcept override;

	void RecordTransition(RhiResourceHandle resource, RhiResourceState before, RhiResourceState after) noexcept override;
	void RecordUnorderedAccessBarrier(RhiResourceHandle resource) noexcept override;

	static const RhiBindingLayoutItem* FindBindingByIndex(const VulkanBindingLayout* layout, std::uint32_t bindingIndex) noexcept;
	bool ResolveResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept;

	// A resource that cannot be used while recording is fatal.
	VulkanRecordingResource RequireResource(RhiResourceHandle resource) const noexcept;
	VkBuffer RequireBuffer(RhiResourceHandle resource) const noexcept;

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
	const VulkanDescriptorAllocator& m_descriptorAllocator;
	VulkanRecordingDescriptorPool& m_recordingDescriptorPool;
	const VkCommandBuffer m_commandBuffer;
	ShaderBindingState m_graphicsBindings;
	ShaderBindingState m_computeBindings;
	ShaderBindingState m_rayTracingBindings;
	const VulkanDebugEventFunctions& m_debugEvents;
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	GpuCrashScopes m_gpuCrashScopes;
#endif
	VkRect2D m_scissorRect = {};
	bool m_bDynamicRenderingActive = false;
};
