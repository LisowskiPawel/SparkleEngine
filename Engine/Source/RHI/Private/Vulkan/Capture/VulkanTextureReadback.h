#pragma once

#include "RHI/Public/Capture/RhiCaptureService.h"
#include "RHI/Public/Commands/RhiQueue.h"
#include "Vulkan/VulkanIncludes.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <cstdint>
#include <memory>

class VulkanRhi;
class VulkanGpuMemoryAllocator;

class VulkanTextureReadback final : public RhiCaptureService
{
public:
	explicit VulkanTextureReadback(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;
	std::unique_ptr<RhiTextureReadback> BeginTextureReadback(const RhiTextureCaptureRequest& request) noexcept override;

private:
	struct PendingReadback;

	bool RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept;
	bool SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept;

	VulkanRhi& m_rhi;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
};

struct VulkanTextureReadback::PendingReadback final : RhiTextureReadback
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
	VulkanRhi* DeviceOwner = nullptr;
	RhiCaptureReadback Output;
	RhiSubmissionToken Submission;
	std::unique_ptr<VulkanGpuAllocationRecord> Buffer;
	VkCommandPool CommandPool = VK_NULL_HANDLE;
	VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
};
