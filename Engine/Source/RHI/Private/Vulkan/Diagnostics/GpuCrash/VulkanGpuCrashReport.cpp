#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include <algorithm>
#include <array>
#include <format>

void VulkanGpuCrash::CollectDeviceLossReport(VulkanRhi& rhi, ERhiQueueType observedQueue, PFN_vkGetQueueCheckpointDataNV readCheckpoints, GpuCrashSession& session) noexcept
try
{
	auto report = std::format("Vulkan device loss observed on logical queue {}\n", static_cast<unsigned>(observedQueue));
	if (readCheckpoints == nullptr)
	{
		session.Incomplete();
		report += "Native checkpoints unavailable.\n";
	}
	else
	{
		for (std::size_t index = 0; index < RhiQueueTypeCount; ++index)
		{
			const auto queue = rhi.GetQueue(static_cast<ERhiQueueType>(index));
			if (queue == VK_NULL_HANDLE)
			{
				continue;
			}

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
				report += std::format("  stage={:#x} scope={}\n", static_cast<unsigned>(item.stage), session.Markers().Resolve(item.pCheckpointMarker));
			}
		}
	}
	session.Enqueue("vulkan-checkpoints.txt", std::as_bytes(std::span(report)));
}
catch (...)
{
	session.Incomplete();
}
