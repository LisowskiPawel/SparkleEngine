#pragma once

#include "Capture/RhiCaptureService.h"
#include "Commands/RhiQueue.h"
#include "Vulkan/VulkanIncludes.h"
#include "Vulkan/Memory/VulkanGpuAllocation.h"

#include <cstdint>
#include <memory>

class VulkanRhi;
class VulkanGpuMemoryAllocator;

template <typename Implementation> class RhiCaptureServiceAdapter;

class VulkanTextureReadback final
{
public:
	explicit VulkanTextureReadback(VulkanRhi& rhi, VulkanGpuMemoryAllocator& memoryAllocator) noexcept;

private:
	template <typename Implementation> friend class RhiCaptureServiceAdapter;
	struct PendingReadback;

	std::unique_ptr<PendingReadback> BeginReadback(const RhiTextureCaptureRequest& request) noexcept;
	bool RecordReadbackCopy(PendingReadback& pending, const RhiTextureCaptureRequest& request) noexcept;
	bool SubmitReadback(PendingReadback& pending, RhiResourceHandle source) noexcept;
	RhiCaptureReadback TakeReadback(PendingReadback& pending) noexcept;
	bool IsReadbackComplete(const PendingReadback& pending) const noexcept;
	void WaitForReadback(const PendingReadback& pending) noexcept;

	VulkanRhi& m_rhi;
	VulkanGpuMemoryAllocator& m_memoryAllocator;
};

struct VulkanTextureReadback::PendingReadback final
{
	PendingReadback() noexcept = default;
	~PendingReadback() noexcept;
	PendingReadback(const PendingReadback&) = delete;
	PendingReadback& operator=(const PendingReadback&) = delete;
	PendingReadback(PendingReadback&&) = delete;
	PendingReadback& operator=(PendingReadback&&) = delete;

	VulkanGpuMemoryAllocator* MemoryAllocator = nullptr;
	VkDevice Device = VK_NULL_HANDLE;
	RhiCaptureReadback Output;
	RhiSubmissionToken Submission;
	std::unique_ptr<VulkanGpuAllocationRecord> Buffer;
	VkCommandPool CommandPool = VK_NULL_HANDLE;
	VkCommandBuffer CommandBuffer = VK_NULL_HANDLE;
};
