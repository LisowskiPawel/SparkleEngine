#include "Vulkan/Device/VulkanCapabilities.h"

#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Presentation/VulkanSwapChain.h"
#include "Vulkan/VulkanTypeConversions.h"
#include "RHI/Public/Shaders/ShaderTarget.h"

static RhiFormatSupport QueryFormatSupport(VulkanDevice& device, PixelFormat format) noexcept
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
	vkGetPhysicalDeviceFormatProperties(device.GetPhysicalDevice(), nativeFormat, &properties);
	const VkFormatFeatureFlags optimal = properties.optimalTilingFeatures;

	support.bSupportsShaderResource = (optimal & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0;
	support.bSupportsUnorderedAccess = (optimal & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0;
	support.bSupportsRenderTarget = (optimal & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) != 0;
	support.bSupportsDepthStencil = (optimal & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;
	const bool bAttachmentSupported = support.bSupportsRenderTarget || support.bSupportsDepthStencil;
	support.bSupportsTexture = support.bSupportsShaderResource || bAttachmentSupported;
	return support;
}

RhiAdapterIdentity BuildVulkanAdapterIdentity(const VulkanAdapterInfo& adapter)
{
	RhiAdapterIdentity identity{.Name = adapter.Name, .DriverDescription = adapter.Driver, .VendorId = adapter.VendorId, .DeviceId = adapter.DeviceId};
	if (adapter.bLuidValid)
	{
		identity.NativeLuid = adapter.Luid;
		identity.NativeLuidSizeInBytes = static_cast<std::uint32_t>(adapter.Luid.size());
	}
	return identity;
}

RhiCapabilities BuildVulkanCapabilities(VulkanDevice& device, VulkanSwapChain& swapChain) noexcept
{
	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(device.GetPhysicalDevice(), &properties);

	RhiCapabilities capabilities{};
	capabilities.BackendApi = RhiBackendApi::Vulkan;
	capabilities.RuntimeShaderBinaryFormat = ShaderBinaryFormat::SpirV;

	capabilities.MaxDescriptorTableEntries = properties.limits.maxDescriptorSetSampledImages + properties.limits.maxDescriptorSetStorageImages;

	capabilities.DescriptorIndexing = RhiDescriptorIndexingCapabilities{
		.bNonUniformSampledImages = device.GetFeatureStatus().bNonUniformSampledImagesEnabled,
		.bSupportsPartiallyBoundDescriptorArrays = device.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays
	};

	capabilities.MaximumFramesInFlight = swapChain.GetMaximumFramesInFlight();

	for (std::size_t index = 0; index < capabilities.FormatSupport.size(); ++index)
	{
		capabilities.FormatSupport[index] = QueryFormatSupport(device, kRhiCapabilityPixelFormats[index]);
	}
	capabilities.RayTracing = device.GetRayTracingCapabilities();
	capabilities.bSupportsShaderFloat64 = device.GetFeatureStatus().bEnabledShaderFloat64;
	const bool bHasComputeQueue = device.GetQueue(RhiQueueType::Compute) != VK_NULL_HANDLE;
	const bool bHasCopyQueue = device.GetQueue(RhiQueueType::Copy) != VK_NULL_HANDLE;
	capabilities.Queues.Set(RhiQueueType::Graphics, true, true);
	capabilities.Queues.Set(RhiQueueType::Compute, bHasComputeQueue, bHasComputeQueue && device.HasIndependentQueue(RhiQueueType::Compute));
	capabilities.Queues.Set(RhiQueueType::Copy, bHasCopyQueue, bHasCopyQueue && device.HasIndependentQueue(RhiQueueType::Copy));
	capabilities.Adapter = BuildVulkanAdapterIdentity(device.GetAdapterInfo());
	return capabilities;
}
