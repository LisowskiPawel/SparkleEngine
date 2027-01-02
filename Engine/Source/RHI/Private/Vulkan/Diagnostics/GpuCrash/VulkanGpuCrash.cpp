// Enables NVIDIA Vulkan device diagnostics, records command checkpoints and reports them after a device loss.
#include "Vulkan/VulkanPCH.h"
#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"
#include "Vulkan/Commands/VulkanCommandQueue.h"
#include "Vulkan/Device/VulkanDevice.h"
#include "Vulkan/Device/VulkanDeviceExtensions.h"

#include <algorithm>
#include <array>
#include <format>

SPARKLE_DEFINE_LOG_CATEGORY_STATIC(LogVulkanGpuCrash, "RHI.Vulkan.GpuCrash");

namespace VulkanGpuCrash
{
	PFN_vkCmdSetCheckpointNV SetCheckpoint = nullptr;
	PFN_vkGetQueueCheckpointDataNV GetCheckpoints = nullptr;
}

VulkanGpuCrashConfiguration::VulkanGpuCrashConfiguration(VkPhysicalDevice physicalDevice, std::span<const VkExtensionProperties> available, std::vector<const char*>& enabled)
{
	const bool bMissingCurrent = GpuCrashSession::Current() == nullptr;
	if (bMissingCurrent)
	{
		return;
	}

	VkPhysicalDeviceProperties properties;
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);

	const bool bVendorIDDiffers = properties.vendorID != 0x10de;
	if (bVendorIDDiffers)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Aftermath requires an NVIDIA Vulkan device.");
	}

	const std::array required{VK_NV_DEVICE_DIAGNOSTIC_CHECKPOINTS_EXTENSION_NAME, VK_NV_DEVICE_DIAGNOSTICS_CONFIG_EXTENSION_NAME};
	for (const char* name : required)
	{
		const bool bMissingExtension = !VulkanDeviceExtensions::Contains(available, name);
		if (bMissingExtension)
		{
			Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, name);
		}

		enabled.push_back(name);
	}

	VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &m_features};
	vkGetPhysicalDeviceFeatures2(physicalDevice, &features);

	const bool bDiagnosticsConfigDiffers = m_features.diagnosticsConfig != VK_TRUE;
	if (bDiagnosticsConfigDiffers)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Vulkan diagnosticsConfig is unavailable.");
	}

	m_config.flags = VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_DEBUG_INFO_BIT_NV | VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_RESOURCE_TRACKING_BIT_NV
		| VK_DEVICE_DIAGNOSTICS_CONFIG_ENABLE_SHADER_ERROR_REPORTING_BIT_NV;
}

void VulkanGpuCrashConfiguration::Attach(VkDeviceCreateInfo& nativeDevice, VkPhysicalDeviceFeatures2& features) noexcept
{
	const bool bDiagnosticsConfigMatches = m_features.diagnosticsConfig == VK_TRUE;
	if (bDiagnosticsConfigMatches)
	{
		m_features.pNext = features.pNext;
		features.pNext = &m_features;
		m_config.pNext = nativeDevice.pNext;
		nativeDevice.pNext = &m_config;
	}
}

void VulkanGpuCrash::Initialize(VkDevice nativeDevice)
{
	const bool bMissingCurrent = GpuCrashSession::Current() == nullptr;
	if (bMissingCurrent)
	{
		return;
	}

	SetCheckpoint = reinterpret_cast<PFN_vkCmdSetCheckpointNV>(vkGetDeviceProcAddr(nativeDevice, "vkCmdSetCheckpointNV"));
	GetCheckpoints = reinterpret_cast<PFN_vkGetQueueCheckpointDataNV>(vkGetDeviceProcAddr(nativeDevice, "vkGetQueueCheckpointDataNV"));

	const bool bCheckpointsUnavailable = !SupportsCheckpoints();
	if (bCheckpointsUnavailable)
	{
		Diagnostics::Fatal(LogVulkanGpuCrash, __FILE__, __LINE__, "Requested Vulkan checkpoint functions are unavailable.");
	}
}

bool VulkanGpuCrash::SupportsCheckpoints() noexcept
{
	const bool bCheckpoints = SetCheckpoint != nullptr && GetCheckpoints != nullptr;
	return bCheckpoints;
}

void VulkanGpuCrash::Checkpoint(VkCommandBuffer commands, const void* token) noexcept
{
	const bool bCanSetCheckpoint = SetCheckpoint != nullptr && commands != VK_NULL_HANDLE;
	const bool bSetCheckpoint = bCanSetCheckpoint && token != nullptr;
	if (bSetCheckpoint)
	{
		SetCheckpoint(commands, token);
	}
}

static void CollectDeviceLossReport(VulkanDevice& device, RhiQueueType observedQueue, GpuCrashSession& session) noexcept
{
	try
	{
		const PFN_vkGetQueueCheckpointDataNV readCheckpoints = VulkanGpuCrash::GetCheckpoints;
		auto report = std::format("Vulkan device loss observed on logical queue {}\n", static_cast<unsigned>(observedQueue));
		const bool bMissingReadCheckpoints = readCheckpoints == nullptr;
		if (bMissingReadCheckpoints)
		{
			session.Incomplete();
			report += "Native checkpoints unavailable.\n";
		}
		else
		{
			for (std::size_t index = 0; index < RhiQueueTypeCount; ++index)
			{
				const VkQueue queue = device.GetCommandQueue(static_cast<RhiQueueType>(index)).GetNativeQueue();
				std::array<VkCheckpointDataNV, 64> data;
				data.fill({.sType = VK_STRUCTURE_TYPE_CHECKPOINT_DATA_NV});

				std::uint32_t count = 0;
				readCheckpoints(queue, &count, nullptr);
				const bool bTruncated = count > data.size();
				if (bTruncated)
				{
					session.Incomplete();
				}

				report += std::format("Logical queue {} native={:#x} checkpoints={}{}\n", index, reinterpret_cast<std::uintptr_t>(queue), count, bTruncated ? " [truncated]" : "");

				count = (std::min) (count, static_cast<std::uint32_t>(data.size()));
				readCheckpoints(queue, &count, data.data());

				for (const auto& item : std::span(data).first((std::min) (static_cast<std::size_t>(count), data.size())))
				{
					auto resolved = session.Markers().Resolve(item.pCheckpointMarker);
					report += std::format("  stage={:#x} scope={}\n", static_cast<unsigned>(item.stage), std::move(resolved));
				}
			}
		}

		session.Enqueue("vulkan-checkpoints.txt", std::as_bytes(std::span(report)));
	}
	catch (...)
	{
		session.Incomplete();
	}
}

void VulkanGpuCrash::ObserveLoss(VulkanDevice& device, RhiQueueType observedQueue, VkResult result) noexcept
{
	auto* session = GpuCrashSession::Current();
	const bool bSkipDeviceLoss = session == nullptr || result != VK_ERROR_DEVICE_LOST;
	const bool bSkipLoss = bSkipDeviceLoss || !session->BeginLoss();
	if (bSkipLoss)
	{
		return;
	}

	CollectDeviceLossReport(device, observedQueue, *session);
	session->Finish(result);
}
