// Reports what the Vulkan device supports in neutral terms.

#include "Vulkan/Device/VulkanCapabilities.h"

#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/VulkanTypeConversions.h"

#include <algorithm>

static RhiFormatSupport QueryFormatSupport(VulkanDevice& device, PixelFormat format) noexcept
{
	RhiFormatSupport support{.Format = format};
	const bool bIsUnknown = format == PixelFormat::Unknown;
	if (bIsUnknown)
	{
		return support;
	}

	const VkFormat nativeFormat = VulkanTypeConversions::ToVkFormat(format);
	const bool bNativeFormatMatches = nativeFormat == VK_FORMAT_UNDEFINED;
	if (bNativeFormatMatches)
	{
		return support;
	}

	VkFormatProperties properties{};
	const auto physicalDevice = device.GetPhysicalDevice();
	vkGetPhysicalDeviceFormatProperties(physicalDevice, nativeFormat, &properties);
	const VkFormatFeatureFlags optimal = properties.optimalTilingFeatures;

	support.bSupportsShaderResource = (optimal & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0;
	support.bSupportsUnorderedAccess = (optimal & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0;
	support.bSupportsRenderTarget = (optimal & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) != 0;
	support.bSupportsDepthStencil = (optimal & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;
	const bool bAttachmentSupported = support.bSupportsRenderTarget || support.bSupportsDepthStencil;
	support.bSupportsTexture = support.bSupportsShaderResource || bAttachmentSupported;
	return support;
}

RhiAdapterIdentity BuildVulkanAdapterIdentity(const VulkanDevice& device)
{
	VkPhysicalDeviceIDProperties id{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
	VkPhysicalDeviceProperties2 properties{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &id};
	const auto physicalDevice = device.GetPhysicalDevice();
	vkGetPhysicalDeviceProperties2(physicalDevice, &properties);

	RhiAdapterIdentity identity{.Name = properties.properties.deviceName, .VendorId = properties.properties.vendorID, .DeviceId = properties.properties.deviceID};
	const bool bValidLuid = id.deviceLUIDValid == VK_TRUE;
	if (bValidLuid)
	{
		std::ranges::copy(id.deviceLUID, identity.NativeLuid.begin());
		identity.NativeLuidSizeInBytes = VK_LUID_SIZE;
	}

	return identity;
}

RhiCapabilities BuildVulkanCapabilities(VulkanDevice& device, std::uint32_t maximumFramesInFlight) noexcept
{
	VkPhysicalDeviceProperties properties{};
	const auto physicalDevice = device.GetPhysicalDevice();
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);

	RhiCapabilities capabilities{};
	capabilities.BackendApi = RhiBackendApi::Vulkan;
	capabilities.RuntimeShaderBinaryFormat = ShaderBinaryFormat::SpirV;

	capabilities.MaxDescriptorTableEntries = properties.limits.maxDescriptorSetSampledImages + properties.limits.maxDescriptorSetStorageImages;

	capabilities.DescriptorIndexing = RhiDescriptorIndexingCapabilities{
		.bNonUniformSampledImages = device.GetFeatureStatus().bNonUniformSampledImagesEnabled,
		.bSupportsPartiallyBoundDescriptorArrays = device.GetFeatureStatus().bEnabledPartiallyBoundDescriptorArrays};

	capabilities.MaximumFramesInFlight = maximumFramesInFlight;

	for (std::size_t index = 0; index < capabilities.FormatSupport.size(); ++index)
	{
		capabilities.FormatSupport[index] = QueryFormatSupport(device, kRhiCapabilityPixelFormats[index]);
	}

	capabilities.RayTracing = device.GetRayTracingCapabilities();
	capabilities.bSupportsShaderFloat64 = device.GetFeatureStatus().bEnabledShaderFloat64;
	capabilities.Queues.Set(RhiQueueType::Graphics, true, true);

	const bool bHasIndependentQueue = device.HasIndependentQueue(RhiQueueType::Compute);
	capabilities.Queues.Set(RhiQueueType::Compute, true, bHasIndependentQueue);

	const bool bIndependentCopyQueue = device.HasIndependentQueue(RhiQueueType::Copy);
	capabilities.Queues.Set(RhiQueueType::Copy, true, bIndependentCopyQueue);
	capabilities.Adapter = BuildVulkanAdapterIdentity(device);
	return capabilities;
}
