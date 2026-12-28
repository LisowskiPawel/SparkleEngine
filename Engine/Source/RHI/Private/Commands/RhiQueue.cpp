// Names the GPU queues and tracks which submissions on them have completed.

#include "RHI/Public/Commands/RhiQueue.h"

bool IsRhiQueueTypeValid(RhiQueueType queue) noexcept
{
	return static_cast<std::size_t>(queue) < RhiQueueTypeCount;
}

std::size_t RhiQueueTypeToIndex(RhiQueueType queue) noexcept
{
	return static_cast<std::size_t>(queue);
}

const char* RhiQueueTypeToString(RhiQueueType queue) noexcept
{
	switch (queue)
	{
		case RhiQueueType::Graphics:
			return "Graphics";
		case RhiQueueType::Compute:
			return "Compute";
		case RhiQueueType::Copy:
			return "Copy";
		case RhiQueueType::Count:
		default:
			return "Unknown";
	}
}

bool RhiSubmissionToken::IsValid() const noexcept
{
	return IsRhiQueueTypeValid(Queue) && Value != 0;
}

void RhiSubmissionState::Clear() noexcept
{
	Values.fill(0);
}

void RhiSubmissionState::MarkUsed(RhiSubmissionToken token) noexcept
{
	if (token.IsValid())
	{
		std::uint64_t& value = Values[RhiQueueTypeToIndex(token.Queue)];
		value = value < token.Value ? token.Value : value;
	}
}

RhiSubmissionToken RhiSubmissionState::GetToken(RhiQueueType queue) const noexcept
{
	return IsRhiQueueTypeValid(queue) ? RhiSubmissionToken{.Queue = queue, .Value = Values[RhiQueueTypeToIndex(queue)]} : RhiSubmissionToken{};
}

bool RhiSubmissionState::IsComplete(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) const noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		if (completedValues[queueIndex] < Values[queueIndex])
		{
			return false;
		}
	}
	return true;
}

void RhiQueueCapabilities::Set(RhiQueueType queue, bool bSupported, bool bIndependent) noexcept
{
	if (!IsRhiQueueTypeValid(queue))
	{
		return;
	}

	Entries[RhiQueueTypeToIndex(queue)] = RhiQueueCapability{.bSupported = bSupported, .bIndependent = bSupported && bIndependent};
}

RhiQueueCapability RhiQueueCapabilities::Get(RhiQueueType queue) const noexcept
{
	return IsRhiQueueTypeValid(queue) ? Entries[RhiQueueTypeToIndex(queue)] : RhiQueueCapability{};
}

bool RhiQueueCapabilities::Supports(RhiQueueType queue) const noexcept
{
	return Get(queue).bSupported;
}

bool RhiQueueCapabilities::SupportsIndependent(RhiQueueType queue) const noexcept
{
	const RhiQueueCapability capability = Get(queue);
	return capability.bSupported && capability.bIndependent;
}
