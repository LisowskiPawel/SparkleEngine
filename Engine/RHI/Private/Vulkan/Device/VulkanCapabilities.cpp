#include "Vulkan/Device/VulkanCapabilities.h"

#include "Vulkan/Device/VulkanRhi.h"
#include "Vulkan/Device/VulkanExternalFeatureInteropCapabilities.h"
#include "Vulkan/SwapChain/VulkanSwapChain.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "Shaders/ShaderTarget.h"
static RhiFormatSupport QueryFormatSupport(VulkanRhi& rhi, PixelFormat format) noexcept
{
	RhiFormatSupport support{.Format = format};
	if (format == PixelFormat::Unknown)
	{
		return support;
	}

	const VkFormat nativeFormat = VulkanTypeConversions::ToVkFormat(format);
	if (nativeFormat == VK_FORMAT_UNDEFINED)
	{
		return support;
	}

	VkFormatProperties properties{};
	vkGetPhysicalDeviceFormatProperties(rhi.GetPhysicalDevice(), nativeFormat, &properties);
	const VkFormatFeatureFlags optimal = properties.optimalTilingFeatures;

	support.bSupportsShaderResource = (optimal & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0;
	support.bSupportsUnorderedAccess = (optimal & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0;
	support.bSupportsRenderTarget = (optimal & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) != 0;
	support.bSupportsDepthStencil = (optimal & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;
	const bool bAttachmentSupported = support.bSupportsRenderTarget || support.bSupportsDepthStencil;
	support.bSupportsTexture = support.bSupportsShaderResource || bAttachmentSupported;
	return support;
}

RhiCapabilities BuildVulkanCapabilities(VulkanRhi& rhi, VulkanSwapChain& swapChain, bool bHasCommandRecordingContext) noexcept
{
	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(rhi.GetPhysicalDevice(), &properties);

	RhiCapabilities capabilities{};
	capabilities.BackendApi = ERhiBackendApi::Vulkan;
	capabilities.RuntimeShaderBinaryFormat = ShaderBinaryFormat::SpirV;

	capabilities.BindingLimits = RhiBindingLimits{
	    .MaxShaderResourceDescriptors = properties.limits.maxDescriptorSetSampledImages + properties.limits.maxDescriptorSetStorageImages + properties.limits.maxDescriptorSetUniformBuffers
	        + properties.limits.maxDescriptorSetStorageBuffers,
	    .MaxSamplerDescriptors = properties.limits.maxDescriptorSetSamplers,
	    .MaxDescriptorTableEntries = properties.limits.maxDescriptorSetSampledImages + properties.limits.maxDescriptorSetStorageImages,
	};

	capabilities.DescriptorIndexing = RhiDescriptorIndexingCapabilities{
		.bNonUniformSampledImages = rhi.GetFeatureStatus().bNonUniformSampledImagesEnabled,
		.bSupportsPartiallyBoundDescriptorArrays = rhi.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays
	};

	capabilities.MaximumFramesInFlight = swapChain.GetMaximumFramesInFlight();

	for (std::size_t index = 0; index < capabilities.FormatSupport.size(); ++index)
	{
		capabilities.FormatSupport[index] = QueryFormatSupport(rhi, kRhiCapabilityPixelFormats[index]);
	}
	capabilities.RayTracing = rhi.GetRayTracingCapabilities();
	capabilities.bSupportsShaderFloat64 = rhi.GetFeatureStatus().bEnabledShaderFloat64;
	const bool bHasComputeQueue = rhi.GetQueue(ERhiQueueType::Compute) != VK_NULL_HANDLE;
	const bool bHasCopyQueue = rhi.GetQueue(ERhiQueueType::Copy) != VK_NULL_HANDLE;
	capabilities.Queues.Set(ERhiQueueType::Graphics, true, true);
	capabilities.Queues.Set(ERhiQueueType::Compute, bHasComputeQueue, bHasComputeQueue && rhi.HasIndependentQueue(ERhiQueueType::Compute));
	capabilities.Queues.Set(ERhiQueueType::Copy, bHasCopyQueue, bHasCopyQueue && rhi.HasIndependentQueue(ERhiQueueType::Copy));
	capabilities.ExternalFeatureInterop = BuildVulkanExternalFeatureInteropCapabilities(&rhi, bHasCommandRecordingContext);
	return capabilities;
}
