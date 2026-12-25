#pragma once

#include "RHI/Public/Commands/RhiQueue.h"

#include <array>

struct RhiQueueCapability final
{
	bool bSupported = false;
	bool bIndependent = false;
};

struct RhiQueueCapabilities final
{
	SPARKLE_RHI_API void Set(RhiQueueType queue, bool bSupported, bool bIndependent) noexcept;

	SPARKLE_RHI_API RhiQueueCapability Get(RhiQueueType queue) const noexcept;

	SPARKLE_RHI_API bool Supports(RhiQueueType queue) const noexcept;

	SPARKLE_RHI_API bool SupportsIndependent(RhiQueueType queue) const noexcept;

	std::array<RhiQueueCapability, RhiQueueTypeCount> Entries{};
};
