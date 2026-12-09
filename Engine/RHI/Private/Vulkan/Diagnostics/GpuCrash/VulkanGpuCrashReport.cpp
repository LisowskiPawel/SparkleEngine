#include "Vulkan/VulkanPCH.h"

#include "Vulkan/Diagnostics/GpuCrash/VulkanGpuCrash.h"
#include "Vulkan/Device/VulkanRhi.h"
#include "Diagnostics/GpuCrash/GpuCrashSession.h"

#include "Core/Public/Formatting/HexFormat.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>

void VulkanGpuCrash::CollectDeviceLossReport(VulkanRhi& rhi, ERhiQueueType observedQueue, PFN_vkGetQueueCheckpointDataNV readCheckpoints, GpuCrashSession& session) noexcept
{
	try
	{
		nlohmann::json json{{"cpuObservedQueue", static_cast<std::uint64_t>(observedQueue)}, {"queues", nlohmann::json::array()}};

		std::array<VkCheckpointDataNV, 64> data{};
		for (auto& item : data)
		{
			item.sType = VK_STRUCTURE_TYPE_CHECKPOINT_DATA_NV;
		}

		for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
		{
			const auto queueType = static_cast<ERhiQueueType>(queueIndex);
			const auto queue = rhi.GetQueue(queueType);
			if (queue == VK_NULL_HANDLE || readCheckpoints == nullptr)
			{
				continue;
			}

			nlohmann::json observation{{"logicalQueue", queueIndex}, {"nativeQueue", Formatting::FormatHexUInt64(reinterpret_cast<std::uint64_t>(queue))}, {"checkpoints", nlohmann::json::array()}};
			std::uint32_t available = 0;
			readCheckpoints(queue, &available, nullptr);
			std::uint32_t count = std::min(available, static_cast<std::uint32_t>(data.size()));
			readCheckpoints(queue, &count, data.data());
			if (available > data.size())
			{
				session.Incomplete();
			}
			for (std::size_t index = 0; index < std::min<std::size_t>(count, data.size()); ++index)
			{
				observation["checkpoints"].push_back({{"stage", data[index].stage}, {"semanticScope", session.Markers().Resolve(data[index].pCheckpointMarker)}});
			}
			observation["reportedCount"] = available;
			observation["truncated"] = available > data.size();
			json["queues"].push_back(std::move(observation));
		}

		const auto text = json.dump();
		session.Enqueue({RhiGpuCrashArtifactKind::NativeDiagnostics, 1, 0}, std::as_bytes(std::span(text)));
	}
	catch (...)
	{
		session.Incomplete();
	}
}
