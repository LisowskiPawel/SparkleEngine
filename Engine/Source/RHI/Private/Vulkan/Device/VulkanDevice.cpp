#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Device/VulkanDevice.h"
#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#endif

#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanCapabilities.h"
#include "Vulkan/Diagnostics/VulkanResult.h"

#include <algorithm>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(g_vulkanRhiLogger, "RHI.Vulkan");

VulkanDevice::VulkanDevice(RhiInterposerHooks interposerHooks) noexcept :
	m_interposerHooks(interposerHooks)
{
	CreateInstance();
	CreateDebugMessenger();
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
	if (m_device != VK_NULL_HANDLE)
	{
		for (std::unique_ptr<VulkanCommandQueue>& queue : m_queues)
		{
			queue.reset();
		}
		for (const ImmutableSampler& sampler : m_immutableSamplers)
		{
			vkDestroySampler(m_device, sampler.Sampler, nullptr);
		}
		vkDestroyDevice(m_device, nullptr);
		m_device = VK_NULL_HANDLE;
	}

	m_debugMessenger.Shutdown();

	if (m_instance != VK_NULL_HANDLE)
	{
		vkDestroyInstance(m_instance, nullptr);
		m_instance = VK_NULL_HANDLE;
	}
}

RhiVulkanExtensionRequirements VulkanDevice::GetInterposerExtensionRequirements() const noexcept
{
	const auto callback = m_interposerHooks.VulkanExtensionRequirements;
	return callback != nullptr ? callback(m_interposerHooks.UserData) : RhiVulkanExtensionRequirements{};
}

void VulkanDevice::NotifyInterposerDeviceCreated() noexcept
{
	if (m_interposerHooks.DeviceCreated == nullptr)
	{
		return;
	}

	RhiVulkanNativeDevice nativeDevice{
		.Instance = m_instance,
		.PhysicalDevice = m_physicalDevice,
		.Device = m_device,
		.GraphicsQueueFamily = GetQueueFamilyIndex(RhiQueueType::Graphics),
		.ComputeQueueFamily = GetQueueFamilyIndex(RhiQueueType::Compute)
	};
	const RhiAdapterIdentity adapter = BuildVulkanAdapterIdentity(m_adapterInfo);
	m_bInterposerActive = m_interposerHooks.DeviceCreated(NativeGraphicsDeviceHandle{&nativeDevice}, adapter, m_interposerHooks.UserData);
	if (!m_bInterposerActive || m_interposerHooks.UpgradeInterface == nullptr)
	{
		return;
	}

	void* queuePresent = reinterpret_cast<void*>(m_queuePresent);
	if (m_interposerHooks.UpgradeInterface(RhiInterposerInterfaceKind::QueuePresentFunction, &queuePresent, m_interposerHooks.UserData))
	{
		m_queuePresent = reinterpret_cast<PFN_vkQueuePresentKHR>(queuePresent);
	}
}

void VulkanDevice::NotifyInterposerPresentationReady(bool bReady) noexcept
{
	if (m_interposerHooks.PresentationReady != nullptr)
	{
		m_interposerHooks.PresentationReady(bReady && m_bInterposerActive, m_interposerHooks.UserData);
	}
}

void VulkanDevice::ShutdownInterposer() noexcept
{
	m_bInterposerActive = false;
	NotifyInterposerPresentationReady(false);
	const RhiRuntimeShutdownCallback shutdown = m_interposerHooks.RuntimeShutdown;
	void* const userData = m_interposerHooks.UserData;
	m_interposerHooks = {};
	if (shutdown != nullptr)
	{
		shutdown(userData);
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
	if (existing != m_immutableSamplers.end())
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
		.maxAnisotropy = bAnisotropic ? (std::min)(anisotropy, properties.limits.maxSamplerAnisotropy) : 1.0f,
		.compareOp = VK_COMPARE_OP_ALWAYS,
		.maxLod = desc.MipFilter == RhiSamplerMipFilter::None ? 0.0f : VK_LOD_CLAMP_NONE,
		.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK
	};
	ImmutableSampler& sampler = m_immutableSamplers.emplace_back(desc);
	const VkResult result = vkCreateSampler(m_device, &samplerInfo, nullptr, &sampler.Sampler);
	VulkanResult::RequireSuccess(result, "vkCreateSampler", g_vulkanRhiLogger);
	return sampler.Sampler;
}

void VulkanDevice::WaitForIdle() noexcept
{
	if (m_device != VK_NULL_HANDLE)
	{
		const VkResult result = vkDeviceWaitIdle(m_device);
		#if SPARKLE_WITH_GPU_CRASH_DEBUGGING
		VulkanGpuCrash::ObserveLoss(*this, RhiQueueType::Graphics, result);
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
