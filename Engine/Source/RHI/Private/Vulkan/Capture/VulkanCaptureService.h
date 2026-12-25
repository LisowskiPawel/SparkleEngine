#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "Vulkan/VulkanIncludes.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <cstdint>
#include <memory>

class VulkanDevice;
class VulkanGpuMemoryAllocator;

class VulkanCaptureService final : public RhiCaptureService
{
public:
	explicit VulkanCaptureService(VulkanDevice& device, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;
	std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept override;

private:
	struct PendingReadback;

	bool RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept;
	bool SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept;

	VulkanDevice& m_device;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
};

struct VulkanCaptureService::PendingReadback final : RhiTextureReadback
{
	PendingReadback() noexcept = default;
	~PendingReadback() noexcept override;
	bool TryTake(RhiCaptureReadback& readback) noexcept override;
	RhiCaptureReadback ReadPixels() noexcept;
	PendingReadback(const PendingReadback&) = delete;
	PendingReadback& operator=(const PendingReadback&) = delete;
	PendingReadback(PendingReadback&&) = delete;
	PendingReadback& operator=(PendingReadback&&) = delete;

	VulkanGpuMemoryAllocator* MemoryAllocator = nullptr;
	VulkanDevice* DeviceOwner = nullptr;
	RhiCaptureReadback Output;
	RhiSubmissionToken Submission;
	std::unique_ptr<VulkanGpuAllocationRecord> Buffer;
	VkCommandPool CommandPool = VK_NULL_HANDLE;
	VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
};
