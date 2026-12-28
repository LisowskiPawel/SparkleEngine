// Splits a loop among a worker lane and the thread that asks for it.

#include "Platform/Public/Threading/ParallelFor.h"

void ParallelFor(enki::TaskScheduler* lane, std::uint32_t count, std::uint32_t minimumRange, const std::function<void(std::uint32_t begin, std::uint32_t end)>& body)
{
	const bool bRunInline = lane == nullptr || count <= minimumRange;
	if (bRunInline)
	{
		body(0, count);
		return;
	}

	enki::TaskSet ranges(count, [&body](enki::TaskSetPartition range, std::uint32_t) { body(range.start, range.end); });
	ranges.m_MinRange = minimumRange;
	lane->AddTaskSetToPipe(&ranges);
	lane->WaitforTask(&ranges);
}
