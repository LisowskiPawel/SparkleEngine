// Names the GPU queues and tracks which submissions on them have completed.

#include "RHI/Public/Commands/RhiQueue.h"

bool IsRhiQueueTypeValid(RhiQueueType queue) noexcept
{
	const bool bRhiQueueTypeValid = static_cast<std::size_t>(queue) < RhiQueueTypeCount;
	return bRhiQueueTypeValid;
}

std::size_t RhiQueueTypeToIndex(RhiQueueType queue) noexcept
{
	const std::size_t rhiQueueTypeToIndex = static_cast<std::size_t>(queue);
	return rhiQueueTypeToIndex;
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
	const bool bValid = IsRhiQueueTypeValid(Queue) && Value != 0;
	return bValid;
}

void RhiSubmissionState::Clear() noexcept
{
	Values.fill(0);
}

void RhiSubmissionState::MarkUsed(RhiSubmissionToken token) noexcept
{
	const bool bTokenValid = token.IsValid();
	if (bTokenValid)
	{
		std::uint64_t& value = Values[RhiQueueTypeToIndex(token.Queue)];
		value = value < token.Value ? token.Value : value;
	}
}

RhiSubmissionToken RhiSubmissionState::GetToken(RhiQueueType queue) const noexcept
{
	const auto token = IsRhiQueueTypeValid(queue) ? RhiSubmissionToken{.Queue = queue, .Value = Values[RhiQueueTypeToIndex(queue)]} : RhiSubmissionToken{};
	return token;
}

bool RhiSubmissionState::IsComplete(const std::array<std::uint64_t, RhiQueueTypeCount>& completedValues) const noexcept
{
	for (std::size_t queueIndex = 0; queueIndex < RhiQueueTypeCount; ++queueIndex)
	{
		const bool bCompletedValuesBelowLimit = completedValues[queueIndex] < Values[queueIndex];
		if (bCompletedValuesBelowLimit)
		{
			return false;
		}
	}

	return true;
}

void RhiQueueCapabilities::Set(RhiQueueType queue, bool bSupported, bool bIndependent) noexcept
{
	const bool bIsRhiQueueTypeValid = IsRhiQueueTypeValid(queue);
	if (!bIsRhiQueueTypeValid)
	{
		return;
	}

	Entries[RhiQueueTypeToIndex(queue)] = RhiQueueCapability{.bSupported = bSupported, .bIndependent = bSupported && bIndependent};
}

RhiQueueCapability RhiQueueCapabilities::Get(RhiQueueType queue) const noexcept
{
	const auto rhiQueueCapability = IsRhiQueueTypeValid(queue) ? Entries[RhiQueueTypeToIndex(queue)] : RhiQueueCapability{};
	return rhiQueueCapability;
}

bool RhiQueueCapabilities::Supports(RhiQueueType queue) const noexcept
{
	const bool bSupports = Get(queue).bSupported;
	return bSupports;
}

bool RhiQueueCapabilities::SupportsIndependent(RhiQueueType queue) const noexcept
{
	const RhiQueueCapability capability = Get(queue);
	const bool bIsIndependent = capability.bSupported && capability.bIndependent;
	return bIsIndependent;
}
