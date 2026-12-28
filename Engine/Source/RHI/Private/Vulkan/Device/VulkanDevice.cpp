// The Vulkan instance, device and queues, with the validation messages and the interposer that wrap them.

#include "Vulkan/Device/VulkanDevice.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
  #include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Diagnostics/VulkanResult.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

VulkanDevice::VulkanDevice(const RhiInterposerHooks& interposerHooks) noexcept :
	GraphicsDevice(interposerHooks)
{
	CreateInstance();
	m_debugMessenger.Initialize(m_instance);
	SelectPhysicalDevice();
	CreateLogicalDevice();
	NotifyInterposerDeviceCreated();
	LoadDeviceDebugFunctions();

#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
	VulkanGpuCrash::Initialize(m_device);
#endif

	LoadRayTracingFunctions();
	BuildRayTracingCapabilities();
	NameBootstrapObjects();
}

VulkanDevice::~VulkanDevice() noexcept
{
	m_queues = {};
	for (const ImmutableSampler& sampler : m_immutableSamplers)
	{
		vkDestroySampler(m_device, sampler.Sampler, nullptr);
	}

	vkDestroyDevice(m_device, nullptr);
	m_debugMessenger.Shutdown();
	vkDestroyInstance(m_instance, nullptr);
}

RhiVulkanExtensionRequirements VulkanDevice::GetInterposerExtensionRequirements() const noexcept
{
	const auto callback = m_interposerHooks.VulkanExtensionRequirements;
	const auto interposerExtensionRequirements = callback != nullptr ? callback(m_interposerHooks.UserData) : RhiVulkanExtensionRequirements{};
	return interposerExtensionRequirements;
}

void VulkanDevice::NotifyInterposerDeviceCreated() noexcept
{
	RhiVulkanNativeDevice nativeDevice{
		.Instance = m_instance,
		.PhysicalDevice = m_physicalDevice,
		.Device = m_device,
		.GraphicsQueueFamily = GetQueueFamilyIndex(RhiQueueType::Graphics),
		.ComputeQueueFamily = GetQueueFamilyIndex(RhiQueueType::Compute)};

	const RhiAdapterIdentity adapterIdentity = BuildVulkanAdapterIdentity(*this);
	StartInterposer(NativeGraphicsDeviceHandle{&nativeDevice}, adapterIdentity);

	const bool bSkipUpgrade = !m_bInterposerActive || m_interposerHooks.UpgradeInterface == nullptr;
	if (bSkipUpgrade)
	{
		return;
	}

	void* queuePresent = reinterpret_cast<void*>(m_queuePresent);
	const bool bUpgraded = m_interposerHooks.UpgradeInterface(RhiInterposerInterfaceKind::QueuePresentFunction, &queuePresent, m_interposerHooks.UserData);
	if (bUpgraded)
	{
		m_queuePresent = reinterpret_cast<PFN_vkQueuePresentKHR>(queuePresent);
	}
}

static VkSamplerAddressMode ToVkAddressMode(RhiSamplerAddressMode address) noexcept
{
	switch (address)
	{
		case RhiSamplerAddressMode::Wrap:
			return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case RhiSamplerAddressMode::Clamp:
			return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		case RhiSamplerAddressMode::Mirror:
			return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
	}

	Diagnostics::Fatal(g_vulkanRhiLogger, __FILE__, __LINE__, "Vulkan received an unsupported sampler address mode.");
}

const VkSampler& VulkanDevice::GetImmutableSampler(const RhiSamplerDesc& desc) noexcept
{
	std::lock_guard lock(m_immutableSamplerMutex);
	const auto existing = std::ranges::find(m_immutableSamplers, desc, &ImmutableSampler::Desc);
	const bool bFoundExisting = existing != m_immutableSamplers.end();
	if (bFoundExisting)
	{
		return existing->Sampler;
	}

	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
	const auto anisotropy = static_cast<float>(desc.MaxAnisotropy);
	const bool bAnisotropic = anisotropy > 1.0f && m_featureStatus.bEnabledSamplerAnisotropy;
	const VkFilter filter = desc.MinMagFilter == RhiSamplerMinMagFilter::Linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;

	const VkSamplerCreateInfo samplerInfo{
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.magFilter = filter,
		.minFilter = filter,
		.mipmapMode = desc.MipFilter == RhiSamplerMipFilter::Linear ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST,
		.addressModeU = ToVkAddressMode(desc.Address.U),
		.addressModeV = ToVkAddressMode(desc.Address.V),
		.addressModeW = ToVkAddressMode(desc.Address.W),
		.anisotropyEnable = bAnisotropic ? VK_TRUE : VK_FALSE,
		.maxAnisotropy = bAnisotropic ? (std::min) (anisotropy, properties.limits.maxSamplerAnisotropy) : 1.0f,
		.compareOp = VK_COMPARE_OP_ALWAYS,
		.maxLod = desc.MipFilter == RhiSamplerMipFilter::None ? 0.0f : VK_LOD_CLAMP_NONE,
		.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK};

	ImmutableSampler& sampler = m_immutableSamplers.emplace_back(desc);
	const VkResult result = vkCreateSampler(m_device, &samplerInfo, nullptr, &sampler.Sampler);
	VulkanResult::RequireSuccess(result, "vkCreateSampler", g_vulkanRhiLogger);
	return sampler.Sampler;
}
