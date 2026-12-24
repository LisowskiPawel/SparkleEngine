#pragma once

#include "RHI/Public/Commands/RenderCommandList.h"
#include "Vulkan/Diagnostics/VulkanDebugEvents.h"
#include "Vulkan/Memory/VulkanRecordingResource.h"
#include "Vulkan/VulkanIncludes.h"
#include "RHI/Public/Bindings/RenderBindingLayout.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Diagnostics/GpuCrash/GpuCrashMarkers.h"
#endif

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class VulkanGpuMemoryAllocator;
class VulkanDescriptorAllocator;
class VulkanDescriptorService;
class VulkanRecordingDescriptorPool;
class VulkanRecordingUploadPage;
class VulkanBindingLayout;
class VulkanRhi;
struct VulkanResourceStateMapping;

class VulkanRenderCommandList final : public RenderCommandList
{
public:
	VulkanRenderCommandList(
		const VulkanRhi& rhi,
		const VulkanGpuMemoryAllocator& memoryAllocator,
		const VulkanDescriptorService& descriptorService,
		VulkanDescriptorAllocator& descriptorAllocator,
		VulkanRecordingDescriptorPool& descriptorPool,
		VulkanRecordingUploadPage& uploadPage,
		VkCommandBuffer commandBuffer,
		ERhiQueueType queueType);
	~VulkanRenderCommandList() noexcept override;

	ERhiBackendApi GetBackendApi() const noexcept override;

	VkCommandBuffer GetVulkanCommandBuffer() const noexcept { return m_commandBuffer; }

	NativeGraphicsCommandListHandle GetNativeHandle(const RhiNativeInteropRequest& request) const noexcept override;
	bool SupportsDiagnosticScopes() const noexcept override;
	void BeginDiagnosticScope(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept override;
	void EndDiagnosticScope() noexcept override;
	void InsertDiagnosticMarker(std::string_view label, RhiDiagnosticLabelColor color = {}) noexcept override;
	void SetPipeline(const RenderPipeline& pipeline) noexcept override;
	void SetBindingLayout(ERhiBindPoint bindPoint, const RenderBindingLayout& bindingLayout) noexcept override;
	void SetRayTracingPipeline(const RayTracingPipeline& pipeline) noexcept override;
	void ResetBoundState() noexcept override;
	bool BindConstantBuffer(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, const void* data, std::uint32_t sizeInBytes) noexcept override;
	void BindAccelerationStructure(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiResourceHandle resource) noexcept override;
	void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiDescriptorTableHandle tableBinding) noexcept override;
	void BindDescriptorTable(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, RhiGpuDescriptorHandle baseDescriptor) noexcept override;
	void SetPushConstants(ERhiBindPoint bindPoint, std::uint32_t bindingIndex, std::uint32_t num32BitValues, const void* data, std::uint32_t destOffsetIn32BitValues) noexcept override;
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
	void DrawInstanced(std::uint32_t vertexCountPerInstance, std::uint32_t instanceCount, std::uint32_t startVertexLocation, std::uint32_t startInstanceLocation) noexcept override;
	void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) noexcept override;
	void TraceRays(const TraceRaysDesc& desc) noexcept override;
	void BuildBottomLevelAccelerationStructure(const RhiRayTracingGeometryDesc& geometry, RhiResourceHandle scratch, RhiResourceHandle destination) noexcept override;
	void BuildTlas(RhiResourceHandle instances, std::uint32_t instanceCount, RhiResourceHandle scratch, RhiResourceHandle destination, ERhiTlasBuildMode buildMode = ERhiTlasBuildMode::Build) noexcept
	override;
	void CopyResource(RhiResourceHandle destinationResource, RhiResourceHandle sourceResource) noexcept override;
	void AliasResource(RhiResourceHandle beforeResource, RhiResourceHandle afterResource) noexcept override;
	void TransitionResource(RhiResourceHandle resource, ResourceState before, ResourceState after) noexcept override;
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
		const CompiledBinding* Binding = nullptr;
		VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;
	};

	RhiRecordingResourceLifetime* RetainResource(RhiResourceHandle resource) noexcept override;

	static const CompiledBinding* FindBindingByIndex(const VulkanBindingLayout* layout, std::uint32_t bindingIndex) noexcept;
	VkBuffer ResolveVertexInputBuffer(RhiResourceHandle resource) const noexcept;
	bool ResolveResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept;
	VulkanRecordingResource PrepareResource(RhiResourceHandle resource) noexcept;
	VkPipelineStageFlags2 GetShaderStages() const noexcept;
	void BuildAccelerationStructure(
		const VkAccelerationStructureGeometryKHR& geometry,
		std::uint32_t primitiveCount,
		VkAccelerationStructureTypeKHR type,
		ERhiTlasBuildMode mode,
		RhiResourceHandle scratch,
		RhiResourceHandle destination) noexcept;
	VkDeviceAddress ResolveBufferAddress(RhiResourceHandle handle, std::uint64_t offsetInBytes = 0) const noexcept;
	BindingTarget ResolveBindingTarget(ERhiBindPoint bindPoint, std::uint32_t bindingIndex) noexcept;
	ShaderBindingState& GetShaderBindingState(ERhiBindPoint bindPoint) noexcept;
	static void ResetShaderBindingState(ShaderBindingState& state) noexcept;
	void FlushShaderDescriptorSets(VkPipelineBindPoint bindPoint, ShaderBindingState& state) noexcept;

	static constexpr std::uint32_t MaxRenderTargets = 8;

	const VulkanRhi& m_rhi;
	const VulkanGpuMemoryAllocator& m_memoryAllocator;
	const VulkanDescriptorService& m_descriptorService;
	VulkanDescriptorAllocator& m_descriptorAllocator;
	VulkanRecordingDescriptorPool& m_recordingDescriptorPool;
	VulkanRecordingUploadPage& m_recordingUploadPage;
	const VkCommandBuffer m_commandBuffer;
	ShaderBindingState m_graphicsBindings;
	ShaderBindingState m_computeBindings;
	ShaderBindingState m_rayTracingBindings;
	const RayTracingPipeline* m_boundRayTracingPipeline = nullptr;
	const VulkanDebugEventFunctions& m_debugEvents;
	#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	GpuCrashScopes m_gpuCrashScopes;
	#endif
	VkRect2D m_scissorRect = {};
	bool m_bDynamicRenderingActive = false;
};
