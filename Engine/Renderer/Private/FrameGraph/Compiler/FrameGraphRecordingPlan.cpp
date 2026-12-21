#include "FrameGraph/Compiler/FrameGraphRecordingPlan.h"

#include <cassert>

RecordingRange RecordingPlan::GetNextRange(std::span<const RecordingChunk> remaining) noexcept
{
	assert(!remaining.empty());
	if (remaining.front().ContextRequirement == RecordingContextRequirement::Coordinator)
	{
		return {1, false};
	}

	std::size_t count = 0;
	std::uint32_t cost = 0;
	for (const auto& chunk : remaining)
	{
		if (chunk.ContextRequirement == RecordingContextRequirement::Coordinator)
		{
			break;
		}
		++count;
		cost += chunk.EstimatedRecordingCost;
	}
	return {count, count >= 2 && cost >= MinimumParallelRecordingCost};
}
