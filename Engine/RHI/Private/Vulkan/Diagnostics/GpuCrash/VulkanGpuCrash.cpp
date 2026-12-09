#include "Vulkan/VulkanPCH.h"
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <exception>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogVulkanGpuCrash, "RHI.Vulkan.GpuCrash");

namespace VulkanGpuCrash
{
	PFN_vkCmdSetCheckpointNV SetCheckpoint = nullptr;
	PFN_vkGetQueueCheckpointDataNV GetCheckpoints = nullptr;
	static PFN_GFSDK_Aftermath_GetShaderHashSpirv GetShaderHash = nullptr;
}

VulkanGpuCrashConfiguration::VulkanGpuCrashConfiguration(VkPhysicalDevice physicalDevice, std::vector<const char*>& extensions)
{
	if (GpuCrashSession::Current() == nullptr)
	{
		return;
	}
	VkPhysicalDeviceProperties properties;
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);
	if (properties.vendorID != 0x10de)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Aftermath requires an NVIDIA Vulkan device.");
	}

	std::uint32_t count = 0;
	if (vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, nullptr) != VK_SUCCESS)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Cannot query Aftermath Vulkan extensions.");
	}
	std::vector<VkExtensionProperties> available(count);
	if (vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count, available.data()) != VK_SUCCESS)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Cannot read Aftermath Vulkan extensions.");
	}

	const std::array required{VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME, VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME};
	for (const char* name : required)
	{
		const bool bExtensionUnavailable = !std::ranges::any_of(available, [name](const auto& extension) { return std::strcmp(name, extension.extensionName) == 0; });

		if (bExtensionUnavailable)
		{
			Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Required Aftermath Vulkan extension is unavailable.");
		}
		extensions.push_back(name);
	}

	VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &m_features};
	vkGetPhysicalDeviceFeatures2(physicalDevice, &features);
	if (m_features.diagnosticsConfig != VK_TRUE)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Vulkan diagnosticsConfig is unavailable.");
	}

	m_config.flags = VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_DEBUG_INFO_BIT_NV | VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_RESOURCE_TRACKING_BIT_NV
	    | VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_ERROR_REPORTING_BIT_NV;

	m_bEnabled = true;
}

void VulkanGpuCrashConfiguration::Attach(VkDeviceCreateInfo& device, VkPhysicalDeviceFeatures2& features) noexcept
{
	if (m_bEnabled)
	{
		m_features.pNext = features.pNext;
		features.pNext = &m_features;
		m_config.pNext = device.pNext;
		device.pNext = &m_config;
	}
}

void VulkanGpuCrash::Initialize(VkDevice device)
try
{
	if (auto* session = GpuCrashSession::Current())
	{
		GetShaderHash = reinterpret_cast<PFN_GFSDK_Aftermath_GetShaderHashSpirv>(session->Aftermath().RequireExport("GFSDK_Aftermath_GetShaderHashSpirv"));
		SetCheckpoint = reinterpret_cast<PFN_vkCmdSetCheckpointNV>(vkGetDeviceProcAddr(device, "vkCmdSetCheckpointNV"));
		GetCheckpoints = reinterpret_cast<PFN_vkGetQueueCheckpointDataNV>(vkGetDeviceProcAddr(device, "vkGetQueueCheckpointDataNV"));
		if (SetCheckpoint == nullptr || GetCheckpoints == nullptr)
		{
			Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Requested Vulkan checkpoint functions are unavailable.");
		}
	}
}
catch (const std::exception& error)
{
	Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, error.what());
}

bool VulkanGpuCrash::SupportsCheckpoints() noexcept
{
	return GpuCrashSession::Current() != nullptr && SetCheckpoint != nullptr && GetCheckpoints != nullptr;
}

void VulkanGpuCrash::Checkpoint(VkCommandBuffer commands, const void* token) noexcept
{
	if (SetCheckpoint != nullptr && commands != VK_NULL_HANDLE && token != nullptr)
	{
		SetCheckpoint(commands, token);
	}
}

void VulkanGpuCrash::Shader(std::span<const std::byte> code) noexcept
{
	if (auto* session = GpuCrashSession::Current())
	{
		const GFSDK_Aftermath_SpirvCode spirv{code.data(), static_cast<std::uint32_t>(code.size())};
		GFSDK_Aftermath_ShaderBinaryHash id{};
		const bool bHasHash = GetShaderHash(GFSDK_Aftermath_Version_API, &spirv, &id) == GFSDK_Aftermath_Result_Success;
		// The SDK debug-name API requires a qualified full/stripped pair, which this cook does not emit.
		session->RecordShaderIdentity(code, id.hash, bHasHash, nullptr);
	}
}

void VulkanGpuCrash::ObserveLoss(VulkanRhi& rhi, ERhiQueueType observedQueue, VkResult result) noexcept
{
	auto* session = GpuCrashSession::Current();
	if (session == nullptr || result != VK_ERROR_DEVICE_LOST || !session->BeginLoss(result))
	{
		return;
	}

	CollectDeviceLossReport(rhi, observedQueue, GetCheckpoints, *session);
	session->FinishLoss(result);
}
