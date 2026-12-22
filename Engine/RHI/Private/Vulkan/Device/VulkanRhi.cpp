#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanRhi.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Core/VulkanResult.h"

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

VulkanRhi::VulkanRhi() noexcept
{
	CreateInstance();
	CreateDebugMessenger();
	SelectPhysicalDevice();
	CreateLogicalDevice();
	// Preserve the device sampler used by shipped Vulkan shader layouts.
	const VkSamplerCreateInfo samplerInfo{
	    .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
	    .magFilter = VK_FILTER_LINEAR,
	    .minFilter = VK_FILTER_LINEAR,
	    .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
	    .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
	    .maxAnisotropy = 1.0f,
	    .compareOp = VK_COMPARE_OP_ALWAYS,
	    .maxLod = VK_LOD_CLAMP_NONE,
	    .borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK};
	const VkResult samplerResult = vkCreateSampler(m_device, &samplerInfo, nullptr, &m_immutableSampler);
	VulkanResult::RequireSuccess(samplerResult, "vkCreateSampler", g_vulkanRhiLogger);
	LoadDeviceDebugFunctions();
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Initialize(m_device);
#endif
	LoadRayTracingFunctions();
	BuildRayTracingCapabilities();
	NameBootstrapObjects();
}

VulkanRhi::~VulkanRhi() noexcept
{
	if (m_device != VK_NULL_HANDLE)
	{
		for (std::unique_ptr<VulkanCommandQueue>& queue : m_queues)
		{
			queue.reset();
		}
		vkDestroySampler(m_device, m_immutableSampler, nullptr);
		vkDestroyDevice(m_device, nullptr);
		m_device = VK_NULL_HANDLE;
	}

	m_debugLayer.Shutdown();

	if (m_instance != VK_NULL_HANDLE)
	{
		vkDestroyInstance(m_instance, nullptr);
		m_instance = VK_NULL_HANDLE;
	}
}

void VulkanRhi::WaitForIdle() noexcept
{
	if (m_device != VK_NULL_HANDLE)
	{
		const VkResult result = vkDeviceWaitIdle(m_device);
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		VulkanGpuCrash::ObserveLoss(*this, ERhiQueueType::Graphics, result);
		if (result == VK_ERROR_DEVICE_LOST)
		{
			const auto failureMessage = VulkanResult::FormatFailure("vkDeviceWaitIdle", result);
			Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, failureMessage);
		}
#endif
		if (!VulkanResult::Succeeded(result))
		{
			SPDLOG_LOGGER_WARN(g_vulkanRhiLogger, "vkDeviceWaitIdle failed: {}", VulkanResult::ToString(result));
		}
	}
}

VkInstance VulkanRhi::GetInstance() const noexcept
{
	return m_instance;
}

VkPhysicalDevice VulkanRhi::GetPhysicalDevice() const noexcept
{
	return m_physicalDevice;
}

VkDevice VulkanRhi::GetDevice() const noexcept
{
	return m_device;
}

const VulkanAdapterInfo& VulkanRhi::GetAdapterInfo() const noexcept
{
	return m_adapterInfo;
}

const VulkanFeatureStatus& VulkanRhi::GetFeatureStatus() const noexcept
{
	return m_featureStatus;
}

const std::vector<std::string>& VulkanRhi::GetEnabledDeviceExtensions() const noexcept
{
	return m_enabledDeviceExtensions;
}
