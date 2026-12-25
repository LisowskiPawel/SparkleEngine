#include "RHI/Public/Commands/RhiQueueCapabilities.h"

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
