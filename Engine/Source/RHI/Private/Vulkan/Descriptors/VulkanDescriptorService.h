#pragma once

#include "RHI/Public/Interop/ResourceState.h"

#include "RHI/Public/Descriptors/RhiDescriptorService.h"
#include "Descriptors/RhiDescriptorSlots.h"
#include "RHI/Public/Interop/RhiNativeHandles.h"
#include "RHI/Public/Resources/RhiResourceView.h"
#include "Vulkan/Descriptors/VulkanDescriptorAllocator.h"
#include "Vulkan/VulkanIncludes.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

class VulkanRhi;
class VulkanSwapChain;
class VulkanGpuMemoryAllocator;
class VulkanRenderCommandList;
class VulkanRenderHardwareInterface;
struct RhiCapabilities;
struct VulkanRecordingResource;

class VulkanDescriptorService final : public RhiDescriptorService
{
public:
	VulkanDescriptorService(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator, const RhiCapabilities& capabilities) noexcept;
	~VulkanDescriptorService() noexcept;

	VulkanDescriptorService(const VulkanDescriptorService&) = delete;
	VulkanDescriptorService& operator=(const VulkanDescriptorService&) = delete;
	VulkanDescriptorService(VulkanDescriptorService&&) = delete;
	VulkanDescriptorService& operator=(VulkanDescriptorService&&) = delete;

	VulkanDescriptorAllocator& GetAllocator() noexcept { return m_allocator; }

	void BeginFrame(std::uint32_t frameIndex) noexcept override;
	void BindGlobalDescriptorState(RenderCommandList& commandList) const noexcept override;

	RhiResourceViewHandle CreateResourceView(const RhiResourceViewDesc& desc) override;
	void ReleaseResourceView(RhiResourceViewHandle view) noexcept override;
	RhiCpuDescriptorHandle GetResourceViewCpuHandle(RhiResourceViewHandle view) const noexcept override;
	RhiGpuDescriptorHandle GetResourceViewGpuHandle(RhiResourceViewHandle view) const noexcept override;
	VkImageView GetRegisteredImageView(RhiGpuDescriptorHandle descriptorHandle) const noexcept;
	void RebuildSwapChainBackBufferViews(const VulkanSwapChain& swapChain) noexcept;
	RhiResourceViewHandle GetSwapChainBackBufferView(std::uint32_t backBufferIndex) const noexcept;

private:
	RhiDescriptorTableHandle CreateDescriptorTable(std::span<const RhiResourceViewHandle> views) override;
	void ReleaseDescriptorTable(RhiDescriptorTableHandle tableHandle) noexcept override;
	friend class VulkanRenderCommandList;
	friend class VulkanRenderDeviceServices;
	friend class VulkanRenderHardwareInterface;

	void PublishRecordingReadView() noexcept;
	VulkanDescriptorEntry ResolveRecordingDescriptor(RhiGpuDescriptorHandle handle) const noexcept;
	NativeTextureViewInfo ResolveNativeTextureViewInfo(RhiResourceViewHandle view, RhiResourceHandle resource, ResourceState state) const noexcept override;
	RhiResourceViewHandle CreateImageResourceView(const RhiResourceViewDesc& desc, VkImageUsageFlagBits usage);
	RhiResourceViewHandle CreateBufferDescriptorView(const RhiResourceViewDesc& desc);

	struct ResourceViewRecord final
	{
		VkImage Image = VK_NULL_HANDLE;
		VkImageView ImageView = VK_NULL_HANDLE;
		PixelFormat Format = PixelFormat::Unknown;
		VkExtent3D Extent = {};
		RhiTextureViewRange Texture = {};
		VkImageUsageFlags Usage = 0;
		VkImageAspectFlags AspectMask = 0;
		VulkanDescriptorEntry Descriptor;
		bool bOwnsImageView = false;
		bool bExternalImage = false;
	};

	struct RecordingImageResource final
	{
		VkImage Image = VK_NULL_HANDLE;
		VkFormat Format = VK_FORMAT_UNDEFINED;
		VkExtent3D Extent = {};
		VkImageAspectFlags AspectMask = 0;
		VkImageUsageFlags Usage = 0;
	};

	struct RecordingDescriptor final
	{
		VulkanDescriptorEntry Entry;
		std::uint16_t Generation = 0;
	};

	struct RecordingReadView final
	{
		std::vector<RecordingDescriptor> Descriptors;
		std::vector<RecordingImageResource> ImageResources;
	};

	RhiResourceViewHandle AddResourceView(ResourceViewRecord record);
	const ResourceViewRecord* FindResourceViewRecord(RhiResourceViewHandle view) const noexcept;
	VkImageView CreateImageView(const RhiResourceViewDesc& desc, VkImageAspectFlags aspectMask) const;
	VkImageAspectFlags ResolveViewAspectMask(const RhiResourceViewDesc& desc) const noexcept;
	bool ResolveRegisteredImageResource(RhiResourceHandle resource, VulkanRecordingResource& outResource) const noexcept;
	void DestroyResourceView(ResourceViewRecord& record) noexcept;

	VulkanRhi& m_rhi;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
	VulkanDescriptorAllocator m_allocator;
	std::vector<ResourceViewRecord> m_resourceViewRecords;
	RhiDescriptorSlots m_resourceViewSlots;
	std::vector<RhiResourceViewHandle> m_swapChainBackBufferViews;
	std::atomic<std::shared_ptr<const RecordingReadView>> m_recordingReadView;
	bool m_bRecordingViewsDirty = false;
};
